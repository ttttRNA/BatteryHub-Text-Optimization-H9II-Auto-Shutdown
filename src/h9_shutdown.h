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
inline bool approvedEnd(bool enabled,bool committed,bool queried,bool shutting,LPARAM flags,
                        Operation kind) {
    return enabled&&committed&&queried&&shutting&&flags==0&&kind==Operation::Shutdown;
}
struct Evt {
    EVT_HANDLE h=nullptr;
    ~Evt(){if(h)EvtClose(h);}
};
// Read only the shutdown type. No identifiers, message text or process names.
// Both 'restart' and 'power off' generate WM_ENDSESSION with flags==0.
inline Operation latestOperation(bool recent=true){
    const wchar_t* path=recent?
        L"*[System[Provider[@Name='User32'] and EventID=1074 and TimeCreated[timediff(@SystemTime) >= 0 and timediff(@SystemTime) <= 60000]]]":
        L"*[System[Provider[@Name='User32'] and EventID=1074]]";
    Evt results{EvtQuery(nullptr,L"System",path,EvtQueryChannelPath|EvtQueryReverseDirection)};
    if(!results.h)return Operation::Unknown;
    Evt ev;DWORD got=0;
    if(!EvtNext(results.h,1,&ev.h,150,0,&got)||got!=1)return Operation::Unknown;
    LPCWSTR field[]={L"Event/EventData/Data[@Name='param5']"};
    Evt context{EvtCreateRenderContext(1,field,EvtRenderContextValues)};
    if(!context.h)return Operation::Unknown;
    alignas(EVT_VARIANT) std::array<BYTE,512> buf{};DWORD used=0,count=0;
    if(!EvtRender(context.h,ev.h,EvtRenderEventValues,DWORD(buf.size()),buf.data(),&used,&count)||count!=1)
        return Operation::Unknown;
    auto value=reinterpret_cast<const EVT_VARIANT*>(buf.data());
    return value->Type==EvtVarTypeString?operation(value->StringVal):Operation::Unknown;
}
} // namespace h9_idle
