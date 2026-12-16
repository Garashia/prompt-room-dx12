#pragma once
#include <commctrl.h>
#include <objidl.h>
namespace Gdiplus { using std::min; using std::max; }
#include <gdiplus.h>

// Native controls still own input, focus, accessibility and IME composition.
// Draw on a private DC so PRINTCLIENT and a normal paint share the same origin.
namespace art {
constexpr unsigned night=0x191831, moon=0xffda96, pearl=0xfff8ed, ink=0x372f4d,
    muted=0x756478, paper=0xfff8ed, field=0xfffdf9, petal=0xf1e6df,
    iris=0x685097, wine=0x9b424f, haze=0xbeb7d5, mist=0x353351, line=0xe3d3c7;
inline COLORREF rgb(unsigned n){return RGB((n>>16)&255,(n>>8)&255,n&255);}
inline Gdiplus::Color color(unsigned n){return Gdiplus::Color(n|0xff000000u);}
struct Runtime {
    ULONG_PTR token{};
    Runtime(){
        Gdiplus::GdiplusStartupInput init;
        if(Gdiplus::GdiplusStartup(&token,&init,nullptr)!=Gdiplus::Ok)
            throw std::runtime_error("GDI+ startup");
        INITCOMMONCONTROLSEX controls{sizeof(INITCOMMONCONTROLSEX),ICC_STANDARD_CLASSES};
        InitCommonControlsEx(&controls);
    }
    ~Runtime(){Gdiplus::GdiplusShutdown(token);}
};
struct Surface {
    HDC target,dc;
    HBITMAP bmp;
    HGDIOBJ prev;
    int w,h;
    Surface(HDC to,int width,int height):target(to),w(width),h(height){
        dc=CreateCompatibleDC(to);
        bmp=CreateCompatibleBitmap(to,w,h);
        prev=SelectObject(dc,bmp);
    }
    ~Surface(){
        BitBlt(target,0,0,w,h,dc,0,0,SRCCOPY);
        SelectObject(dc,prev);DeleteObject(bmp);DeleteDC(dc);
    }
};

struct Canvas {
    Gdiplus::Graphics g;
    int dpi;
    Canvas(HDC dc,int resolution):g(dc),dpi(resolution){
        g.SetSmoothingMode(Gdiplus::SmoothingModeAntiAlias);
        g.SetPageUnit(Gdiplus::UnitPixel);
        g.ScaleTransform(dpi/96.f,dpi/96.f);
    }
    int px(int x)const{return MulDiv(x,dpi,96);}
    void clear(unsigned n){g.Clear(color(n));}
    void rect(int x,int y,int w,int h,int r,unsigned fill,unsigned stroke=0,int weight=1){
        if(w<2||h<2)return;
        Gdiplus::GraphicsPath p;
        int d=std::min({r*2,w-1,h-1});
        p.AddArc(x,y,d,d,180,90);p.AddArc(x+w-d-1,y,d,d,270,90);
        p.AddArc(x+w-d-1,y+h-d-1,d,d,0,90);p.AddArc(x,y+h-d-1,d,d,90,90);
        p.CloseFigure();
        Gdiplus::SolidBrush b(color(fill));g.FillPath(&b,&p);
        if(stroke){Gdiplus::Pen pen(color(stroke),float(weight));g.DrawPath(&pen,&p);}
    }
    void rule(int x,int y,int X,int Y,unsigned n,float thickness=1.5f){
        Gdiplus::Pen pen(color(n),thickness);
        pen.SetStartCap(Gdiplus::LineCapRound);pen.SetEndCap(Gdiplus::LineCapRound);
        g.DrawLine(&pen,x,y,X,Y);
    }
    void dot(int x,int y,int r,unsigned n){
        Gdiplus::SolidBrush b(color(n));g.FillEllipse(&b,x-r,y-r,r*2,r*2);
    }
    void star(int x,int y,int r,unsigned n){
        int a=std::max(1,r/4);
        Gdiplus::Point p[]={{x,y-r},{x+a,y-a},{x+r,y},{x+a,y+a},
                            {x,y+r},{x-a,y+a},{x-r,y},{x-a,y-a}};
        Gdiplus::SolidBrush b(color(n));g.FillPolygon(&b,p,8);
    }
    void crescent(int x,int y,int r,unsigned n,unsigned cut){
        dot(x,y,r,n);dot(x+r/3,y-r/3,r*9/10,cut);
        star(x+r/2,y-r/2,r/3,n);star(x+r,y+r/4,r/5,n);
    }
    void text(const std::wstring& s,HFONT font,int x,int y,int w,int h,unsigned n,
              UINT flags=DT_LEFT|DT_SINGLELINE|DT_VCENTER|DT_END_ELLIPSIS){
        HDC dc=g.GetHDC();
        auto old=SelectObject(dc,font);SetTextColor(dc,rgb(n));SetBkMode(dc,TRANSPARENT);
        RECT rc{px(x),px(y),px(x+w),px(y+h)};
        DrawTextW(dc,s.c_str(),int(s.size()),&rc,DT_NOPREFIX|flags);
        SelectObject(dc,old);g.ReleaseHDC(dc);
    }
    // Tiny furniture vignettes for the prompt suggestions.
    void vignette(int k,int x,int y){
        if(k==0){
            dot(x-3,y-4,9,0xffd78d);dot(x,y-7,8,0x514676);
            rect(x-12,y-1,25,10,4,0xd99b7b);rect(x-13,y-4,6,12,3,0xf6c494);
            rect(x+7,y-4,6,12,3,0xf6c494);
        }else if(k==1){
            rule(x-8,y+7,x-5,y-2,moon,3);rule(x+8,y+7,x+5,y-2,moon,3);
            rect(x-13,y-4,27,6,3,0x84c9cf);star(x-3,y-9,6,0xb5efef);
        }else{
            rule(x,y,x,y+9,moon,2);rule(x-5,y+9,x+5,y+9,moon,2);
            dot(x,y-4,8,moon);rule(x-11,y,x+11,y-7,0xfb9969,2);
        }
        star(x+9,y-11,3,pearl);
    }
};
}
