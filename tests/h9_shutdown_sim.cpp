// Pure shutdown rehearsal. The runner extracts the production session handler,
// but links no HID implementation and no device code. All side effects below
// are in-memory stand-ins, including the diagnostic registry value.
#include "../src/h9_shutdown.h"
#include "../src/h9_manual.h"
#include <atomic>
#include <memory>
#include <cassert>
#include <thread>
#include <cstdio>
#include <string>
#include <vector>
namespace h9_idle {
static constexpr LPARAM critical=ENDSESSION_CRITICAL;
static constexpr Stamp epoch=13500000000000ULL;
static const PowerEvent off{Operation::Shutdown,epoch-100,700,0}, reboot{Operation::Restart,epoch-40,701,0};
static const PowerEvent missing{Operation::Unknown,0,0,ERROR_TIMEOUT};
struct Sim {
    Stamp tick=100000,wall=epoch;
    int reads=0,power=0,stops=0,open=0,writes=0,fail=-1,drains=0;
    bool process=true,working=true,plugged=true,fw=true,over=false,queue=true,held=false;
    int ack=0,busy=0,linked=1,drop=0,preStatus=1,old=0;
    std::vector<PowerEvent> records{off};
    std::wstring trace;
    PTP_SIMPLE_CALLBACK fn=nullptr;
    void* pending=nullptr;
} f;
static constexpr wchar_t key[]=L"simulation";
static Ms tick(){return f.tick;}
static Stamp fakeWall(){return f.wall;}
static void fakeSleep(DWORD delay){f.tick+=delay;f.wall+=delay;}
static PowerEvent eventFromMemory(){size_t i=f.reads++;return f.records[i>=f.records.size()?f.records.size()-1:i];}
static int fakeMetric(int id){assert(id==SM_SHUTTINGDOWN);return f.process;}
static void traceOnly(HKEY,const wchar_t*,const wchar_t* name,DWORD type,const void* raw,DWORD n){
    assert(type==REG_SZ&&std::wstring(name)==L"Community1H9IILastShutdownCheck");
    f.trace=static_cast<const wchar_t*>(raw);assert(n==(f.trace.size()+1)*sizeof(wchar_t));
    if(f.trace.find(L"stage=sending ")!=std::wstring::npos&&f.over)fakeSleep(1250);
}
static BOOL queueFake(PTP_SIMPLE_CALLBACK fn,void* arg,void*){
    if(!f.queue)return FALSE;
    if(f.held){f.fn=fn;f.pending=arg;}else fn(nullptr,arg);
    return TRUE;
}
static void complete(){if(f.pending){f.fn(nullptr,f.pending);f.pending=nullptr;}}
struct Cancel{HANDLE h{};bool ok()const{return true;} ~Cancel(){if(h)CloseHandle(h);}};
struct Run{Cancel cancel;bool stopped()const{return false;}};
struct Device{
    struct {HANDLE h{};} hci,vendor;
    int container=7;
    bool open(){++f.open;return f.plugged;}
};
static bool correct(HANDLE,USHORT,USHORT){return f.working;}
struct Link{
    int rf=1,ota=0;
    bool fw=true;
    Link(Device&,Run&){}
    bool query(int n){
        if(n==f.fail)return false;
        rf=f.linked;ota=f.busy;fw=f.fw;
        return true;
    }
    bool drain(){if(++f.drains==f.drop)fw=false;return true;}
};
static bool asleep=false;
static void suspend(bool end){assert(end);asleep=true;++f.stops;if(f.held&&f.preStatus)complete();}
static void clearDisk(){}
struct Controller {
    std::thread worker;
    bool pending=false;
    std::atomic<Ms> lastPower{0};
    int sentTo=0;
} controller;
struct Reply{bool valid;int code;};
static Reply remote(Device&,Run&,bool keypress,bool* sent){
    assert(keypress);++f.power;*sent=f.ack!=-2;return {f.ack>=0,f.ack};
}
#define latestPowerEvent eventFromMemory
#define GetTickCount64 tick
#define wallTimeMs fakeWall
#define GetSystemMetrics fakeMetric
#define RegSetKeyValueW traceOnly
#define TrySubmitThreadpoolCallback queueFake
#define Sleep fakeSleep
#include "shutdown-handler.inc"
#undef Sleep
#undef TrySubmitThreadpoolCallback
#undef RegSetKeyValueW
#undef GetSystemMetrics
#undef wallTimeMs
#undef GetTickCount64
#undef latestPowerEvent
static void reset(){
    complete();session={};cancelledAt=0;f=Sim{};asleep=false;
    controller.pending=false;controller.lastPower=0;controller.sentTo=0;
}
static bool has(const wchar_t* s){return f.trace.find(s)!=std::wstring::npos;}
static void execute(){
    const int powers=f.power,stops=f.stops;
    prepareEnd(true,0);
    assert(f.power==powers&&f.stops==stops);
    finishEnd(true,true,0);
}
static void exercise(){
    int total=0,positive=0;
    std::vector<LPARAM> flags={0,critical,ENDSESSION_LOGOFF,ENDSESSION_CLOSEAPP,2,
        critical|ENDSESSION_LOGOFF,critical|ENDSESSION_CLOSEAPP,0x100000000LL};
    for(LPARAM q:flags)for(LPARAM e:flags)for(int bits=0;bits<32;++bits)
    for(auto ev:{off,reboot,PowerEvent{Operation::Unknown,epoch-100,800,0}}){
        reset();f.records={ev};f.process=!!(bits&8);
        if(bits&1)prepareEnd(bits&2,q);
        assert(f.power==0&&f.stops==0);
        finishEnd(bits&4,bits&16,e);
        bool expect=bits==31&&(q==0||q==critical)&&(e==0||e==critical)&&ev.kind==Operation::Shutdown;
        assert(f.power==int(expect));
        if(expect){assert(has(L"stage=acknowledged ")&&has(L"ack=0"));positive++;}
        if(!(bits&16))assert(!f.stops);
        ++total;
    }
    printf("PASS %d end-session cases, %d eligible flag pairs\n",total,positive);
    reset();prepareEnd(true,0);finishEnd(true,false,0);assert(!asleep&&!f.power&&has(L"cancelled"));
    fakeSleep(200);execute();assert(!f.power);
    f.records={{Operation::Restart,epoch+190,701,0}};execute();assert(!f.power);
    f.records={{Operation::Shutdown,epoch+192,702,0}};execute();assert(f.power==1);
    finishEnd(true,true,critical);assert(f.power==1);
    reset();f.held=true;prepareEnd(true,critical);finishEnd(true,false,critical);complete();assert(!f.power&&!f.open);
    reset();f.held=true;execute();assert(f.power==1&&has(L"prepared=1"));
    reset();f.queue=false;execute();assert(f.power==1&&has(L"prepared=0"));
    reset();f.held=true;f.preStatus=0;execute();complete();assert(f.power==1&&f.open==1);
    reset();prepareEnd(true,0);receiverChangedDuringEnd();finishEnd(true,true,0);assert(!f.power);
    reset();f.records={off,missing,missing,missing};execute();assert(f.power==1&&f.reads==4);
    reset();f.records={off,reboot,missing};execute();assert(!f.power);
    reset();f.records={off,{Operation::Unknown,epoch,702,0},missing};execute();assert(!f.power);
    reset();f.records={off,{Operation::Unknown,0,0,ERROR_ACCESS_DENIED},missing};execute();assert(!f.power);
    reset();f.records={missing,missing,off};execute();assert(f.power==1);
    reset();f.records={missing};execute();assert(f.power==0);
    reset();f.records={{Operation::Shutdown,epoch-65000,690,0}};execute();assert(!f.power);
    reset();f.records={{Operation::Shutdown,epoch+6000,690,0}};execute();assert(!f.power);
    reset();prepareEnd(true,0);fakeSleep(61000);finishEnd(true,true,0);assert(!f.power);
    for(int i=0;i<3;++i){reset();f.fail=i;execute();assert(!f.power);}
    reset();f.linked=0;execute();assert(!f.power&&has(L"headset-offline"));
    reset();f.busy=1;execute();assert(!f.power&&has(L"updating"));
    reset();f.fw=false;execute();assert(!f.power&&has(L"version-mismatch"));
    reset();f.working=false;execute();assert(!f.power);
    reset();f.plugged=false;execute();assert(!f.power);
    reset();controller.pending=true;execute();assert(!f.power);
    reset();controller.lastPower=tick()-5900;execute();assert(!f.power);
    reset();f.over=true;execute();assert(!f.power&&has(L"expired"));
    for(int i:{1,2}){reset();f.drop=i;execute();assert(!f.power&&has(L"device-changed"));}
    for(int code:{-2,-1,0,5}){
        reset();f.ack=code;execute();assert(f.power==1);
        assert(has(code==-2?L"transport-failed":code==-1?L"sent-no-reply":code?L"rejected":L"acknowledged"));
        execute();assert(f.power==1);
    }
    puts("PASS cancellation, late or missing events, restarts, hardware guards, retry veto and one send per request");
}
}
int main(){h9_idle::exercise();}
