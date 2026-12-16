#include "tutorial.inl"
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
    // Exercise the application's actual timer, manual save, normal exit and
    // startup restore paths without touching LocalAppData/project.json.
    auto dir=fs::temp_directory_path()/("pr-save-"+std::to_string(GetCurrentProcessId()));
    checkState(fs::create_directory(dir),"Create fresh test sandbox");
    struct Cleanup {
        fs::path path;
        ~Cleanup(){std::error_code ec;fs::remove_all(path,ec);}
    } cleanup{dir};
    app.testSaveDir=dir;
    const auto path=dir/"project.json";
    const auto backup=dir/"project.json.bak";
    app.mark();
    app.timer();
    checkState(!fs::exists(path),"Autosave debounce");
    app.changed-=std::chrono::seconds(3);
    app.timer();
    checkState(!app.dirty&&readFile(path)==rooms,"Autosave to disk");
    app.select(initialDesk.id);
    set(app.c[PROMPT],L"赤いランプ");
    app.command(GENERATE,0);
    checkState(app.preview&&app.replaceId==initialDesk.id,"Regenerate preview");
    app.command(SAVE,0);
    checkState(readFile(path)==rooms&&!fs::exists(backup),"Never save preview");
    key(VK_RETURN);
    checkState(!app.preview&&app.dirty&&app.item()&&app.item()->prompt=="赤いランプ",
               "Confirm replacement");
    const auto latest=fingerprint();
    app.command(SAVE,0);
    checkState(readFile(path)==latest&&readFile(backup)==rooms,"Manual save and backup");
    checkState(app.close()&&readFile(backup)==rooms,"Exit keeps last distinct backup");
    e.replace(initial());
    app.restore();
    checkState(fingerprint()==latest&&!app.recoveryMode,"Reload rooms and prompts");
    writeFile(path,"broken");
    app.restore();
    checkState(fingerprint()==rooms&&!app.recoveryMode,"Restore from backup");
    app.save(false);
    checkState(readFile(path)==rooms&&readFile(dir/"project.json.corrupt")=="broken"&&
               readFile(backup)==rooms&&!fs::exists(dir/"project.json.part"),"Preserve corrupt copy");
    const auto layoutCheck=[&](int logicalWidth) {
        // A desktop may constrain the top-level window. Test the actual
        // child HWNDs at exact client widths, independently of its work area.
        app.layoutClient(logicalWidth,780);
        RECT viewport{};
        GetWindowRect(app.view,&viewport);
        std::printf("Client %d DIP, viewport %ld px at %d dpi\n",
                    logicalWidth,viewport.right-viewport.left,app.dpi);
        checkState(std::abs(viewport.right-viewport.left-app.px(logicalWidth-602))<=1,
                   "Viewport width");
        std::vector<RECT> seen;
        for(int id:{STYLE_PREV,STYLE_LIST,STYLE_NEXT,STYLE_LEVEL,STYLE_COMPARE}){
            RECT box{};
            GetWindowRect(app.c.at(id),&box);
            checkState(box.left>=viewport.left-1&&box.right<=viewport.right+1&&
                       box.bottom<=viewport.top&&box.right>box.left&&box.bottom>box.top,"Bar outside viewport");
            for(const auto& other:seen){
                RECT hit{};
                checkState(!IntersectRect(&hit,&box,&other),"Overlapping controls");
            }
            seen.push_back(box);
        }
        return seen.back().top>seen.front().bottom;
    };
    checkState(layoutCheck(1114),"Compact layout");
    checkState(layoutCheck(1157),"Bar just below breakpoint");
    checkState(!layoutCheck(1158),"Bar at breakpoint");
    checkState(!layoutCheck(1424),"Wide layout");
    app.layout();
    checkState(app.render->hasEffects(),"No style post-process pipeline");
    app.selected=initialDesk.id;
    app.refresh(true);
    set(app.c[PROMPT],L"編集途中の文章");
    app.command(MOVE,0);
    auto panX=app.render->camera.panX;
    checkState(app.preview.has_value()&&!e.canUndo(),"Begin saved preview");
    app.command(STYLE_PREV,0);
    auto& visual=app.render->visual;
    checkState(visual.active()==styleCount-1,"Previous wraps");
    key('V');
    checkState(visual.active()==0&&!IsWindowEnabled(app.c[STYLE_LEVEL]),"Next wraps");
    SendMessageW(app.c[STYLE_LIST],CB_SETCURSEL,4,0);
    app.command(STYLE_LIST,CBN_SELCHANGE);
    SendMessageW(app.c[STYLE_LEVEL],CB_SETCURSEL,2,0);
    app.command(STYLE_LEVEL,CBN_SELCHANGE);
    checkState(visual.active()==4&&visual.strength==75,"Pick pixel at 75 percent");
    app.command(STYLE_COMPARE,0);
    checkState(visual.active()==0&&visual.index==4,"Compare standard");
    app.command(STYLE_COMPARE,0);
    key(VK_SPACE);
    checkState(visual.active()==0,"Hold standard");
    send(WM_KEYUP,VK_SPACE);
    checkState(visual.active()==4,"Release restores style");
    key(VK_SPACE);
    send(WM_KILLFOCUS,0);
    checkState(visual.active()==4,"Focus loss restores style");
    visual={};
    app.restoreStyles();
    checkState(visual.active()==4&&visual.strength==75,"Restore style without comparison");
    checkState(app.preview&&app.replaceId==initialDesk.id&&app.selected==initialDesk.id&&
               app.render->camera.panX==panX&&get(app.c[PROMPT])==L"編集途中の文章"&&
               !e.canUndo()&&!app.dirty&&fingerprint()==rooms&&readFile(path)==rooms,
               "Style selection must not modify the project or interrupt preview");
    key('0');
    checkState(visual.active()==0,"Reset style");
    key(VK_ESCAPE);
    writeFile(dir/"visual.json","not JSON");
    app.restoreStyles();
    checkState(visual.active()==0&&visual.strength==100,"Safe style fallback");
    std::puts("Win32 style bar, compact/wide layout, comparison and persistence passed");
    verifyTutorial(app);
    std::puts("Win32 editor, autosave, preview, reload and backup recovery passed");
    return 0;
}
