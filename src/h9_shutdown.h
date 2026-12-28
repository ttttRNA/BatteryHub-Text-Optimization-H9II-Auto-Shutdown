#pragma once
#include <windows.h>
#include <winevt.h>
#include <cwchar>
#include <cstdint>
#include <array>
#if defined(_MSC_VER)
#pragma comment(lib,"wevtapi.lib")
#endif

namespace h9_idle {
enum class Operation { Unknown, Shutdown, Restart };
inline Operation operation(const wchar_t* name) {
    if(!name)return Operation::Unknown;
    if(!wcscmp(name,L"关闭电源")||!wcscmp(name,L"关机")||!_wcsicmp(name,L"power off")||
       !_wcsicmp(name,L"shutdown")||!_wcsicmp(name,L"shut down"))return Operation::Shutdown;
    if(!wcscmp(name,L"重启")||!wcscmp(name,L"重新启动")||!_wcsicmp(name,L"restart"))return Operation::Restart;
    return Operation::Unknown;
}
// Both messages carry a bit mask. CRITICAL can accompany a genuine power-off.
// Never accept LOGOFF, CLOSEAPP (Restart Manager), or unknown bits.
inline bool powerSessionFlags(LPARAM flags){
    return (static_cast<ULONG_PTR>(flags)&~ULONG_PTR(ENDSESSION_CRITICAL))==0;
}
inline bool approvedEnd(bool enabled,bool committed,bool queried,bool shutting,LPARAM flags,
                        Operation kind) {
    return enabled&&committed&&queried&&shutting&&powerSessionFlags(flags)&&kind==Operation::Shutdown;
}
struct Evt {
    EVT_HANDLE h=nullptr;
    ~Evt(){if(h)EvtClose(h);}
};
using Stamp=unsigned long long;
inline Stamp wallTimeMs(){
    FILETIME f{};GetSystemTimeAsFileTime(&f);
    return ((Stamp(f.dwHighDateTime)<<32)|f.dwLowDateTime)/10000;
}
struct PowerEvent {
    Operation kind=Operation::Unknown;
    Stamp at=0,id=0;
    DWORD error=0;
};
// Read three typed fields only. Use one query for the newest 1074 of ANY kind.
// An unrecognised action must supersede a previous power-off.
inline PowerEvent latestPowerEvent(){
    Evt results{EvtQuery(nullptr,L"System",L"*[System[Provider[@Name='User32'] and EventID=1074]]",
                         EvtQueryChannelPath|EvtQueryReverseDirection)};
    auto failed=[](){return PowerEvent{Operation::Unknown,0,0,GetLastError()};};
    if(!results.h)return failed();
    Evt ev;DWORD got=0;
    if(!EvtNext(results.h,1,&ev.h,120,0,&got)||got!=1)return failed();
    LPCWSTR fields[]={L"Event/EventData/Data[@Name='param5']",L"Event/System/TimeCreated/@SystemTime",
                      L"Event/System/EventRecordID"};
    Evt context{EvtCreateRenderContext(3,fields,EvtRenderContextValues)};
    if(!context.h)return failed();
    alignas(EVT_VARIANT) std::array<BYTE,768> buf{};DWORD used=0,count=0;
    if(!EvtRender(context.h,ev.h,EvtRenderEventValues,DWORD(buf.size()),buf.data(),&used,&count))
        return failed();
    auto v=reinterpret_cast<const EVT_VARIANT*>(buf.data());
    if(count!=3||v[1].Type!=EvtVarTypeFileTime||v[2].Type!=EvtVarTypeUInt64)
        return {Operation::Unknown,0,0,ERROR_INVALID_DATA};
    return {v[0].Type==EvtVarTypeString?operation(v[0].StringVal):Operation::Unknown,
            v[1].FileTimeVal/10000,v[2].UInt64Val,0};
}
inline Operation latestOperation(bool recent=true){
    const auto e=latestPowerEvent();
    const auto now=wallTimeMs();
    return !recent || (e.at && now>=e.at && now-e.at<=60000) ? e.kind : Operation::Unknown;
}
// Accept only evidence tied to this request. A cancelled session, a clock
// reversal, an old event, or a later contradictory action fails closed.
inline bool currentEvent(const PowerEvent& e,Stamp request,Stamp now,Stamp cancelled){
    return !e.error&&e.id&&e.at&&request&&now>=request&&now-request<=300000&&
           e.at>cancelled&&e.at<=now&&
           (e.at>=request || request-e.at<=15000) && now-e.at<=60000;
}
inline bool temporaryFailure(DWORD error){
    return error==ERROR_TIMEOUT || error==RPC_S_SERVER_UNAVAILABLE ||
           error==RPC_S_CALL_FAILED || error==ERROR_SERVICE_NOT_ACTIVE ||
           error==ERROR_SHUTDOWN_IN_PROGRESS;
}
inline Operation decidePower(const PowerEvent& early,const PowerEvent& last,
                             Stamp request,Stamp now,Stamp cancelled){
    const bool first=currentEvent(early,request,now,cancelled);
    if(last.error){
        // Only a temporary service failure can fall back to an observation
        // from this specific QUERY. A missing/deleted or malformed record cannot.
        return temporaryFailure(last.error)&&first&&now-request<=15000 ? early.kind : Operation::Unknown;
    }
    if(!currentEvent(last,request,now,cancelled))return Operation::Unknown;
    if(first&&(early.kind!=last.kind||early.id>last.id||early.at>last.at))
        return Operation::Unknown;
    return last.kind;
}
} // namespace h9_idle
