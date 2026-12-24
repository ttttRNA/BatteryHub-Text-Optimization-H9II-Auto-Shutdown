// SPDX-License-Identifier: GPL-3.0-or-later
// No Windows APIs, driver, HID device, audio stream or actual power command.
#include "../src/h9_manual.h"
#include <cassert>
#include <cstdio>
#include <vector>
using namespace h9_idle;

struct MockLink {
    int rf=1, ota=0;
    bool fw=true;
    int failAt=-1, change=0;
    std::vector<unsigned> reads;
    bool query(unsigned index) {
        assert(index<3); // Bluetooth is not required for a deliberate power-off
        reads.push_back(index);
        return int(index)!=failAt;
    }
    bool drain() {
        if (change==1) rf=0;
        if (change==2) ota=1;
        if (change==3) fw=false;
        return failAt!=3;
    }
};
int main() {
    assert(manualFresh(100,100,false,false));
    assert(manualFresh(100,100+ManualDeadline,false,false));
    assert(!manualFresh(100,99,false,false));
    assert(!manualFresh(100,101+ManualDeadline,false,false));
    assert(!manualFresh(100,100,true,false));
    assert(!manualFresh(100,101,false,true));
    assert(!manualRecent(0,50));
    assert(manualRecent(20,19));
    assert(manualRecent(20,20+ManualCooldown-1));
    assert(!manualRecent(20,20+ManualCooldown));
    unsigned cases=0, sends=0;
    for (int rf : {-1,0,1,2}) for (int ota : {-1,0,1}) for (bool fw : {false,true})
    for (int failure=-1; failure<=3; ++failure) for(int change=0; change<=3; ++change)
    for (int cancelled=-1;cancelled<4;++cancelled) for (bool reply : {false,true}) {
        MockLink l{rf,ota,fw,failure,change,{}};
        int calls=0,checks=0;
        const Manual result=checkManual(l,[&]{return checks++!=cancelled;},[&] {
            ++calls; return reply ? Manual::Sent : Manual::Unconfirmed;
        });
        const bool expected=rf==1 && ota==0 && fw && failure<0 && !change && cancelled<0;
        assert(calls==(expected?1:0));
        if (expected) {
            assert((l.reads==std::vector<unsigned>{0,1,2}));
            assert(result==(reply?Manual::Sent:Manual::Unconfirmed));
        } else {
            assert(result==Manual::Firmware || result==Manual::NoLink || result==Manual::Unavailable);
        }
        ++cases; sends+=calls;
    }
    assert(cases==4800 && sends==2);
    printf("PASS: %u manual power combinations. One simulated send per valid request, including a missing acknowledgement.\n",cases);
}
