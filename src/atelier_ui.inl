// One stage, one task card. A drawer never covers the projected room.
// All dimensions are logical client pixels at 96 DPI.
int clientW=0,clientH=0,drawer=0,stageX=0,stageW=0,stageBottom=0;
int pageX=0,pageY=0,pageH=0,splitY=0,dockX=0,dockY=0,dockW=0;
bool viewing=false,gridBeforeView=false,extendedBar=false;
HWND hot=nullptr;
HFONT logo=nullptr;
struct Field {int x,y,w,h;HWND handle;};
std::vector<Field> fields;
static constexpr const wchar_t* prompts[]={L"三日月の白いソファ",L"青い結晶の机",L"黄色く光る惑星ランプ"};

void buildAtelier(){
    button(ROOM_TAB,L"部屋");button(ITEM_TAB,L"家具");button(MODE_TAB,L"生成方法");
    button(SHOWCASE,L"鑑賞  F11");
    for(int k=0;k<3;++k)button(SAMPLE_FIRST+k,prompts[k]);
    ctrl(L"STATIC",L"",SS_LEFT,PLACE_HINT);
    ctrl(L"STATIC",L"",SS_LEFT,PLACE_NAME);
    for(auto [id,h]:c){
        if(id==ROOMS||id==ITEMS||id==NAME||id==ROOM_NAME)continue;
        SetWindowSubclass(h,skinProc,1,reinterpret_cast<DWORD_PTR>(this));
    }
    for(auto h:labels)SetWindowSubclass(h,skinProc,1,reinterpret_cast<DWORD_PTR>(this));
}
void atelierFonts(){
    if(logo)DeleteObject(logo);
    logo=CreateFontW(-px(23),0,0,0,FW_NORMAL,TRUE,0,0,DEFAULT_CHARSET,0,0,CLEARTYPE_QUALITY,0,L"Georgia");
    for(int id:{ROOMS,ITEMS})SendMessageW(c[id],LB_SETITEMHEIGHT,0,px(33));
    for(int id:{STYLE_LIST,STYLE_LEVEL,SIZE,AI_MODE}){
        SendMessageW(c[id],CB_SETITEMHEIGHT,WPARAM(-1),px(30));
        SendMessageW(c[id],CB_SETITEMHEIGHT,0,px(27));
    }
    SendMessageW(c[STYLE_LIST],CB_SETDROPPEDWIDTH,px(210),0);
}
void reflow(){if(clientW&&clientH)layoutClient(clientW,clientH);}
void layoutClient(int W,int H){
    clientW=W;clientH=H;
    fields.clear();
    std::vector<HWND> visible;
    auto pos=[&](HWND h,int x,int y,int w,int height){
        visible.push_back(h);
        SetWindowPos(h,nullptr,px(x),px(y),px(w),px(height),
                     SWP_NOZORDER|SWP_NOACTIVATE|SWP_NOREDRAW);
    };
    auto put=[&](int id,int x,int y,int w,int h){pos(c.at(id),x,y,w,h);};
    auto input=[&](int id,int x,int y,int w,int h){
        fields.push_back({x,y,w,h,c.at(id)});
        put(id,x+10,y+7,w-20,h-13);
    };
    auto show=[&](HWND h){
        bool on=std::find(visible.begin(),visible.end(),h)!=visible.end();
        if(on!=bool(GetWindowLongPtrW(h,GWL_STYLE)&WS_VISIBLE)){
            if(!on&&GetFocus()==h)SetFocus(view);
            ShowWindow(h,on?SW_SHOWNA:SW_HIDE);
        }
    };
    bool lesson=bool(practice),pending=bool(preview),picked=selected!=0;
    bool left=lesson||drawer;
    extendedBar=render&&render->hasEffects()&&render->visual.index!=0;
    stageX=left?292:0;
    pageX=W-364;
    stageW=std::max(40,pageX-stageX);
    bool wrap=stageW<704&&extendedBar;
    stageBottom=H-(wrap?134:92);
    if(viewing)pos(view,0,0,W,H);
    else{
        pos(view,stageX,68,stageW,std::max(40,stageBottom-68));
        // The title strip holds navigation and history; project files live with rooms.
        if(!lesson){
            set(c[ROOM_TAB],wide(shownRoom().name));
            set(c[ITEM_TAB],L"家具  "+std::to_wstring(shownRoom().items.size())+L"/"+
                std::to_wstring(types[shownRoom().type].objects));
            put(ROOM_TAB,237,15,210,38);put(ITEM_TAB,457,15,166,38);
            put(SAVE,W-244,15,94,38);
        }
        put(UNDO,W-460,15,98,38);put(REDO,W-354,15,99,38);
        put(PRACTICE,W-142,15,122,38);
        if(lesson){
            pos(roomInfo,36,89,226,27);
            for(int k=0;k<practice->lesson.total;++k)put(LESSON_FIRST+k,36,123+k*37,226,33);
            put(GUIDE,38,278,224,93);
            put(EXAMPLE,36,377,121,34);put(RESTART,164,377,98,34);
            pos(itemInfo,36,421,226,25);
            put(ITEMS,36,450,226,H-558);
            put(PRACTICE_NOTE,36,H-100,226,66);
        }else if(drawer==ROOM_TAB){
            pos(roomInfo,36,96,228,32);
            put(ROOMS,36,139,228,H-490);
            input(ROOM_NAME,36,H-338,228,36);
            put(SIZE,36,H-294,228,155);
            put(NEW_ROOM,36,H-249,228,38);
            put(DUP_ROOM,36,H-203,111,35);put(DEL_ROOM,153,H-203,111,35);
            put(FREE_MODE,36,H-156,228,36);
            put(LOAD,36,H-76,111,36);put(EXPORT,153,H-76,111,36);
        }else if(drawer==ITEM_TAB){
            pos(itemInfo,36,97,228,30);put(ITEMS,36,140,228,H-182);
        }else if(drawer==MODE_TAB){
            put(AI_MODE,36,154,228,135);pos(modeInfo,36,204,228,48);
            put(INSTALL,36,271,228,40);
        }

        // Keep the right edge fixed during a drag, including the transition
        // from selection to a candidate. Only the contents of the card change.
        int gap=std::clamp((H-634)/13,0,16);
        pageH=pending?431+gap*4:picked?542+gap*7:460+gap*7;
        pageY=(H+48-pageH)/2;
        const int x=pageX+24,y=pageY+23;
        if(pending){
            set(c[PLACE_NAME],wide(preview->name));
            put(PLACE_NAME,x,y+55,296,30);
            put(PLACE_HINT,x,y+91,296,46);
            splitY=y+151+gap;
        }else{
            if(picked)put(NEW_ITEM,x+212,y,84,32);
            input(PROMPT,x,y+54,296,77+gap*2);
            put(GENERATE,x,y+141+gap*2,296,42);
            if(picked)put(OTHER,x,y+189+gap*2,296,33);
            splitY=y+(picked?233:200)+gap*3;
        }
        if(pending||picked){
            int a=splitY+(pending?19:12)+gap/2;
            if(!pending){
                input(NAME,x,a,205,36);put(RENAME,x+211,a,85,36);
                a+=45+gap/2;
                put(DUP,x,a,82,34);put(COPY_ROOM,x+88,a,126,34);put(DELETE_ITEM,x+220,a,76,34);
                a+=42+gap;
            }
            put(ROT_L,x,a,69,34);put(ROT_R,x+75,a,69,34);
            put(SCALE_DOWN,x+152,a,69,34);put(SCALE_UP,x+227,a,69,34);
            a+=41+gap/2;
            int k=0;
            for(int id:{MOVE_LEFT,MOVE_RIGHT,MOVE_UP,MOVE_DOWN})put(id,x+75*k++,a,71,34);
            a+=42+gap/2;
            if(pending){
                put(CONFIRM,x,pageY+pageH-74,202,46);put(CANCEL,x+210,pageY+pageH-74,86,46);
            }else put(MOVE,x,a,296,34);
        }else{
            for(int k=0;k<3;++k)put(SAMPLE_FIRST+k,x,splitY+35+gap+k*(46+gap/2),296,42+gap/3);
        }
        if(!pending&&!lesson){
            set(c[MODE_TAB],GetSelection(AI_MODE)==1?L"生成方法    Qwen ローカル":L"生成方法    デモ生成");
            put(job?STOP:MODE_TAB,x,pageY+pageH-56,296,34);
        }else if(lesson&&!pending)pos(modeInfo,x,pageY+pageH-56,296,34);

        // Bottom palette, centred beneath the stage. Advanced settings appear
        // only on styles that support them. Keep the status line separate.
        bool canView=!pending&&!lesson&&!job;
        const int reserved=canView?229:149;
        const int ideal=extendedBar&&!wrap?690:466;
        dockW=std::min(ideal-(canView?0:80),stageW-12);
        const int shrink=std::max(0,ideal-(canView?0:80)-dockW);
        dockX=stageX+(stageW-dockW)/2;dockY=stageBottom+4;
        int u=dockX+6,d=dockY+6;
        put(STYLE_PREV,u,d,35,36);put(STYLE_LIST,u+39,d,145-shrink,410);put(STYLE_NEXT,u+188-shrink,d,35,36);
        if(extendedBar){
            int bx=wrap?dockX+(dockW-222)/2:u+229,by=wrap?d+42:d;
            put(STYLE_LEVEL,bx,by,104,185);put(STYLE_COMPARE,bx+108,by,114,36);
        }
        u=dockX+dockW-reserved;
        put(GRID,u,d,74,36);put(RESET,u+78,d,65,36);
        if(canView)put(SHOWCASE,u+147,d,76,36);
        put(STATUS,stageX+8,H-37,stageW-16,33);
    }
    for(auto [id,h]:c)show(h);
    for(auto h:labels)show(h);
    if(render){
        RECT v{};GetClientRect(view,&v);render->resize(v.right,v.bottom);
        if(practice&&!render->hasEffects()){
            practice->lesson.effectsUnavailable();
            ShowWindow(c[LESSON_FIRST+int(Tutorial::Style)],SW_HIDE);syncPractice();
        }
    }
    RedrawWindow(win,nullptr,nullptr,RDW_INVALIDATE|RDW_ALLCHILDREN);
}

