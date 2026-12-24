// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include "devices.h"
#include "h9_idle.h"
#include "i18n.h"
#include "krispy_win.h"
#include "krispy_menu.h"
#include <algorithm>
#include <string>
#include <cwchar>

// All four entry points use this live check. A label, recorded measurement
// or Bluetooth-only entry must never authorize a power command.
namespace h9_ui {
using Manual=h9_idle::Manual;
using kui::Canvas;
using kui::Col;
inline bool ReceiverKey(const std::wstring& key) {
    return !_wcsicmp(key.c_str(),L"inzone:0FA8") || !_wcsicmp(key.c_str(),L"hsc:054C:0FA8");
}
inline bool Candidate(const DeviceStatus& d) {
    return d.connected && !d.asleep && d.percent>=0 && d.percent<=100 &&
        d.kind==DeviceKind::Headset && d.vid==0x054c && d.pid==0x0fa8 && ReceiverKey(d.key);
}
// UI thread only. This callback rechecks the current sample and poll age in
// the main window even if the history viewer or a popup has been open a while.
inline bool (*liveCheck)(const std::wstring&)=nullptr;
inline bool Live(const std::wstring& key) {
    return ReceiverKey(key) && liveCheck && liveCheck(key);
}
inline bool Request(const std::wstring& key) {
    return Live(key) && h9_idle::manualStatus()==Manual::Ready && h9_idle::powerOffNow();
}

inline const wchar_t* Feedback(Manual state) {
    switch (state) {
        case Manual::Checking: return T(L"Checking the receiver...");
        case Manual::Sent: return T(L"Power-off request acknowledged.");
        case Manual::Unconfirmed: return T(L"No reply. Check the headset.");
        case Manual::NoLink: return T(L"Check the PC receiver and headset.");
        case Manual::Firmware: return T(L"Check firmware or update status.");
        case Manual::Unavailable: return T(L"Receiver check failed. Try again later.");
        case Manual::Recent: return T(L"Power-off already requested.");
        default: return T(L"Power off now. Bluetooth audio stops.");
    }
}

// Give the destructive action its own row after the existing device actions.
// The accessible native menu gets the complete warning as a single label.
inline bool AppendPower(kmenu::Menu& menu,HMENU sub,UINT id,const std::wstring& key) {
    if (!Live(key)) return false;
    const auto state=h9_idle::manualStatus();
    const bool ready=state==Manual::Ready;
    if (!AppendMenuW(sub,MF_SEPARATOR,0,nullptr)) return false;
    if (!AppendMenuW(sub,MF_STRING|(ready?0:MF_GRAYED),id,Feedback(state))) return false;
    auto& row=menu.decor[id];
    row.bad=true;
    row.icon="power";
    if (ready) {
        row.text=T(L"Power off now");
        row.right=T(L"Stops BT audio");
    }
    return true;
}

class PowerWindow : public kwin::Window {
protected:
    static constexpr int ID_POWER=20;
    struct Power {
        float x=0, y=0, w=0;
        h9_idle::Manual state=h9_idle::Manual::Ready;
        bool extended=false;
        explicit operator bool() const { return w>0; }
        bool ready() const { return state==h9_idle::Manual::Ready; }
    };
    std::wstring powerKey_;
    int powerPage_=-1;
    h9_idle::Manual painted_=h9_idle::Manual::Ready;
    bool timing_=false;

    const wchar_t* PowerHint(const Power& b) const {
        if (!b || (b.ready() && hover!=ID_POWER && focus!=ID_POWER)) return L"";
        return Feedback(b.state);
    }
    float PowerWidth(Canvas& c) {
        return std::min(156.0f,42.0f+c.Width(T(L"Power off headset"),12,700));
    }
    void PaintPower(Canvas& c, const Power& b) {
        if (!b) return;
        using h9_idle::Manual;
        bool hot=b.ready() && hover==ID_POWER, down=hot && pressed==ID_POWER;
        const bool done=b.state==Manual::Sent, busy=b.state==Manual::Checking;
        const Col ink=b.ready() ? t().bad : done ? t().good : busy ? t().sky : t().warn;
        const float radius=pixel()?9.0f:10.0f;
        const auto bg=kui::Mix(t().panel,ink,down?0.23f:hot?0.16f:dark?0.15f:0.09f);
        c.Box(b.x,b.y,b.w,30,radius,bg);
        FocusRing(c,ID_POWER,b.x,b.y,b.w,30,radius);
        const float cx=b.x+(b.extended?17.0f:15.0f),cy=b.y+15+(down?0.75f:0);
        if (busy) {
            for (int i=-1;i<=1;++i) c.Disc(cx+5*i,cy,1.6f,ink);
        } else if (done) {
            c.Icon("check",cx-8,cy-8,16,ink,2.6f);
        } else {
            c.Arc(cx,cy+0.8f,6.4f,1.8f,0.76f,ink,0.12f);
            c.Line(cx,cy-7,cx,cy-0.6f,1.85f,ink);
        }
        if (b.extended)
            c.Text(T(L"Power off headset"),b.x+31,b.y,b.w-40,30,12,700,ink,kui::Center);
    }
    // Hot targets are hit-tested back to front. Register this after the card
    // so that even a disabled/busy button consumes clicks on its own area.
    void RegisterPower(const Power& b,const std::wstring& key,const std::wstring& name,int page) {
        if (!b) return;
        powerKey_=key;
        powerPage_=page;
        const auto label=b.ready()?T(L"Power off now. Bluetooth audio stops."):PowerHint(b);
        Hot(ID_POWER,b.x,b.y,b.w,30,name+L", "+label,kwin::Role::Button,b.ready());
        if (wnd && !b.ready() && !timing_) { Every(120); timing_=true; }
    }
    void TriggerPower(const std::wstring& key) {
        if (key.empty() || key!=powerKey_ || !Request(key)) return;
        if (wnd && h9_idle::manualStatus()!=h9_idle::Manual::Ready && !timing_) {
            Every(120); timing_=true;
        }
        focus=hover=0;
        Repaint();
    }
    void Tick() override {
        const auto state=h9_idle::manualStatus();
        if (state!=painted_) Repaint();
        if (state==h9_idle::Manual::Ready) { Every(0); timing_=false; }
    }
    bool Message(UINT msg, WPARAM wp, LPARAM lp, LRESULT& result) override {
        // Holding down a keyboard button is still a single deliberate action.
        result=0;
        return msg==WM_KEYDOWN && (wp==VK_SPACE || wp==VK_RETURN) &&
               focus==ID_POWER && (lp & (1L<<30))!=0;
    }
};
} // namespace h9_ui
