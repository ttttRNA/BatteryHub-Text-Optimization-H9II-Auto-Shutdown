// INZONE H9 II (PC receiver only). No recording, loopback stream or microphone
// stream. Status GETs are fixed. A single fixed remote key is permitted only
// after verified dual idle, an opted-in Windows shutdown or an explicit
// user action. All three paths share a single worker or run after it exits.
// No audio, EQ, firmware or persistent headset settings are modified.
#include "h9_idle.h"
#include "h9_idle_frames.h"
#include "h9_shutdown.h"
#include <windows.h>
#include <setupapi.h>
#include <hidsdi.h>
#include <mmdeviceapi.h>
#include <audiopolicy.h>
#include <endpointvolume.h>
#include <functiondiscoverykeys_devpkey.h>
#include <wrl/client.h>
#include <atomic>
#include <chrono>
#include <cstdio>
#include <cwctype>
#include <mutex>
#include <memory>
#include <thread>
#include <vector>
#include <utility>

namespace h9_idle {
namespace {
using Microsoft::WRL::ComPtr;
constexpr wchar_t key[]=L"Software\\WirelessBattery";
constexpr wchar_t saved[]=L"Community1H9IIDualIdleShutdownV1";
struct Saved {Checkpoint time{};GUID container{};};
static Ms tick(){return GetTickCount64();}
static Ms utc(){
    FILETIME ft{};GetSystemTimeAsFileTime(&ft);
    return (((Ms)ft.dwHighDateTime<<32)|ft.dwLowDateTime)/10000;
}
struct Handle {
    HANDLE h=nullptr;
    Handle()=default;
    Handle(const Handle&)=delete;
    Handle& operator=(const Handle&)=delete;
    ~Handle(){clear();}
    void clear(){if(ok())CloseHandle(h);h=nullptr;}
    bool ok()const{return h&&h!=INVALID_HANDLE_VALUE;}
};
static bool correct(HANDLE h,USHORT page,USHORT n){
    HIDD_ATTRIBUTES att{};att.Size=sizeof(att);
    PHIDP_PREPARSED_DATA d=nullptr;HIDP_CAPS caps{};
    bool ok=HidD_GetAttributes(h,&att)&&att.VendorID==0x054c&&att.ProductID==0x0fa8&&
        HidD_GetPreparsedData(h,&d)&&HidP_GetCaps(d,&caps)==HIDP_STATUS_SUCCESS&&
        caps.UsagePage==page&&caps.Usage==1&&caps.InputReportByteLength==n&&
        caps.OutputReportByteLength==n&&!caps.FeatureReportByteLength;
    if(d)HidD_FreePreparsedData(d);
    return ok;
}
struct Device {
    Handle hci,vendor;
    GUID container{};
    bool open(){
        GUID hid{};HidD_GetHidGuid(&hid);
        auto list=SetupDiGetClassDevsW(&hid,nullptr,nullptr,DIGCF_PRESENT|DIGCF_DEVICEINTERFACE);
        if(list==INVALID_HANDLE_VALUE)return false;
        struct FreeList { HDEVINFO list; ~FreeList(){SetupDiDestroyDeviceInfoList(list);} } release{list};
        SP_DEVICE_INTERFACE_DATA ifd{};ifd.cbSize=sizeof(ifd);
        const DEVPROPKEY cid={PKEY_Device_ContainerId.fmtid,PKEY_Device_ContainerId.pid};
        for(DWORD i=0;SetupDiEnumDeviceInterfaces(list,nullptr,&hid,i,&ifd);i++){
            DWORD bytes=0;
            SetupDiGetDeviceInterfaceDetailW(list,&ifd,nullptr,0,&bytes,nullptr);
            if(bytes<sizeof(SP_DEVICE_INTERFACE_DETAIL_DATA_W))continue;
            std::vector<BYTE> data(bytes);
            auto p=reinterpret_cast<PSP_DEVICE_INTERFACE_DETAIL_DATA_W>(data.data());
            p->cbSize=sizeof(*p);
            SP_DEVINFO_DATA node{};node.cbSize=sizeof(node);
            if(!SetupDiGetDeviceInterfaceDetailW(list,&ifd,p,bytes,nullptr,&node))continue;
            std::wstring path=p->DevicePath;for(auto& c:path)c=(wchar_t)towupper(c);
            if(path.find(L"HID#VID_054C&PID_0FA8&MI_05&COL")==path.npos)continue;
            bool remote=path.find(L"&COL01#")!=path.npos;
            if(!remote&&path.find(L"&COL03#")==path.npos)continue;
            auto& out=remote?vendor:hci;
            if(out.ok())return false;
            GUID id{};DEVPROPTYPE type=0;DWORD n=0;
            if(!SetupDiGetDevicePropertyW(list,&node,&cid,&type,(PBYTE)&id,sizeof(id),&n,0)||
               type!=DEVPROP_TYPE_GUID||n!=sizeof(id)||id==GUID_NULL||
               (container!=GUID_NULL&&container!=id))return false;
            container=id;
            out.h=CreateFileW(p->DevicePath,GENERIC_READ|GENERIC_WRITE,FILE_SHARE_READ|FILE_SHARE_WRITE,
                              nullptr,OPEN_EXISTING,remote?0:FILE_FLAG_OVERLAPPED,nullptr);
            if(!out.ok()||!correct(out.h,remote?0xff13:0xff04,remote?62:64))return false;
        }
        return hci.ok()&&vendor.ok()&&GetLastError()==ERROR_NO_MORE_ITEMS;
    }
};
struct Run {
    Handle cancel;
    std::thread worker;
    std::atomic<Ms> view{0},epoch{0},radio{0};
    std::mutex lock;
    Saved candidate{};
    Ms observedAt=0,observedEpoch=0,observedRadio=0;
    std::atomic<bool> pending{false};
    GUID sentTo{};
    std::atomic<Ms> lastPower{0};
    // Upper bits are the completion tick. A final result also debounces clicks.
    std::atomic<Ms> manual{0};
    void note(Manual m) { manual.store((tick()<<8) | unsigned(m)); }
    bool stopped()const{return !cancel.ok()||WaitForSingleObject(cancel.h,0)!=WAIT_TIMEOUT;}
    bool wait(DWORD delay)const{return WaitForSingleObject(cancel.h,delay)!=WAIT_TIMEOUT;}
    void change(){++epoch;}
    void radioChange(){++radio;change();}
    void clearSaved(){
        std::lock_guard<std::mutex> guard(lock);
        candidate={};observedAt=0;
    }
    void publish(View v){view.store(v.encode());}
} controller;

// Peak meters plus active render sessions protect quiet/exclusive playback.
// Capture sessions are checked for calls without opening an audio stream.
struct Endpoint {
    ComPtr<IMMDevice> dev;
    ComPtr<IAudioMeterInformation> meter;
    ComPtr<IAudioSessionManager2> mgr;
    bool bind(IMMDevice* d,bool render){
        if(dev)return false;
        dev=d;
        if(render&&FAILED(d->Activate(__uuidof(IAudioMeterInformation),CLSCTX_ALL,nullptr,
                                      (void**)meter.GetAddressOf())))return false;
        return SUCCEEDED(d->Activate(__uuidof(IAudioSessionManager2),CLSCTX_ALL,nullptr,
                                     (void**)mgr.GetAddressOf()));
    }
    int active(){
        DWORD state=0;ComPtr<IAudioSessionEnumerator> all;
        if(!dev||FAILED(dev->GetState(&state))||state!=DEVICE_STATE_ACTIVE||
           FAILED(mgr->GetSessionEnumerator(&all)))return -1;
        int n=0;if(FAILED(all->GetCount(&n)))return -1;
        for(int i=0;i<n;i++){
            ComPtr<IAudioSessionControl> s;AudioSessionState a=AudioSessionStateExpired;
            if(FAILED(all->GetSession(i,&s))||FAILED(s->GetState(&a)))return -1;
            if(a==AudioSessionStateActive)return 1;
        }
        return 0;
    }
};
struct Endpoints {
    Endpoint chat,game,mic;
    bool bind(const GUID& id){
        ComPtr<IMMDeviceEnumerator> en;
        if(FAILED(CoCreateInstance(__uuidof(MMDeviceEnumerator),nullptr,CLSCTX_ALL,IID_PPV_ARGS(&en))))return false;
        for(auto flow:{eRender,eCapture}){
            ComPtr<IMMDeviceCollection> list;UINT n=0;
            if(FAILED(en->EnumAudioEndpoints(flow,DEVICE_STATE_ACTIVE,&list))||FAILED(list->GetCount(&n)))return false;
            for(UINT i=0;i<n;i++){
                ComPtr<IMMDevice> d;ComPtr<IPropertyStore> p;
                if(FAILED(list->Item(i,&d))||FAILED(d->OpenPropertyStore(STGM_READ,&p)))continue;
                PROPVARIANT c{};p->GetValue(PKEY_Device_ContainerId,&c);
                bool same=c.vt==VT_CLSID&&c.puuid&&*c.puuid==id;
                PropVariantClear(&c);if(!same)continue;
                if(flow==eCapture){if(!mic.bind(d.Get(),false))return false;continue;}
                PROPVARIANT v{};p->GetValue(PKEY_Device_FriendlyName,&v);
                std::wstring name=v.vt==VT_LPWSTR?v.pwszVal:L"";PropVariantClear(&v);
                for(auto& ch:name)ch=(wchar_t)towupper(ch);
                Endpoint* dest=name.find(L"GAME")!=name.npos?&game:name.find(L"CHAT")!=name.npos?&chat:nullptr;
                if(!dest||!dest->bind(d.Get(),true))return false;
            }
        }
        return chat.dev&&game.dev;
    }
    Status sessions(){
        int a=chat.active(),b=game.active(),c=mic.dev?mic.active():0;
        if(a<0||b<0||c<0)return Status::Unavailable;
        if(c)return Status::MicActive;
        return (a||b)?Status::PCHasAudio:Status::Counting;
    }
    Status peaks(Status sessions){
        float a=-1,b=-1;
        if(FAILED(chat.meter->GetPeakValue(&a))||FAILED(game.meter->GetPeakValue(&b))||
           !(a>=0&&a<=1&&b>=0&&b<=1))return Status::Unavailable;
        if(sessions!=Status::Counting)return sessions;
        return a>0||b>0?Status::PCHasAudio:Status::Counting;
    }
};
struct Audio {
    Run& owner;
    GUID id;
    std::atomic<Status> activity{Status::Checking};
    std::atomic<Ms> seen{0};
    std::atomic<bool> request{false},done{false};
    std::thread sampler;
    Audio(Run& o,const GUID& container):owner(o),id(container),
        sampler([this]{
            bool init=SUCCEEDED(CoInitializeEx(nullptr,COINIT_MULTITHREADED));
            if(init){
                try{sample();}catch(...){owner.change();}
                CoUninitialize();
            }
            activity=Status::Unavailable;if(!done&&!owner.stopped())owner.change();
        }) {}
    ~Audio(){done=true;if(sampler.joinable())sampler.join();}
    void sample(){
        Endpoints e;
        if(!e.bind(id))return;
        Ms previous=0,next=0;Status session=Status::Checking;
        while(!done&&!owner.stopped()){
            Ms now=tick();
            bool wanted=request.load();
            if(wanted||now>=next){session=e.sessions();next=now+550;}
            auto value=e.peaks(session);
            now=tick();
            if(previous&&(now<previous||now-previous>500))owner.change();
            previous=now;
            if(value!=Status::Counting)owner.change();
            activity=value;seen=now;
            if(wanted)request=false;
            // A busy session already vetoes the whole countdown. Sample it
            // less often until it is released, then return to a short interval.
            if(value==Status::Unavailable||owner.wait(session==Status::Counting?30:110))return;
        }
    }
    Status get() const {
        auto at=seen.load(),now=tick();
        if(!at)return activity.load();
        return now<at||now-at>500?Status::Unavailable:activity.load();
    }
    bool fresh(){
        request=true;Ms stop=tick()+350;
        while(request.load()&&tick()<stop)if(owner.wait(5))return false;
        return !request.load()&&get()==Status::Counting;
    }
};

// Shared FF04 handle. Keep a read pending between polls to catch short
// playback changes, even if 2C80 has returned to idle by the next poll.
struct Link {
    Device& dev;
    Run& owner;
    Handle event;
    OVERLAPPED o{};
    Input data{};
    bool pending=false,failed=false;
    unsigned tid=0x7400 | (unsigned(tick())&0x3ff);
    int rf=-1,ota=-1,bt=-1;
    bool fw=false;
    Ms checked=0;
    Link(Device& d,Run& ctrl):dev(d),owner(ctrl){
        event.h=CreateEventW(nullptr,TRUE,FALSE,nullptr);o.hEvent=event.h;failed=!event.ok();
    }
    ~Link(){
        if(pending){DWORD n=0;CancelIoEx(dev.hci.h,&o);GetOverlappedResult(dev.hci.h,&o,&n,TRUE);}
    }
    bool write(unsigned index) {
        if(index>=4||owner.stopped())return false;
        tid=0x7400|((tid+1)&0x3ff);
        auto get=makeGet(index,tid);
        OVERLAPPED w{};Handle e;e.h=CreateEventW(nullptr,TRUE,FALSE,nullptr);if(!e.ok())return false;
        w.hEvent=e.h;DWORD n=0;
        BOOL ok=WriteFile(dev.hci.h,get.data(),64,&n,&w);
        if(!ok&&GetLastError()==ERROR_IO_PENDING){
            HANDLE waits[]={owner.cancel.h,e.h};
            if(WaitForMultipleObjects(2,waits,FALSE,400)!=WAIT_OBJECT_0+1)CancelIoEx(dev.hci.h,&w);
            ok=GetOverlappedResult(dev.hci.h,&w,&n,TRUE);
        }
        return ok&&n==64;
    }
    // 0 timeout, 1 an unrelated report/event, 2 the expected reply, -1 I/O error.
    int next(unsigned index,DWORD wait){
        if(failed||owner.stopped())return -1;
        DWORD n=0;
        if(!pending){
            data.fill(0);ResetEvent(o.hEvent);
            if(!ReadFile(dev.hci.h,data.data(),64,&n,&o)){
                if(GetLastError()!=ERROR_IO_PENDING)return -1;
                pending=true;
            }
        }
        if(pending){
            HANDLE waits[]={owner.cancel.h,o.hEvent};DWORD result=WaitForMultipleObjects(2,waits,FALSE,wait);
            if(result==WAIT_TIMEOUT)return 0;
            if(result!=WAIT_OBJECT_0+1)return -1;
            pending=false;
            if(!GetOverlappedResult(dev.hci.h,&o,&n,FALSE))return -1;
        }
        SonyHci::Event ev;
        if(n!=64||!sonyEvent(data,ev)){owner.radioChange();return 1;}
        bool our=matches(data,ev,index,tid);
        bool notice=ev.type==0xa0||ev.type==0x20;
        if(!our&&!notice)return 1;
        auto &p=ev.payload;
        if(notice&&!(data[8]==0x14&&ev.id==4&&p.size()==2))owner.radioChange();
        if(data[8]==0x12&&ev.id==1&&p.size()==1){
            if(rf!=p[0])owner.radioChange();
            rf=p[0];if(rf!=1){ota=bt=-1;fw=false;checked=0;}
        } else if(data[8]==0x12&&ev.id==9&&p.size()==1){
            ota=p[0];if(ota!=0){fw=false;owner.radioChange();checked=0;}
        } else if(data[8]==0x14&&ev.id==3&&p.size()==8&&our){
            fw=std::equal(p.begin(),p.end(),approvedVersion.begin());
        } else if(data[8]==0x14&&ev.id==0x61&&p.size()==2){
            int v=256*p[0]+p[1];if(v!=bt)owner.radioChange();bt=v;
            if(bt!=257)checked=0;
        }
        return our?2:1;
    }
    bool drain(){
        for(int n=0;n<96;n++){
            int r=next(4,0);
            if(r<0)return false;
            if(!r)return true;
        }
        owner.change();return false;
    }
    bool query(unsigned index) {
        if(!drain()||!write(index))return false;
        Ms start=tick();
        while(!owner.stopped()&&tick()-start<850){
            int r=next(index,80);if(r<0)return false;
            if(r==2)return true;
        }
        return false;
    }
    Status check(bool full=false){
        if(!query(0))return Status::Unavailable;
        if(rf!=1)return Status::Waiting;
        if(!query(1))return Status::Unavailable;
        if(ota!=0)return Status::Firmware;
        if(full||!fw){
            if(!query(2))return Status::Unavailable;
            if(!fw)return Status::Firmware;
        }
        if(!query(3)||!drain())return Status::Unavailable;
        checked=tick();
        return dual()?Status::Checking:Status::Waiting;
    }
    bool dual()const{return !failed&&rf==1&&bt==257&&ota==0&&fw&&checked&&tick()-checked<16000;}
    bool idleWait(unsigned waitMs){
        Ms end=tick()+waitMs;
        auto epoch=owner.epoch.load();
        for(;;){
            auto now=tick();if(now>=end)return true;
            auto r=next(4,DWORD(std::min<Ms>(end-now,500)));
            if(r<0)return false;
            if(r&&owner.epoch.load()!=epoch)return true;
        }
    }
};
// All output options are fixed at compile time. No pass-through commands.
static Answer remote(Device& dev,Run& run,bool power=false,bool* delivered=nullptr){
    if(delivered)*delivered=false;
    if(run.stopped()||!correct(dev.vendor.h,0xff13,62))return {};
    VendorOut report=remoteState;
    unsigned id=0x2c80;
#ifdef H9_MONITOR_ONLY
    if(power)return {};
#else
    if(power){report=powerKey;id=0x1101;}
#endif
    if(!HidD_SetOutputReport(dev.vendor.h,report.data(),(ULONG)report.size()))return {};
    if(delivered)*delivered=true;
    bool transition=false;
    for(int i=0;i<9;i++){
        if(run.wait(i?40:72))return {};
        Input data{7};
        if(!HidD_GetInputReport(dev.vendor.h,data.data(),64))return {};
        if(data[0]==7&&data[1]==0)continue;
        auto a=parseFrames(data,id);
        if(!a.valid)return {};
        transition=transition||a.changed;
        if(a.code>=0){a.changed=transition;return a;}
    }
    return {};
}

static void saveInMemory(Run& r,const Countdown& clock,const GUID& id,Sample reading) {
    // Retain the last known BT idle instant, including when PC playback ends
    // because of S3/S4/shutdown. Never credit PC play time as silence.
    std::lock_guard<std::mutex> guard(r.lock);
    r.candidate={{reading.utc,clock.elapsed(reading.tick),clock.minutes,1},id};
    r.observedAt=reading.tick;
    r.observedEpoch=reading.epoch;
    r.observedRadio=r.radio.load();
}
static void showReset(Run& r,Countdown& c,Status s){
    c.observe({tick(),utc(),r.epoch.load(),s});
    r.clearSaved();r.publish(c.view);
}
static Status receiveState(Run& r,Device& d,Link& link,Audio& audio){
    if(!link.dual())return Status::Waiting;
    // Do not compete with INZONE Hub for remote reads when Windows already
    // vetoes power-off. Always obtain a fresh remote answer when audio stops.
    auto local=audio.get();
    if(local!=Status::Counting)return local;
    auto before=r.radio.load();
    auto rep=remote(d,r);
#ifdef H9_MONITOR_ONLY
    printf("diagnostic,ff13=%d,valid=%d,transition=%d,audio=%d\n",rep.code,int(rep.valid),int(rep.changed),int(audio.get()));
#endif
    if(!rep.valid||rep.code<0||!link.drain())return Status::Unavailable;
    if(rep.changed)r.radioChange();
    if(!link.dual())return Status::Waiting;
    if(r.radio.load()!=before&&!rep.changed)return Status::Checking;
    if(rep.code!=3){
        auto pc=audio.get();
        if(pc==Status::PCHasAudio||pc==Status::MicActive)return pc;
        return rep.code==24?Status::BluetoothBusy:Status::Checking;
    }
    return audio.get();
}
static bool finalCheck(Run& r,Device& d,Link& link,Audio& audio,Countdown& c){
    if(r.stopped()||link.check(true)!=Status::Checking)return false;
    if(receiveState(r,d,link,audio)!=Status::Counting||!audio.fresh())return false;
    if(!link.drain()||!link.dual()||r.stopped()||r.pending)return false;
    Ms seq=r.epoch.load();
    if(!c.confirmed({tick(),utc(),seq,audio.get()}))return false;
    if(!correct(d.hci.h,0xff04,64)||!correct(d.vendor.h,0xff13,62))return false;
    // WM_ENDSESSION, deactivation and this final decision are serialized.
    std::lock_guard<std::mutex> guard(r.lock);
    if(r.stopped()||r.pending||audio.get()!=Status::Counting||!link.drain()||
       !link.dual()||seq!=r.epoch.load()||tick()-c.last>250)return false;
    r.candidate={};r.observedAt=0;r.pending=true;r.sentTo=d.container;r.lastPower=tick();
#ifdef H9_MONITOR_ONLY
    r.publish({Status::Sent,0,c.minutes});
#else
    auto ack=remote(d,r,true);
    r.publish({ack.valid&&ack.code==0?Status::Sent:Status::NoConfirmation,0,c.minutes});
#endif
    return true;
}
static void watch(Run& r,unsigned minutes,Saved savedData) {
    Countdown c(minutes,tick(),savedData.time);
    while(!r.stopped()) {
        Device dev;
        if(!dev.open()){
            showReset(r,c,Status::Waiting);
            if(r.wait(6500))return;
            continue;
        }
        if(savedData.container!=dev.container)c.previous={};
        Link link(dev,r);
        if(!link.drain()){showReset(r,c,Status::Unavailable);r.wait(5000);continue;}
        std::unique_ptr<Audio> audio;
        Status result=Status::Waiting;
        while(!r.stopped()){
            if(!link.dual()||tick()-link.checked>=10000||r.pending)result=link.check();
            else result=Status::Checking;
            if(r.pending) {
                audio.reset();r.clearSaved();c.reset(Status::Waiting);
                // A lost acknowledgement can never cause another keypress. A
                // confirmed RF-off reading is required to clear this latch.
                if(link.rf==0&&result==Status::Waiting&&r.sentTo==dev.container)r.pending=false;
                if(r.pending){
                    if(result==Status::Unavailable||!link.idleWait(6000))break;
                    continue;
                }
            }
            if(result!=Status::Checking){
                audio.reset();showReset(r,c,result);
                if(result==Status::Unavailable||result==Status::Firmware)break;
                if(!link.idleWait(6500))break;
                continue;
            }
            if(!audio) {
                audio=std::make_unique<Audio>(r,dev.container);
                for(int i=0;i<25&&audio->get()==Status::Checking&&!r.stopped();++i)r.wait(40);
            }
            Status state=receiveState(r,dev,link,*audio);
            Sample s{tick(),utc(),r.epoch.load(),state};
            bool ready=c.observe(s);
            if(state==Status::Counting)
                saveInMemory(r,c,dev.container,s);
            else r.clearSaved();
            r.publish(c.view);
            if(state==Status::Unavailable){result=state;break;}
            if(ready) {
                if(!finalCheck(r,dev,link,*audio,c))showReset(r,c,Status::Checking);
                else{c.reset(Status::Waiting);if(!link.idleWait(2200))break;}
            } else if(!link.idleWait(2250))break;
        }
        audio.reset();
        if(!r.stopped()){
            showReset(r,c,result==Status::Firmware?Status::Firmware:Status::Unavailable);
            r.wait(result==Status::Firmware?30000:4500);
        }
    }
}

#ifndef H9_MONITOR_ONLY
// The regular watcher has released the device. A new handle pair must belong
// to the same, unique PC receiver. No stored command, wake-up or blind retry.
static Manual sendManual(Run& r, Ms started) {
    auto fresh = [&] {
        return manualFresh(started, tick(), r.stopped(), GetSystemMetrics(SM_SHUTTINGDOWN) != 0);
    };
    if (!fresh()) return Manual::Unavailable;
    Device d;
    if (!d.open()) return Manual::NoLink;
    Link link(d,r);
    auto commit = [&] {
        std::lock_guard<std::mutex> guard(r.lock);
        if (manualRecent(r.lastPower.load(),tick())) return Manual::Recent;
        if (!correct(d.hci.h,0xff04,64) || !correct(d.vendor.h,0xff13,62) ||
            !link.drain() || link.rf != 1 || link.ota != 0 || !link.fw || !fresh())
            return Manual::Unavailable;
        r.candidate={}; r.observedAt=0;
        r.sentTo=d.container; r.pending=true; r.lastPower=tick();
        const auto ack=remote(d,r,true);
        return ack.valid && ack.code==0 ? Manual::Sent : Manual::Unconfirmed;
    };
    const Manual result=checkManual(link,fresh,commit);
    r.note(result);
    if (result==Manual::Sent || result==Manual::Unconfirmed) {
        // Mark the idle latch clear only after a real receiver-off report.
        // These are bounded status requests, never a second power operation.
        for (int i=0; i<5 && !r.wait(400); ++i) {
            if (!link.query(0)) break;
            if (link.rf==0) { r.pending=false; break; }
        }
    }
    return result;
}
#endif

static unsigned selected=0;
static bool asleep=false;
static Saved resumeData{};
static Saved endWatch(bool remember){
    auto& r=controller;Saved out{};
    {
        std::lock_guard<std::mutex> guard(r.lock);
        if(r.cancel.ok())SetEvent(r.cancel.h);
        if(remember&&r.observedAt&&tick()-r.observedAt<=MaxPollGap&&r.observedRadio==r.radio.load()&&!r.pending&&
           r.candidate.time.usable(utc(),selected)){
            out=r.candidate;
            if(r.observedEpoch!=r.epoch.load())out.time.quiet=0;
            else out.time.quiet=std::min(selected*OneMinute,out.time.quiet+tick()-r.observedAt);
            out.time.utc=utc();
        }
        r.candidate={};r.observedAt=0;
    }
    if(r.worker.joinable()){
        CancelSynchronousIo(r.worker.native_handle());
        r.worker.join();
    }
    r.cancel.clear();
    if ((r.manual.load() & 255)==unsigned(Manual::Checking)) r.note(Manual::Unavailable);
    r.publish({Status::Off,0,0});
    return out;
}
static void beginWatch(Saved prior, bool manual=false, Ms started=0){
    if((!selected && !manual)||asleep)return;
    Run& r=controller;
    if (manual) r.note(Manual::Checking);
    auto failed=[&]{
        if(manual) r.note(Manual::Unavailable);
        r.publish({selected ? Status::Unavailable : Status::Off,0,selected});
    };
    r.cancel.h=CreateEventW(nullptr,TRUE,FALSE,nullptr);
    if(!r.cancel.ok()){failed();return;}
    r.publish({selected ? Status::Waiting : Status::Off,0,selected});
    try{
        r.worker=std::thread([&r,prior,minutes=selected,manual,started]{
#ifndef H9_MONITOR_ONLY
            if (manual) {
                try {
                    auto result=sendManual(r,started);
                    if ((r.manual.load() & 255)==unsigned(Manual::Checking)) r.note(result);
                } catch(...) { r.note(Manual::Unavailable); }
            }
#endif
            if (!minutes || r.stopped()) return;
            try {watch(r,minutes,prior);}
            catch(...){r.clearSaved();r.publish({Status::Unavailable,0,minutes});}
        });
    }catch(...){failed();}
}
static void clearDisk(){RegDeleteKeyValueW(HKEY_CURRENT_USER,key,saved);}
} // namespace

Manual manualStatus(){
    const auto packed=controller.manual.load();
    const Manual m=Manual(packed & 255);
    if (m==Manual::Checking) return m;
    return manualRecent(packed>>8,tick()) ? m : Manual::Ready;
}
bool powerOffNow(){
#ifdef H9_MONITOR_ONLY
    return false;
#else
    // Invoked on the UI thread by a live H9 II dashboard, history or tray control.
    if(asleep || GetSystemMetrics(SM_SHUTTINGDOWN) || manualStatus()!=Manual::Ready)
        return false;
    const Ms start=tick();
    if(manualRecent(controller.lastPower.load(),start)) {
        controller.note(Manual::Recent);
        return false;
    }
    endWatch(false);  // cancel and join the single previous HID reader
    if(manualRecent(controller.lastPower.load(),tick())) {
        controller.note(Manual::Recent);
        beginWatch({});
        return false;
    }
    beginWatch({},true,start);
    return true;
#endif
}

void configure(unsigned minutes,bool startup){
    endWatch(false);selected=valid(minutes);
    Saved old{};DWORD bytes=sizeof(old);
    if(startup&&selected&&RegGetValueW(HKEY_CURRENT_USER,key,saved,RRF_RT_REG_BINARY,nullptr,&old,&bytes)==ERROR_SUCCESS&&
       bytes==sizeof(old)&&old.time.usable(utc(),selected))resumeData=old;
    else resumeData={};
    clearDisk();
    if(!asleep){beginWatch(resumeData);resumeData={};}
}
void suspend(bool shuttingDown){
    if(!asleep){asleep=true;resumeData=endWatch(true);}
    if(shuttingDown){
        if(selected&&resumeData.time.usable(utc(),selected))
            RegSetKeyValueW(HKEY_CURRENT_USER,key,saved,REG_BINARY,&resumeData,sizeof(resumeData));
        else clearDisk();
    }
    controller.publish({Status::Suspended,0,selected});
}
namespace {
// All state except the one-shot preflight is owned by the window thread.
// No background callback ever sends a HID report or changes application state.
struct Prepared {
    PowerEvent event{};
    Device device;
    std::atomic<bool> haveEvent{false},opened{false},abandoned{false};
};
struct Session {
    bool queried=false,enabled=false;
    LPARAM flags=0;
    Stamp requested=0;
    std::shared_ptr<Prepared> pre;
    bool changed=false;
};
static Session session;
static Stamp cancelledAt=0;
static void CALLBACK preflight(PTP_CALLBACK_INSTANCE,void* arg) noexcept {
    std::unique_ptr<std::shared_ptr<Prepared>> hold(static_cast<std::shared_ptr<Prepared>*>(arg));
    auto& p=**hold;
    if(p.abandoned.load())return;
    try {
        p.event=latestPowerEvent();p.haveEvent=true;
        if(!p.abandoned.load()&&p.device.open())p.opened=true;
    } catch(...){} // Fresh lookup remains available at commit.
}
struct Trace {
    DWORD q=0,end=0,error=0;
    Stamp started=GetTickCount64(),eventId=0;
    int sm=-1,action=-1,prepared=0,elapsedStop=-1,ack=-1;
    void note(const wchar_t* stage) const noexcept {
#ifndef H9_MONITOR_ONLY
        // Replace one small local result. No user, process, audio or device identifiers.
        SYSTEMTIME t{};GetLocalTime(&t);
        wchar_t line[384]{};
        int n=swprintf(line,384,
          L"%04u-%02u-%02u %02u:%02u:%02u stage=%ls query=0x%08lX end=0x%08lX sm=%d action=%d event=%llu err=%lu prepared=%d stopMs=%d elapsedMs=%llu ack=%d",
          unsigned(t.wYear),unsigned(t.wMonth),unsigned(t.wDay),unsigned(t.wHour),unsigned(t.wMinute),unsigned(t.wSecond),
          stage,q,end,sm,action,eventId,error,prepared,elapsedStop,GetTickCount64()-started,ack);
        if(n>0&&n<384)RegSetKeyValueW(HKEY_CURRENT_USER,key,L"Community1H9IILastShutdownCheck",REG_SZ,
                                     line,DWORD((n+1)*sizeof(wchar_t)));
#else
        (void)stage;
#endif
    }
};
static bool endingNow(){
    return GetSystemMetrics(SM_SHUTTINGDOWN)!=0;
}
// Only a live, currently verified receiver may carry the single request.
// The shutdown path never relies on a battery widget or a saved radio state.
static void sendAtEnd(Device& d,Trace& log) {
#ifdef H9_MONITOR_ONLY
    (void)d;log.note(L"monitor-only");
#else
    Run one;one.cancel.h=CreateEventW(nullptr,TRUE,FALSE,nullptr);
    if(!one.cancel.ok())return log.note(L"cancel-handle-failed");
    Link link(d,one);
    const Ms start=tick();
    auto fresh=[&](){return !one.stopped()&&tick()-start<=850&&tick()-log.started<=3000;};
    log.note(L"checking-link");
    if(!link.query(0))return log.note(L"link-unreadable");
    if(link.rf!=1)return log.note(L"headset-offline");
    if(!fresh()||!link.query(1))return log.note(L"update-unreadable");
    if(link.ota!=0)return log.note(L"updating");
    if(!fresh()||!link.query(2))return log.note(L"version-unreadable");
    if(!link.fw)return log.note(L"version-mismatch");
    if(!correct(d.hci.h,0xff04,64)||!correct(d.vendor.h,0xff13,62)||
       !link.drain()||link.rf!=1||link.ota!=0||!link.fw)return log.note(L"device-changed");
    if(!fresh())return log.note(L"validation-timeout");
    if(!endingNow())return log.note(L"not-ending");
    if(controller.pending||manualRecent(controller.lastPower.load(),tick()))return log.note(L"already-sent");
    log.note(L"sending");
    if(!link.drain()||link.rf!=1||link.ota!=0||!link.fw)return log.note(L"device-changed");
    if(!fresh()||!endingNow())return log.note(L"expired");
    controller.pending=true;
    controller.sentTo=d.container;
    controller.lastPower=tick();
    bool delivered=false;
    const auto ack=remote(d,one,true,&delivered);
    if(!delivered){log.error=GetLastError();return log.note(L"transport-failed");}
    log.ack=ack.valid?ack.code:-1;
    log.note(!ack.valid||ack.code<0?L"sent-no-reply":ack.code?L"rejected":L"acknowledged");
    clearDisk();
#endif
}
} // namespace

void prepareEnd(bool enabled,std::intptr_t flags){
    if(session.pre)session.pre->abandoned=true;
    session={true,enabled,flags,wallTimeMs(),{}};
    if(!enabled)return;
    Trace log;log.q=DWORD(flags);log.note(L"query");
    if(!powerSessionFlags(flags))return;
    try {
        session.pre=std::make_shared<Prepared>();
        auto* hold=new std::shared_ptr<Prepared>(session.pre);
        if(!TrySubmitThreadpoolCallback(preflight,hold,nullptr))delete hold;
    } catch(...){}
}

void receiverChangedDuringEnd(){
    if(session.queried)session.changed=true;
}
void finishEnd(bool enabled,bool committed,std::intptr_t flags){
    Session current=std::move(session);session={};
    struct StopPreflight {
        Prepared* value;
        ~StopPreflight(){if(value)value->abandoned=true;}
    } cleanup{current.pre.get()};
    Trace log;log.q=DWORD(current.flags);log.end=DWORD(flags);
    if(!committed){
        if(current.queried&&powerSessionFlags(current.flags))cancelledAt=wallTimeMs();
        if(enabled)log.note(L"cancelled");
        return; // no thread cancellation, power command or timer change
    }
    if(!powerSessionFlags(flags)){
        if(enabled)log.note(L"logoff-or-other");
        return;
    }
    if(enabled)log.note(L"stopping-monitor");
    suspend(true);
    if(!enabled)return;
    log.elapsedStop=int(tick()-log.started);
    if(!current.queried||!current.enabled||!powerSessionFlags(current.flags))
        return log.note(L"no-eligible-query");
    if(current.changed)return log.note(L"receiver-changed");
    if(!asleep||controller.worker.joinable())return log.note(L"monitor-running");
    if(controller.pending||manualRecent(controller.lastPower.load(),tick()))
        return log.note(L"already-sent");
    try {
        log.note(L"reading-action");
        // EvtNext cannot wait for a future event in a static query. Reopen
        // briefly if 1074 is still being published. Never retry a power key.
        PowerEvent last{},early{};
        Operation decision=Operation::Unknown;
        bool canUseEarly=true;
        for(int pass=0;pass<3;++pass){
            if(pass){if(tick()-log.started>1400)break;Sleep(pass==1?45:90);}
            last=latestPowerEvent();
            if(current.pre&&current.pre->haveEvent.load())early=current.pre->event;
            const auto now=wallTimeMs();
            // Never let a later timeout erase a prior veto or a missing record.
            if(!last.error||!temporaryFailure(last.error))canUseEarly=false;
            decision=last.error&&(!canUseEarly||pass!=2)?Operation::Unknown:
                decidePower(early,last,current.requested,now,cancelledAt);
            log.sm=endingNow()?1:0;
            log.action=int(decision);log.error=last.error;
            log.eventId=last.error?early.id:last.id;
            if(currentEvent(last,current.requested,now,cancelledAt)&&decision!=Operation::Shutdown)
                break;
            if(decision==Operation::Restart||(decision==Operation::Shutdown&&log.sm))break;
        }
        if(!approvedEnd(enabled,committed,current.queried,log.sm==1,flags,decision))
            return log.note(decision==Operation::Restart?L"restart":!log.sm?L"not-ending":L"action-unverified");
        if(tick()-log.started>2200)return log.note(L"session-timeout");
        Device fresh;
        Device* target=&fresh;
        log.note(L"opening-receiver");
        if(current.pre&&current.pre->opened.load()){
            target=&current.pre->device;log.prepared=1;
        }else if(!fresh.open())return log.note(L"receiver-unavailable");
        sendAtEnd(*target,log);
    } catch(...){log.note(L"exception");}
}
void resume(){
    if(!asleep)return;
    asleep=false;beginWatch(resumeData);resumeData={};
}
void close(){endWatch(false);selected=0;}
View status(){return View::decode(controller.view.load());}
} // namespace h9_idle