void toggleView(){
    if(job||practice||preview||drag||pointer||!render)return;
    if(!viewing)gridBeforeView=render->grid;
    viewing=!viewing;
    render->grid=viewing?false:gridBeforeView;
    reflow();SetFocus(view);
}
bool atelierCommand(int id,int code){
    if(id==SHOWCASE){if(code==BN_CLICKED)toggleView();return true;}
    if(viewing)return true;
    if(id==ROOM_TAB||id==ITEM_TAB||id==MODE_TAB){
        if(code==BN_CLICKED&&!practice&&!drag&&!pointer){
            drawer=drawer==id?0:id;
            reflow();SetFocus(view);
        }
        return true;
    }
    if(id>=SAMPLE_FIRST&&id<SAMPLE_FIRST+3){
        if(code==BN_CLICKED&&!selected&&!preview&&!job){
            // Like a typed edit: one Ctrl+Z restores the entire previous draft.
            SendMessageW(c[PROMPT],EM_SETSEL,0,-1);
            SendMessageW(c[PROMPT],EM_REPLACESEL,TRUE,LPARAM(prompts[id-SAMPLE_FIRST]));
            SetFocus(c[PROMPT]);
        }
        return true;
    }
    return false;
}

void paintBackground(HDC target,int w,int h){
    using namespace art;
    Surface buffer(target,w,h);
    Canvas p(buffer.dc,dpi);p.clear(night);
    if(viewing||!clientW)return;
    p.crescent(40,34,17,moon,night);
    p.text(L"Prompt Room",logo,65,8,171,50,pearl);
    p.star(216,21,4,moon);
    p.rule(24,67,clientW-24,67,mist,1);
    if(practice){
        p.text(L"練習室",titleFont,246,8,192,51,moon);
    }
    auto sheet=[&](int x,int y,int width,int height){
        p.rect(x,y+5,width,height,24,0x0f1023);
        p.rect(x,y,width,height,24,paper);
        p.rect(x+6,y+6,width-12,height-12,19,paper,0xe8d8c6);
    };
    if(practice||drawer){
        int bottom=drawer==MODE_TAB&&!practice?410:clientH-20;
        sheet(14,80,268,bottom-80);
        if(!practice&&drawer==ROOM_TAB){
            p.text(L"作品ファイル",font,38,clientH-112,222,30,muted);
        }else if(!practice&&drawer==MODE_TAB){
            p.text(L"生成方法",titleFont,36,100,224,36,ink);
            p.text(L"Qwen はこの PC で動きます。\n導入時にモデルを取得します。",font,
                   36,330,224,60,muted,DT_WORDBREAK);
        }
    }
    sheet(pageX,pageY,344,pageH);
    int x=pageX+24,y=pageY+23;
    p.star(x+8,y+15,10,0xbb773c);p.star(x+17,y+6,4,0xbb773c);
    p.text(preview?(copyDest>=0?L"他の部屋に置く":L"配置を調整"):L"家具をつくる",
           titleFont,x+27,y-5,257,42,ink);
    if(preview||!selected){
        p.star(x+281,y+10,7,0xcf9f6d);p.star(x+271,y+22,4,0xc39670);
    }
    p.rule(x,splitY,x+136,splitY,line,1);
    p.star(x+148,splitY,6,0xbe8e61);p.rule(x+160,splitY,x+296,splitY,line,1);
    if(!selected&&!preview)
        p.text(L"例文からはじめる",font,x,splitY+5,292,27,muted);
    if(preview){
        p.text(L"床をクリックして移動  ·  Enter で確定\nShift で細かく調整  ·  Esc で取消",
               font,x,pageY+pageH-144,296,62,muted,DT_WORDBREAK|DT_CENTER);
    }
    for(auto f:fields){
        bool focus=GetFocus()==f.handle;
        p.rect(f.x,f.y,f.w,f.h,10,field,focus?iris:line,focus?2:1);
    }
    p.rect(dockX,dockY,dockW,clientH-40-dockY,23,0x262540,0x494563);
}
bool combo(int id){return id==AI_MODE||id==SIZE||id==STYLE_LIST||id==STYLE_LEVEL;}
void paintControl(HWND h,HDC target){
    using namespace art;
    RECT rc{};GetClientRect(h,&rc);
    if(rc.right<2||rc.bottom<2)return;
    int w=MulDiv(rc.right,96,dpi),b=MulDiv(rc.bottom,96,dpi);
    int id=GetDlgCtrlID(h);
    bool enabled=IsWindowEnabled(h)!=FALSE;
    bool tab=id==ROOM_TAB||id==ITEM_TAB||id==MODE_TAB;
    bool palette=id==GRID||id==RESET||id==SHOWCASE||(id>=STYLE_PREV&&id<=STYLE_COMPARE);
    bool dark=palette||id==ROOM_TAB||id==ITEM_TAB||id==PRACTICE||id==UNDO||id==REDO||id==SAVE||id==STATUS;
    bool stat=!id||id==STATUS||id==GUIDE||id==PRACTICE_NOTE||id==PLACE_HINT||id==PLACE_NAME;
    bool checked=(tab&&drawer==id)||(id==GRID&&render&&render->grid)||
        ((id==FREE_MODE||id==STYLE_COMPARE||id>=LESSON_FIRST)&&SendMessageW(h,BM_GETCHECK,0,0)==BST_CHECKED);
    bool primary=id==GENERATE||id==CONFIRM||id==NEW_ROOM||id==INSTALL;
    bool sample=id>=SAMPLE_FIRST&&id<SAMPLE_FIRST+3;
    bool focus=GetFocus()==h,over=enabled&&h==hot;
    bool down=!stat&&!combo(id)&&(SendMessageW(h,BM_GETSTATE,0,0)&BST_PUSHED);
    unsigned base=palette?0x262540:dark?night:paper,fg=dark?pearl:ink;
    Surface buffer(target,rc.right,rc.bottom);
    Canvas p(buffer.dc,dpi);p.clear(base);
    std::wstring s=get(h);
    UINT centered=DT_CENTER|DT_SINGLELINE|DT_VCENTER|DT_END_ELLIPSIS;
    if(stat){
        bool multi=id==GUIDE||id==PRACTICE_NOTE||h==modeInfo;
        bool mainName=id==PLACE_NAME;
        if(id==PLACE_HINT){
            fg=IsWindowEnabled(c[CONFIRM])?0x236a59:wine;
            p.rect(0,0,w,b,13,fg==wine?0xfae1da:0xddeee2);
            p.text(s,font,5,2,w-10,b-4,fg,s.size()>18?DT_WORDBREAK|DT_CENTER:centered);return;
        }
        unsigned tint=id==STATUS?haze:mainName||id==GUIDE?ink:id==PRACTICE_NOTE?muted:iris;
        p.text(s,font,0,0,w,b,tint,multi?DT_WORDBREAK|DT_END_ELLIPSIS:
            id==STATUS?centered:DT_LEFT|DT_VCENTER|DT_SINGLELINE|DT_END_ELLIPSIS);
        return;
    }
    unsigned fill=dark?mist:petal,border=0;
    if(id==RESET||id==STYLE_PREV||id==STYLE_NEXT||id==NEW_ITEM||id==MODE_TAB||id==UNDO||id==REDO)fill=base;
    if(id==ROOM_TAB||id==ITEM_TAB){border=0x51496d;fill=0x272642;}
    if(primary||checked){fill=iris;fg=pearl;}
    if(id==SAVE||(dark&&checked)){fill=moon;fg=ink;border=0;}
    if(id==DELETE_ITEM||id==DEL_ROOM||id==STOP)fg=wine;
    if(id==OTHER||id==MOVE||id==NEW_ITEM)fg=iris;
    if(id==MODE_TAB&&!checked)fg=muted;
    if(id==PRACTICE)fg=moon;
    if(sample)fill=0xf2e9e1;
    if(!enabled){
        fill=dark?base:0xeee8e4;fg=dark?0x928ba9:0x8a7f85;border=0;
    }else if(down||over){
        fill=primary||checked?0x513b82:dark?0x50466b:0xe4d6e9;
        if(dark||primary||checked)fg=pearl;
    }
    if(focus)border=dark?moon:0x8163b2;
    int radius=palette||dark?18:sample?13:12;
    p.rect(1,1,w-2,b-2,radius,fill,border,focus?2:1);
    int cy=b/2;
    if(id==STYLE_PREV||id==STYLE_NEXT){
        int d=id==STYLE_PREV?1:-1;
        p.rule(w/2-3*d,cy,w/2+2*d,cy-5,fg,2);
        p.rule(w/2-3*d,cy,w/2+2*d,cy+5,fg,2);return;
    }
    if(id==ROOM_TAB||id==ITEM_TAB){
        auto n=fg==ink?ink:moon;
        if(id==ROOM_TAB){
            p.rule(14,cy,22,cy-8,n);p.rule(22,cy-8,30,cy,n);
            p.rule(16,cy-1,16,cy+7,n);p.rule(28,cy-1,28,cy+7,n);
            p.rule(16,cy+7,28,cy+7,n);p.rule(22,cy+7,22,cy+2,n);
        }else{
            p.rect(15,cy-7,16,12,4,fill,n);p.rect(12,cy-1,22,9,3,fill,n);
            p.rule(16,cy+2,30,cy+2,n);
        }
    }
    if(id==RESET){
        p.rule(7,cy,13,cy-6,fg);p.rule(13,cy-6,19,cy,fg);
        p.rule(9,cy,9,cy+6,fg);p.rule(17,cy,17,cy+6,fg);
        p.rule(9,cy+6,17,cy+6,fg);
        p.text(L"視点",font,25,0,w-26,b,fg);
        return;
    }
    if(sample){
        p.dot(27,cy,17,0x514676);p.vignette(id-SAMPLE_FIRST,27,cy);
    }
    if(combo(id)){
        int k=GetSelection(id);
        if(k>=0){
            s.resize(size_t(SendMessageW(h,CB_GETLBTEXTLEN,k,0))+1);
            SendMessageW(h,CB_GETLBTEXT,k,LPARAM(s.data()));s.resize(s.size()-1);
        }
    }
    if(tab||combo(id)||sample){
        int x=sample?56:combo(id)||id==MODE_TAB?12:42;
        p.text(s,font,x,0,w-x-26,b,fg);
        int a=w-17,d=checked?-1:1;
        if(sample||id==MODE_TAB){
            p.rule(a-2,cy-4,a+2,cy,fg);p.rule(a+2,cy,a-2,cy+4,fg);
        }else{
            p.rule(a-4,cy-2*d,a,cy+2*d,fg);p.rule(a,cy+2*d,a+4,cy-2*d,fg);
        }
        return;
    }
    if(primary&&enabled){
        p.star(20,cy,7,moon);p.star(w-20,cy,7,moon);
    }
    if(id==FREE_MODE)s+=checked?L"  ON":L"  OFF";
    p.text(s,font,3,0,w-6,b,fg,centered);
}

