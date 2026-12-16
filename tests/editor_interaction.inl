// Runs against the real Win32 controls and D3D12 WARP viewport. The hidden
// window has no timer, does not open a project, and never receives WM_CLOSE.
int editorInteraction(App& app) {
    auto& e=app.e;
    auto send=[&](UINT m,WPARAM w,LPARAM l=0){SendMessageW(app.view,m,w,l);};
    auto key=[&](WPARAM w){send(WM_KEYDOWN,w);};
    auto checkState=[](bool ok,const char* name){
        if(!ok)throw std::runtime_error(name);
    };
    const auto fingerprint=[&](){return dump(toJson(e.project));};
    const auto before=fingerprint();
    const auto initialDesk=e.room().items.at(1);
    RECT rect{};
    GetClientRect(app.view,&rect);
    int x=-1,y=-1;
    for(int j=4;j<rect.bottom&&x<0;j+=8){
        for(int i=4;i<rect.right;i+=8){
            if(app.render->pick(i,j,e.room())==initialDesk.id){x=i;y=j;break;}
        }
    }
    checkState(x>=0,"No desk pick in viewport");
    const auto start=MAKELPARAM(x,y);
    const auto end=MAKELPARAM(x+rect.right/16,y);
    send(WM_LBUTTONDOWN,MK_LBUTTON,start);
    send(WM_LBUTTONUP,0,start);
    checkState(app.selected==initialDesk.id&&!app.preview&&
               get(app.c[PROMPT])==wide(initialDesk.prompt),"Click and prompt");
    const auto move=[&](){
        send(WM_LBUTTONDOWN,MK_LBUTTON,start);
        send(WM_MOUSEMOVE,MK_LBUTTON|MK_SHIFT,end);
        checkState(app.preview&&app.preview->x!=initialDesk.x&&
                   app.replaceId==initialDesk.id&&fingerprint()==before,"Live preview");
    };
    move();
    send(WM_CANCELMODE,0);
    checkState(!app.preview&&!app.pointer&&fingerprint()==before,"Capture loss");
    move();
    send(WM_LBUTTONUP,MK_SHIFT,end);
    key(VK_ESCAPE);
    checkState(!app.preview&&!app.pointer&&fingerprint()==before,"Cancel");
    set(app.c[PROMPT],L"下書き保存テスト");
    move();
    send(WM_LBUTTONUP,MK_SHIFT,end);
    checkState(IsWindowEnabled(app.c[CONFIRM])!=FALSE,"Valid drag");
    key(VK_RETURN);
    checkState(!app.preview&&fingerprint()!=before&&
               get(app.c[PROMPT])==L"下書き保存テスト","Confirm with draft");
    set(app.c[PROMPT],app.loadedPrompt);
    app.command(UNDO,0);
    checkState(fingerprint()==before,"Undo drag");
    app.select(initialDesk.id);
    key(VK_LEFT);
    checkState(app.preview&&app.preview->x==initialDesk.x-.5f,"Arrow step");
    key(VK_ESCAPE);
    app.command(NEW_ROOM,0);
    app.command(NEW_ROOM,0);
    SendMessageW(app.c[ROOMS],LB_SETCURSEL,0,0);
    app.command(ROOMS,LBN_SELCHANGE);
    app.select(initialDesk.id);
    app.render->camera.panX=1.25f;
    const auto rooms=fingerprint();
    app.beginCopy(2);
    checkState(app.preview&&app.visibleIndex()==2&&fingerprint()==rooms,"Copy preview");
    app.render->draw(app.shownRoom(),app.selected,app.preview,app.replaceId);
    key(VK_ESCAPE);
    checkState(app.visibleIndex()==0&&app.render->camera.panX==1.25f&&
               app.selected==initialDesk.id&&fingerprint()==rooms,"Cancel room copy");
    app.beginCopy(2);
    key(VK_RETURN);
    checkState(e.project.active==2&&e.room().items.size()==1&&
               e.room().items[0].id!=initialDesk.id,"Copy to non-neighboring room");
    app.command(UNDO,0);
    checkState(fingerprint()==rooms,"Undo room copy");
    std::puts("Win32 click, prompt, drag, draft, cancel, copy and undo passed");
    return 0;
}
