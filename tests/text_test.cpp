// UI regression checks. Synthetic device names and data only. No HID calls.
// SPDX-License-Identifier: GPL-3.0-or-later
#include "strip_view.h"
#include "icon_image.h"
#include "i18n.h"
#include <cstdio>
#include <algorithm>
using std::min;
using std::max;
#include <gdiplus.h>

const wchar_t* T(const wchar_t* s) {return s;}
std::wstring T(const std::wstring& s) {return s;}
bool icon_image::Load(const std::wstring&,int,std::vector<DWORD>&) {return false;}
BrandColor AccentColor(Accent,bool) {return {0,0,0};}
void save(kui::Canvas& cv, const wchar_t* file) {
    CLSID png={0x557cf406,0x1a04,0x11d3,{0x9a,0x73,0x00,0x00,0xf8,0x1e,0xf3,0x2e}};
    Gdiplus::Bitmap b(cv.w,cv.h,cv.w*4,PixelFormat32bppPARGB,(BYTE*)cv.px);
    if(b.Save(file,&png,nullptr)!=Gdiplus::Ok) std::exit(2);
}
#include <fstream>
#include <sstream>

int main(int argc, char** argv) {
    const bool patched = argc == 1 || std::string(argv[1]) != "original";
    const bool compare = argc>1 && std::string(argv[1]) == "compare";
    Gdiplus::GdiplusStartupInput input;
    ULONG_PTR token;
    if(Gdiplus::GdiplusStartup(&token,&input,nullptr)!=Gdiplus::Ok) return 1;
    kui::WindowsIcons(true);
    auto blank=[](int w, int h, unsigned color=0xffffff){
        auto cv=std::make_unique<kui::Canvas>(w,h,1);
        cv->Clear(kui::X(color));
        return cv;
    };
    std::vector<WidgetItem> items(2);
    items[0].kind=DeviceKind::Mouse;
    items[0].name=L"Wireless Mouse";
    items[0].color=0x6B7280;
    items[0].percent=75;
    items[0].charging=true;
    items[1].kind=DeviceKind::Headset;
    items[1].name=L"USB Headset";
    items[1].percent=83;
    items[1].color=0x007fff;
    std::vector<RECT> rects;
    strip_view::Look look;
    look.plate=true;
    look.dark=false;
    look.stacked=true;
    look.clear=0xff34395b;
    RECT body{};
    const std::wstring prefix=patched?L"new-":L"old-";
    auto strip=strip_view::Strip(items,1920,48,look,L"",rects);
    auto a=strip_view::Card(&items[0],L"",false,look,body);
    auto b=strip_view::Card(&items[1],L"",false,look,body);
    save(*strip,(prefix+L"strip.png").c_str());
    save(*a,(prefix+L"mouse.png").c_str());
    save(*b,(prefix+L"headphones.png").c_str());
    auto panel=blank(616,196);
    auto text=[&](const std::wstring& s,int x,int y,int size,int weight,unsigned c){
        panel->Text(s,x,y,0,24,size,weight,kui::X(c));
    };
    text(patched?L"优化版":L"原版",25,12,16,700,patched?0x007565:0x3e4c61);
    text(L"1.1.5",86,12,13,400,0x657185);
    text(L"局部放大 5 倍",486,12,13,400,0x657185);
    const int startX=body.left+43,startY=body.top+18;
    for (int y=0;y<18;y++) for (int x=0;x<113;x++) {
        const auto color=a->px[(startY+y)*a->w+startX+x];
        panel->Box(25+x*5,42+y*5,5,5,0,color);
    }
    panel->Box(24,138,567,1,0,kui::X(0xe4e9ef));
    for (int y=0;y<22;y++) for (int x=0;x<140;x++) {
        panel->px[(y+155)*616+x+24]=a->px[(y+startY-2)*a->w+startX+x];
        panel->px[(y+155)*616+x+168]=b->px[(y+startY-2)*b->w+startX+x];
    }
    text(L"电池电量",340,154,14,700,0x18181b);
    panel->Box(469,145,120,42,9,kui::X(0x34395b));
    for(int y=0;y<40;++y)for(int x=0;x<strip->w;++x)
        panel->px[(146+y)*616+529-strip->w/2+x]=strip->px[(y+4)*strip->w+x];
    if (!patched) {
        std::ofstream out("baseline.bin",std::ios::binary);
        out.write((char*)panel->px,616*196*4);
    } else if(compare) {
        auto page=blank(616,404,0xeff3f7);
        std::ifstream in("baseline.bin",std::ios::binary);
        if(!in.read((char*)page->px,616*196*4))return 3;
        page->Stamp(*panel,0,208,0,1);
        save(*page,L"BatteryHub-comparison.png");
    }
    std::ofstream log(patched?"new-layout.txt":"old-layout.txt");
    for(int scale : {100,125,150,175,200}) for(int d : {0,1}) for(int style=0;style<4;++style)
    for(int compactSize : {0,1}) for(int pct : {0,8,75,100}) {
        look.scale=scale/100.0f;
        look.dark=d; look.smaller=compactSize; look.stacked=style==1||style==3; look.barOnly=style==3; look.ring=style==2;
        items[0].percent=pct;
        auto pic=strip_view::Strip(items,1920,48*scale/100,look,L"",rects);
        if(!pic||!pic->px||rects.size()!=2||rects.back().right!=pic->w)return 4;
        log<<scale<<" "<<d<<" "<<style<<" "<<compactSize<<" "<<pct<<" "<<pic->w<<" "<<pic->h;
        for(const auto& r:rects)log<<" "<<r.left<<" "<<r.right;
        if(pct==75&&style==1){
            for(const auto& it:items){
                auto card=strip_view::Card(&it,L"",false,look,body);
                log<<" "<<card->w<<" "<<card->h<<" "<<body.left<<" "<<body.right;
            }
        }
        log<<"\n";
    }
    kui::Canvas test(800,32,1);
    for (int px=7;px<=28;px++) for(int wt:{400,600,700}) {
        for(const wchar_t* t:{L"Wireless Mouse",L"USB Headset",L"0123456789 100%+#",L"ABCDEFGHIJKLMNOPQRSTUVWXYZ",L"abcdefghijklmnopqrstuvwxyz",L"鼠标 · 蓝牙耳机 100%",L"ÉéAñüøÅçgjqp !?*/@_()[]",L"电池电量，连接状态，百分号很长的设备名称 · 无线耳机",L"..."}) {
            test.Clear(0xffffffff);
            float w=test.Text(t,4,0,785,32,(float)px,wt,0xff18181bu);
            if(w<=0||std::none_of(test.px,test.px+test.w*test.h,[](unsigned v){return v!=0xffffffff;}))return 5;
            log<<w<<"\n";
        }
    }
    kui::Trim();
    Gdiplus::GdiplusShutdown(token);
    if (!log.flush()) return 6;
    puts("PASS 320 layouts and 594 text samples");
    return 0;
}

