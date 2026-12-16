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
    auto visible=[&](int id){return bool(GetWindowLongPtrW(app.c.at(id),GWL_STYLE)&WS_VISIBLE);};
    auto checkLayout=[&](int width,int height){
        app.layoutClient(width,height);
        RECT viewport{};
        GetWindowRect(app.view,&viewport);
        std::printf("Client %d DIP, viewport %ld px at %d dpi\\n",
                    width,viewport.right-viewport.left,app.dpi);
        int expected=width-(app.viewing?0:app.drawer?656:364);
        checkState(std::abs(viewport.right-viewport.left-app.px(expected))<=1,"Viewport width");
        std::vector<RECT> seen{viewport};
        for(auto [id,h]:app.c){
            if(!visible(id))continue;
            RECT box{};GetWindowRect(h,&box);
            RECT client=box;
            MapWindowPoints(nullptr,app.win,reinterpret_cast<POINT*>(&client),2);
            checkState(client.left>=0&&client.right<=app.px(width)+1&&
                       client.top>=0&&client.bottom<=app.px(height)+1&&box.bottom>box.top,"Outside client");
            for(auto other:seen){
                RECT hit{};
                if(IntersectRect(&hit,&box,&other)){
                    std::fprintf(stderr,"Overlap control %d at %ld,%ld\\n",id,hit.left,hit.top);
                    checkState(false,"Overlapping controls");
                }
            }
            seen.push_back(box);
        }
    };
    app.selected=0;app.refresh(true);
    checkState(!visible(ROOMS)&&visible(ROOM_TAB)&&!visible(DUP)&&visible(SAMPLE_FIRST)&&
               !visible(STYLE_LEVEL)&&!visible(AI_MODE),"Quiet start");
    app.command(SAMPLE_FIRST,BN_CLICKED);
    checkState(get(app.c[PROMPT])==app.prompts[0]&&!app.preview,"Sample fills shared draft");
    bool oldGrid=app.render->grid;
    app.toggleView();
    checkState(app.viewing&&!visible(ROOM_TAB)&&!visible(PROMPT)&&!app.render->grid,"View without aids");
    checkLayout(1360,808);
    key(VK_DELETE);key(VK_ESCAPE);
    checkState(!app.viewing&&oldGrid==app.render->grid&&get(app.c[PROMPT])==app.prompts[0]&&
               fingerprint()==rooms,"Restore controls, draft and grid");
    app.refresh(true);
    app.render->visual.select(1);app.syncStyles();
    for(int width:{1114,1359,1360,1424}){
        checkLayout(width,650);
        for(int id:{ROOM_TAB,ITEM_TAB,MODE_TAB}){
            app.command(id,BN_CLICKED);
            checkState(visible(ROOMS)==(id==ROOM_TAB)&&visible(ITEMS)==(id==ITEM_TAB)&&
                       visible(AI_MODE)==(id==MODE_TAB)&&visible(STYLE_COMPARE),"One drawer");
            checkLayout(width,650);
        }
        app.command(MODE_TAB,BN_CLICKED);
    }
    app.render->visual={};app.syncStyles();
    app.selected=initialDesk.id;app.refresh(true);
    checkState(visible(DUP)&&visible(OTHER)&&!visible(SAMPLE_FIRST),"Selected actions");
    for(int height:{650,720,808,910})checkLayout(1114,height);
    app.layout();
    checkState(app.render->hasEffects(),"No style post-process pipeline");
    app.selected=initialDesk.id;
    app.refresh(true);
    set(app.c[PROMPT],L"編集途中の文章");
    app.command(MOVE,0);
    auto panX=app.render->camera.panX;
    checkState(app.preview.has_value()&&!e.canUndo(),"Begin saved preview");
    app.toggleView();
    checkState(!app.viewing&&visible(CONFIRM)&&!visible(PROMPT)&&!visible(DUP),"Preview takes priority");
    checkLayout(1114,650);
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
