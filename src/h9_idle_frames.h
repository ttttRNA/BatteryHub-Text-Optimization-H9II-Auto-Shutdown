#pragma once
#include "drivers/sony_inzone_protocol.h"
#include <array>
#include <cstdint>
#include <algorithm>

namespace h9_idle {
using Byte=std::uint8_t;
using VendorOut=std::array<Byte,62>;
using Input=std::array<Byte,64>;
constexpr VendorOut remoteState{6,6,0x80,5,0x5a,2,0,0x80,0x2c};
#ifndef H9_MONITOR_ONLY
constexpr VendorOut powerKey{6,8,0x80,5,0x5a,4,0,1,0x11,0x18,0};
#endif
constexpr std::array<Byte,8> approvedVersion{1,1,0,0,1,1,0,0};
struct Query {Byte dest,id,size;};
constexpr Query checks[]={{0x21,1,1},{0x21,9,1},{0x41,3,8},{0x41,0x61,2}};
inline Input makeGet(unsigned index,unsigned tid) {
    if(index>=4)return {};
    Input q{2,12,1,0,0xfc,8,0x96,0xc3,checks[index].dest,checks[index].id,1,Byte(tid),Byte(tid>>8)};
    for(int i=6;i<13;i++)q[13]+=q[i];
    return q;
}
inline bool sonyEvent(const Input& r,SonyHci::Event& e) {
    return r[0]==2 && r[1]>=12 && r[1]<=62 && r[4]+3==r[1] &&
           SonyHci::ParseEvent(r.data()+2,r[1],e);
}
inline bool matches(const Input& r,const SonyHci::Event& e,unsigned index,unsigned tid) {
    if(index>=4)return false;
    auto q=checks[index];
    return e.type==0x10 && e.tid==tid && e.id==q.id && r[8]==(0x10|(q.dest>>4)) && e.payload.size()==q.size;
}
// Some replies also carry connection notifications. Match frame type and
// route, not just a 3 from the dongle or from a 5C notification.
struct Answer {int code=-1;bool changed=false;bool valid=false;};
inline Answer parseFrames(const Input& b, unsigned expected) {
    if(b[0]!=7||b[1]>59||b[2]!=0x80)return {};
    unsigned p=3,limit=p+b[1];Answer a;
    while(p<limit) {
        if(limit-p<6||b[p]!=5)return {};
        unsigned size=4+b[p+2]+256U*b[p+3], kind=b[p+1], cmd=b[p+4]+256U*b[p+5];
        if(size<6||size>limit-p)return {};
        if(kind==0x5b&&cmd==expected&&size==7&&a.code<0)a.code=b[p+6];
        else if((kind==0x5c&&cmd==0x2c80&&size==7)||(kind==0x5d&&cmd==0x2cb1&&size==18))a.changed=true;
        else return {};
        p+=size;
    }
    a.valid=p==limit;
    return a;
}
} // namespace h9_idle
