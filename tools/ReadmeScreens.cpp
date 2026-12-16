// Documentation-only executable. Reuse the game's actual window procedures,
// controller, shaders and validation. Never load the user's project or desktop.
#include "../src/main.cpp"
#include <wincodec.h>

namespace {
constexpr int width=1360, height=808;
const fs::path output="build/readme";

void png(const char* name, const Renderer::Pixels& image) {
    ComPtr<IWICImagingFactory> factory;
    check(CoCreateInstance(CLSID_WICImagingFactory,nullptr,CLSCTX_INPROC_SERVER,IID_PPV_ARGS(&factory)));
    ComPtr<IWICStream> stream;
    check(factory->CreateStream(&stream));
    check(stream->InitializeFromFilename((output/name).c_str(),GENERIC_WRITE));
    ComPtr<IWICBitmapEncoder> encoder;
    check(factory->CreateEncoder(GUID_ContainerFormatPng,nullptr,&encoder));
    check(encoder->Initialize(stream.Get(),WICBitmapEncoderNoCache));
    ComPtr<IWICBitmapFrameEncode> frame;
    check(encoder->CreateNewFrame(&frame,nullptr));
    check(frame->Initialize(nullptr));
    check(frame->SetSize(image.width,image.height));
    WICPixelFormatGUID format=GUID_WICPixelFormat24bppBGR;
    check(frame->SetPixelFormat(&format));
    // The PNG encoder can negotiate a different layout from the swap chain.
    ComPtr<IWICBitmap> source;
    auto pixels=image.rgba;
    check(factory->CreateBitmapFromMemory(image.width,image.height,GUID_WICPixelFormat32bppRGBA,
          image.width*4,UINT(pixels.size()*4),reinterpret_cast<BYTE*>(pixels.data()),&source));
    ComPtr<IWICBitmapSource> converted;
    check(WICConvertBitmapSource(format,source.Get(),&converted));
    check(frame->WriteSource(converted.Get(),nullptr));
    check(frame->Commit());
    check(encoder->Commit());
}

// On runners without Japanese glyphs, load a private font for this process only.
void ensureJapanese(App& app) {
    HDC dc=CreateCompatibleDC(nullptr);
    auto old=SelectObject(dc,app.font);
    WORD glyph=0xffff;
    GetGlyphIndicesW(dc,L"月",1,&glyph,GGI_MARK_NONEXISTING_GLYPHS);
    SelectObject(dc,old);
    DeleteDC(dc);
    if(glyph!=0xffff)return;
    auto path=fs::absolute("build/NotoSansCJKjp-Regular.otf");
    if(!AddFontResourceExW(path.c_str(),FR_PRIVATE,nullptr))throw std::runtime_error("Japanese font missing");
    auto makeFont=[](int size,int weight){
        return CreateFontW(-size,0,0,0,weight,0,0,0,DEFAULT_CHARSET,0,0,ANTIALIASED_QUALITY,
                           0,L"Noto Sans CJK JP");
    };
    auto body=makeFont(app.px(15),FW_NORMAL),title=makeFont(app.px(23),FW_BOLD);
    if(!body||!title)throw std::runtime_error("Cannot create capture font");
    for(auto& [id,h]:app.c)SendMessageW(h,WM_SETFONT,WPARAM(body),FALSE);
    for(auto h:app.labels)SendMessageW(h,WM_SETFONT,WPARAM(h==app.heading?title:body),FALSE);
    DeleteObject(app.font);DeleteObject(app.titleFont);
    app.font=body;app.titleFont=title;app.atelierFonts();
}

Renderer::Pixels viewport(App& app) {
    Renderer::Pixels rgb;
    app.render->draw(app.shownRoom(),app.viewing?0:app.selected,app.preview,app.replaceId,&rgb);
    return rgb;
}

// WM_PRINT covers the game's GDI controls. The flip-model child supplies
// its own pixels through DX12 readback at the same client coordinates.
void editor(App& app,const char* name) {
    Renderer::Pixels page{UINT(app.px(width)),UINT(app.px(height)),{}};
    page.rgba.resize(size_t(page.width)*page.height);
    auto view=viewport(app);
    BITMAPINFO info{};
    auto& h=info.bmiHeader;
    h.biSize=sizeof(h); h.biWidth=LONG(page.width); h.biHeight=-LONG(page.height);
    h.biPlanes=1; h.biBitCount=32; h.biCompression=BI_RGB;
    HDC dc=CreateCompatibleDC(nullptr);
    void* data=nullptr;
    HBITMAP dib=CreateDIBSection(dc,&info,DIB_RGB_COLORS,&data,nullptr,0);
    if(!dc||!dib||!data)throw std::runtime_error("Capture buffer allocation failed");
    auto old=SelectObject(dc,dib);
    RECT area{0,0,h.biWidth,-h.biHeight};
    app.paintBackground(dc,area.right,area.bottom);
    POINT at{};
    for(HWND child=GetWindow(app.win,GW_CHILD);child;child=GetWindow(child,GW_HWNDNEXT)) {
        if(!IsWindowVisible(child))continue;
        RECT rc{};
        GetWindowRect(child,&rc);
        MapWindowPoints(nullptr,app.win,reinterpret_cast<POINT*>(&rc),2);
        if(child==app.view){at={rc.left,rc.top};continue;}
        int state=SaveDC(dc);
        IntersectClipRect(dc,rc.left,rc.top,rc.right,rc.bottom);
        SetViewportOrgEx(dc,rc.left,rc.top,nullptr);
        SendMessageW(child,WM_PRINT,WPARAM(dc),PRF_CLIENT|PRF_NONCLIENT|PRF_CHILDREN|PRF_ERASEBKGND);
        RestoreDC(dc,state);
    }
    GdiFlush();
    const auto* bgra=static_cast<const uint32_t*>(data);
    for(size_t i=0;i<page.rgba.size();i++){
        auto x=bgra[i];
        page.rgba[i]=0xff000000u|(x&0xff00)|((x&255)<<16)|((x>>16)&255);
    }
    SelectObject(dc,old);DeleteObject(dib);DeleteDC(dc);
    if(at.x<0||at.y<0||at.x+view.width>page.width||at.y+view.height>page.height)
        throw std::runtime_error("Viewport outside client area");
    for(UINT y=0;y<view.height;y++)
        std::copy_n(view.rgba.data()+size_t(y)*view.width,view.width,
                    page.rgba.data()+size_t(at.y+y)*page.width+at.x);
    png(name,page);
}
void photograph(App& app) {
    fs::create_directories(output);
    // Single-line edits and drop-downs test ancestor visibility in WM_PRINT.
    // Show only the capture window, off-screen, without activating it.
    if(!SetWindowPos(app.win,nullptr,GetSystemMetrics(SM_XVIRTUALSCREEN)-app.px(width)-50,
          GetSystemMetrics(SM_YVIRTUALSCREEN),app.px(width),app.px(height),
          SWP_NOZORDER|SWP_NOACTIVATE|SWP_SHOWWINDOW))throw std::runtime_error("Editor layout");
    ensureJapanese(app);
    app.layoutClient(width,height);
    UpdateWindow(app.win);
    auto& render=*app.render;
    if(!render.hasEffects())throw std::runtime_error(render.effectFailure());
    app.roomOpened();
    editor(app,"first.png");
    app.e.replace(fromJson(Parser(readFile("examples/starlight.json")).parse()));
    app.refresh(true);
    app.roomOpened();
    app.select(app.e.room().items.at(1).id);
    render.camera.zoom=1.055f;
    render.grid=false;
    editor(app,"editor.png");
    app.select(0);
    editor(app,"welcome.png");
    app.command(ROOM_TAB,BN_CLICKED);
    editor(app,"rooms.png");
    app.command(ROOM_TAB,BN_CLICKED);
    app.toggleView();
    editor(app,"showcase.png");
    app.toggleView();
    png("standard.png",viewport(app));
    for(int k:{1,2,4,6,7,8,9,11,12,13}) {
        render.visual.select(k);
        auto file=std::string(styles[k].key)+".png";
        png(file.c_str(),viewport(app));
    }
    render.visual={};
    render.grid=true;
    render.camera={};
    SendMessageW(app.c[ROOMS],LB_SETCURSEL,0,0);
    app.command(ROOMS,LBN_SELCHANGE);
    app.select(app.e.room().items.at(1).id);
    app.command(ITEM_TAB,BN_CLICKED);
    editor(app,"workshop.png");
    app.command(ITEM_TAB,BN_CLICKED);
    app.command(DUP,0);
    if(!app.preview)throw std::runtime_error("No duplicate candidate");
    render.camera.zoom=1.75f;render.camera.panZ=1.15f;
    auto place=[&](float x,float z,bool allowed,const char* file){
        app.preview->x=x;app.preview->z=z;
        app.previewStatus();
        if(bool(IsWindowEnabled(app.c.at(CONFIRM)))!=allowed)throw std::runtime_error("Invalid placement fixture");
        png(file,viewport(app));
    };
    place(1.5f,0.f,true,"valid.png");
    place(1.5f,1.f,false,"overlap.png");
    editor(app,"blocked.png");
    app.cancelPreview();
    app.select(app.e.room().items.at(2).id);
    app.beginCopy(1);
    if(!app.preview||app.visibleIndex()!=1)throw std::runtime_error("No destination preview");
    render.grid=false;
    render.camera.zoom=1.055f;
    app.preview->x=-1.9f;app.preview->z=.93f;app.preview->scale=.65f;
    app.previewStatus();
    if(!IsWindowEnabled(app.c.at(CONFIRM)))throw std::runtime_error("Copy blocked");
    editor(app,"copy.png");
    // Enter from a pending room copy to exercise the same path as F1.
    app.command(PRACTICE,BN_CLICKED);
    app.select(app.e.room().items.at(0).id);
    editor(app,"tutorial.png");
    app.command(EXAMPLE,BN_CLICKED);
    app.command(GENERATE,BN_CLICKED);
    app.command(CONFIRM,BN_CLICKED);
    app.command(MOVE_RIGHT,BN_CLICKED);
    app.command(CONFIRM,BN_CLICKED);
    app.command(EXAMPLE,BN_CLICKED);
    app.command(OTHER,BN_CLICKED);
    if(!app.preview||app.practice->lesson.completed()!=2)
        throw std::runtime_error("Tutorial example failed");
    editor(app,"tutorial-lamp.png");
    app.command(CONFIRM,BN_CLICKED);
    app.changeStyle(12); // sunset
    if(!app.practice->lesson.finished())throw std::runtime_error("Tutorial not finished");
    editor(app,"tutorial-complete.png");
    app.command(PRACTICE,BN_CLICKED);
}
}

