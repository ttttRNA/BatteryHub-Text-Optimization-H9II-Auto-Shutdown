// No device access. A real one-minute run of the production countdown using
// idle observations captured from the USB receiver plus virtual boundary tests.
#include "../src/h9_idle_frames.h"
#include "../src/h9_idle_model.h"
#include "../src/h9_shutdown.h"
#include <cassert>
#include <cstdio>
#include <cstring>
using namespace h9_idle;
constexpr Ms base=13300000000000ULL;
static Sample at(Ms t, Status state=Status::Counting,Ms gen=2){
    return {t,t+base,gen,state};
}
static void fill(Countdown& c,Ms duration,Ms start=0,Ms gen=2){
    for(Ms i=0;i<duration;i+=2000)assert(!c.observe(at(start+i,Status::Counting,gen)));
    assert(!c.observe(at(start+duration-1,Status::Counting,gen)));
}
static void deadlines(){
    for(unsigned m:{1,3,10,30,90,1440}){
        const Ms length=m*OneMinute;
        Countdown a(m,0);
        fill(a,length);assert(a.observe(at(length)));
        assert(a.confirmed(at(length+320)));
        for(auto state:{Status::PCHasAudio,Status::MicActive,Status::BluetoothBusy,Status::Unavailable,
                     Status::Checking,Status::Waiting,Status::Firmware,Status::Suspended}){
            Countdown c(m,0);fill(c,length);
            assert(c.observe(at(length)));
            assert(!c.confirmed(at(length+20,state)));
            assert(!c.observe(at(length+50)));
            assert(c.view.seconds==m*60);
        }
        Countdown b(m,0);
        fill(b,length);
        assert(!b.observe(at(length,Status::Counting,3)));
        assert(b.view.seconds==m*60);
        fill(b,length,length,3);assert(b.observe(at(2*length,Status::Counting,3)));
        assert(!b.confirmed(at(2*length+60,Status::Counting,4)));
        Countdown g(m,0);fill(g,length);
        assert(!g.observe(at(length+12000)));assert(g.view.seconds==m*60);
        assert(!g.observe(at(15)));assert(g.view.seconds==m*60);
    }
    Countdown off(0,0),corrupt(5000,0);
    assert(!off.observe(at(0))&&!off.observe(at(100000000)));
    assert(!corrupt.observe(at(0))&&!corrupt.observe(at(100000000)));
    puts("PASS 1,3,10,30,90,1440 min thresholds, activity, uncertain data, final recheck and disabled mode");
}
static void reboot(){
    for(unsigned m:{1,30}){
        const Ms limit=m*OneMinute;
        Checkpoint saved{base-limit/3,limit/3,m,1};
        Countdown shortGap(m,0,saved);
        assert(!shortGap.observe(at(0)));
        assert(shortGap.view.seconds==m*20);
        fill(shortGap,limit/3);assert(shortGap.observe(at(limit/3)));
        auto overdue=saved;overdue.utc=base-2*limit;
        Countdown late(m,0,overdue);
        assert(!late.observe(at(0,Status::Waiting)));
        assert(!late.observe(at(8000)));
        assert(late.view.state==Status::ResumeCheck&&late.view.seconds==60);
        fill(late,OneMinute,8000);assert(late.observe(at(68000)));
        assert(late.confirmed(at(68100)));
        for(auto why:{Status::BluetoothBusy,Status::MicActive,Status::PCHasAudio,Status::Unavailable}){
            Countdown c(m,0,overdue);assert(!c.observe(at(0,why)));
            assert(!c.observe(at(1000)));assert(c.view.seconds==m*60&&c.view.state==Status::Counting);
            Countdown d(m,0,overdue);fill(d,60000);
            assert(!d.observe(at(60000,why)));assert(!d.observe(at(61500)));assert(d.view.seconds==m*60);
        }
        Countdown stale(m,0,overdue);assert(!stale.observe(at(125000)));assert(stale.view.state==Status::Counting);
        assert(!saved.usable(saved.utc-1,m));assert(!saved.usable(base,m+2));
        saved.quiet=limit+1;assert(!saved.usable(base,m));
        saved.format=0;assert(!saved.usable(base,m));
    }
    puts("PASS short gap carry, overdue +60 s, interruption, incompatible/superseded checkpoints, reconnect timeout");
}
static void requests(){
    VendorOut key{6,8,128,5,0x5a,4,0,1,0x11,24,0};
    assert(key==powerKey);
    for(unsigned i=0;i<4;i++){
        auto q=makeGet(i,0x7381);assert(q[10]==1&&q[13]==Byte(0x96+0xc3+q[8]+q[9]+1+0x81+0x73));
    }
    Input a{7,7,128,5,0x5b,3,0,0x80,0x2c,3};
    assert(parseFrames(a,0x2c80).code==3);
    a[9]=24;assert(parseFrames(a,0x2c80).code==24);
    a[9]=28;assert(parseFrames(a,0x2c80).code==28);
    a[2]=0;assert(!parseFrames(a,0x2c80).valid);
    a[2]=128;a[4]=0x5c;assert(parseFrames(a,0x2c80).code==-1);
    Input ack{7,7,128,5,0x5b,3,0,1,0x11,0};
    assert(parseFrames(ack,0x1101).code==0&&!parseFrames(ack,0x2c80).valid);
    Input combined{7,32,128,5,0x5c,3,0,0x80,0x2c,3,5,0x5d,14,0,0xb1,0x2c};
    Byte end[]={5,0x5b,3,0,0x80,0x2c,24};
    std::copy(end,end+7,combined.begin()+28);
    auto value=parseFrames(combined,0x2c80);
    assert(value.valid&&value.changed&&value.code==24);
    for(int n=0;n<256;n++){
        auto b=combined;b[1]=Byte(n);auto parsed=parseFrames(b,0x2c80);
        if(n!=32)assert(parsed.code<0);
    }
    for(unsigned i=0;i<64;i++)for(int v=0;v<256;v++){
        auto b=combined;b[i]=Byte(v);
        auto parsed=parseFrames(b,0x2c80);
        if(parsed.code==3)assert(i==34&&v==3&&parsed.changed);
    }
    puts("PASS fixed power and GETs, local vs remote, notifications, reply checks and 16384 frame mutations");
}
static void ui(){
    assert(custom(L"1")==1&&custom(L"60")==60&&custom(L"1440")==1440&&custom(L"023")==23);
    for(auto x:{L"",L"0",L"-2",L"2.5",L" 3",L"1441",L"99999999",L"3;4",L"1x"})assert(!custom(x));
    for(auto m:{0,1,12,30,1440})for(unsigned t:{0,60,1800,86400}){
        View v{Status::ResumeCheck,t,unsigned(m)};auto w=View::decode(v.encode());
        assert(w.state==v.state&&w.minutes==v.minutes&&w.seconds==t);
    }
    for(int mask=0;mask<16;mask++)for(LPARAM f:{0LL,1LL,2LL,0x40000000LL,0x80000000LL})
        for(auto op:{Operation::Unknown,Operation::Shutdown,Operation::Restart}){
            bool yes=approvedEnd(mask&1,mask&2,mask&4,mask&8,f,op);
              assert(yes==(mask==15&&(f==0||f==0x40000000LL)&&op==Operation::Shutdown));
        }
    assert(operation(L"关闭电源")==Operation::Shutdown&&operation(L"重启")==Operation::Restart);
    assert(operation(L"restart")==Operation::Restart&&operation(L"unknown")==Operation::Unknown);
    puts("PASS custom minute validation, status encoding and 240 power transition combinations");
}
static void oneMinute(){
    Countdown a(1,0),b(30,0,{base-2200000,0,30,1}),c(1,0),d(30,0);
    auto start=GetTickCount64();
    ULONGLONG log=0;bool interrupted=false;
    for(;;){
        Ms elapsed=GetTickCount64()-start;
        bool first=a.observe(at(elapsed)),second=b.observe(at(elapsed));
        bool busy=elapsed>=25000&&elapsed<30000;
        if(busy)interrupted=true;
        assert(!c.observe(at(elapsed,busy?Status::BluetoothBusy:Status::Counting)));
        assert(!d.observe(at(elapsed)));
        assert(first==second);
        if(elapsed>=log||first){
            printf("%llu ms  idle=%u resume=%u interrupted=%u regular30=%u\n",elapsed,a.view.seconds,b.view.seconds,c.view.seconds,d.view.seconds);
            log+=10000;
        }
        if(first){
            assert(elapsed>=OneMinute&&elapsed<OneMinute+1200&&interrupted&&c.view.seconds>=28);
            assert(a.confirmed(at(elapsed+10))&&b.confirmed(at(elapsed+10)));
            puts("PASS 60 s real-time test; no I/O to devices or Windows power management");break;
        }
        Sleep(100);
    }
}
int main(int argc,char**argv){
    setvbuf(stdout,nullptr,_IONBF,0);
    deadlines();reboot();requests();ui();
    if(argc==2&&strcmp(argv[1],"minute")==0)oneMinute();
    return 0;
}