static LRESULT CALLBACK skinProc(HWND h,UINT m,WPARAM w,LPARAM l,UINT_PTR,DWORD_PTR data){
    auto& a=*reinterpret_cast<App*>(data);
    if(GetDlgCtrlID(h)==PROMPT){
        // The multiline editor keeps native IME, selection and undo. Never
        // put hint text into its data or draw over a composition.
        auto result=DefSubclassProc(h,m,w,l);
        if(m==WM_NCDESTROY)RemoveWindowSubclass(h,skinProc,1);
        if(m==WM_KILLFOCUS||m==WM_SETFOCUS)InvalidateRect(h,nullptr,TRUE);
        if((m==WM_PAINT||m==WM_PRINTCLIENT||m==WM_PRINT)&&GetFocus()!=h&&GetWindowTextLengthW(h)==0){
            HDC dc=m==WM_PAINT?GetDC(h):HDC(w);
            RECT r{};GetClientRect(h,&r);
            int saved=SaveDC(dc);SelectObject(dc,a.font);
            SetBkMode(dc,TRANSPARENT);SetTextColor(dc,art::rgb(art::muted));
            DrawTextW(dc,L"どんな家具にする？\n色や形を言葉にしてみよう。",-1,&r,DT_WORDBREAK|DT_NOPREFIX);
            RestoreDC(dc,saved);
            if(m==WM_PAINT)ReleaseDC(h,dc);
        }
        return result;
    }
    switch(m){
    case WM_ERASEBKGND:return 1;
    case WM_PRINT:case WM_PRINTCLIENT:
        a.paintControl(h,HDC(w));return 0;
    case WM_PAINT:{
        PAINTSTRUCT ps{};HDC dc=BeginPaint(h,&ps);
        a.paintControl(h,dc);EndPaint(h,&ps);return 0;
    }
    case WM_MOUSEMOVE:
        if(a.hot!=h){
            a.hot=h;
            TRACKMOUSEEVENT t{sizeof(TRACKMOUSEEVENT),TME_LEAVE,h,0};
            TrackMouseEvent(&t);InvalidateRect(h,nullptr,FALSE);
        }
        break;
    case WM_MOUSELEAVE:
        if(a.hot==h)a.hot=nullptr;
        InvalidateRect(h,nullptr,FALSE);break;
    case WM_NCDESTROY:RemoveWindowSubclass(h,skinProc,1);break;
    }
    auto result=DefSubclassProc(h,m,w,l);
    switch(m){
    case WM_MOUSELEAVE:case WM_LBUTTONUP:case WM_LBUTTONDOWN:case WM_ENABLE:
    case WM_SETFOCUS:case WM_KILLFOCUS:case WM_SETTEXT:case BM_SETSTATE:
    case BM_SETCHECK:case CB_SETCURSEL:case WM_KEYDOWN:case WM_KEYUP:
        if(IsWindow(h))InvalidateRect(h,nullptr,FALSE);break;
    }
    return result;
}
void paintRow(DRAWITEMSTRUCT& row){
    using namespace art;
    if(row.itemID==UINT(-1))return;
    auto& rc=row.rcItem;
    auto dc=row.hDC;
    int saved=SaveDC(dc);
    OffsetViewportOrgEx(dc,rc.left,rc.top,nullptr);
    {
        Surface buf(dc,rc.right-rc.left,rc.bottom-rc.top);
        Canvas p(buf.dc,dpi);p.clear(field);
        int w=MulDiv(buf.w,96,dpi),h=MulDiv(buf.h,96,dpi);
        bool active=(row.itemState&ODS_SELECTED)!=0;
        p.rect(1,1,w-2,h-2,9,active?0xe9dff6:field,(row.itemState&ODS_FOCUS)?iris:0);
        std::wstring s(size_t(SendMessageW(row.hwndItem,LB_GETTEXTLEN,row.itemID,0))+1,L'\0');
        SendMessageW(row.hwndItem,LB_GETTEXT,row.itemID,LPARAM(s.data()));
        if(row.CtlID==ITEMS&&row.itemID<shownRoom().items.size()){
            auto& parts=shownRoom().items[row.itemID].parts;
            p.dot(16,h/2,7,0xdaccc3);
            p.dot(16,h/2,6,parts.empty()?iris:parts.front().color);
        }else p.star(16,h/2,7,active?iris:0xc38954);
        p.text(s,font,33,0,w-42,h,ink);
    }
    RestoreDC(dc,saved);
}