int main() {
    SetProcessDpiAwarenessContext(DPI_AWARENESS_CONTEXT_PER_MONITOR_AWARE_V2);
    if(FAILED(CoInitializeEx(nullptr,COINIT_APARTMENTTHREADED)))return 1;
    int result=1;
    try {
        auto instance=GetModuleHandleW(nullptr);
        App app(instance,true);
        WNDCLASSW child{},parent{};
        child.hInstance=parent.hInstance=instance;
        child.lpfnWndProc=viewProc;child.lpszClassName=L"PRView";
        parent.lpfnWndProc=mainProc;parent.lpszClassName=L"PRMain";parent.hbrBackground=app.bg;
        if(!RegisterClassW(&child)||!RegisterClassW(&parent))throw std::runtime_error("Window registration");
        HWND window=CreateWindowExW(WS_EX_CONTROLPARENT,L"PRMain",L"Prompt Room DX12",
            WS_POPUP|WS_CLIPCHILDREN|WS_CLIPSIBLINGS,0,0,width,height,
            nullptr,nullptr,instance,&app);
        if(!window)throw std::runtime_error("Capture editor");
        photograph(app);
        DestroyWindow(window);
        result=0;
    } catch(const std::exception& ex){std::fprintf(stderr,"Screenshot: %s\n",ex.what());}
    CoUninitialize();
    return result;
}
