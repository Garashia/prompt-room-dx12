// Runs in the editor test's temporary save directory, after the normal
// preview, backup and style tests have populated all three files.
void verifyTutorial(App& app) {
    auto expect=[](bool ok,const char* context){if(!ok)throw std::runtime_error(context);};
    auto click=[&](int id){SendMessageW(app.win,WM_COMMAND,MAKEWPARAM(id,BN_CLICKED),LPARAM(app.c.at(id)));};
    auto press=[&](WPARAM vk){SendMessageW(app.view,WM_KEYDOWN,vk,0);};
    auto visible=[&](int id){return (GetWindowLongPtrW(app.c.at(id),GWL_STYLE)&WS_VISIBLE)!=0;};
    auto fingerprint=[&](){return dump(toJson(app.e.project));};
    MSG f1{};f1.message=WM_KEYDOWN;f1.wParam=VK_F1;
    expect(!app.practice&&visible(ROOM_TAB)&&!visible(ROOMS)&&!visible(GUIDE),"Tutorial must be opt-in");
    auto& e=app.e;
    e.replace(initial());
    while(e.project.rooms.size()<12)expect(e.newRoom("予備の部屋",0),"Make 12 rooms");
    e.project.active=0;
    e.checkpoint();
    expect(e.undo()&&e.canRedo()&&e.canUndo(),"Set up both histories");
    const auto real=fingerprint();
    app.selected=e.room().items.at(1).id;
    app.refresh(true);
    set(app.c[PROMPT],L"保存前の指示");
    set(app.c[NAME],L"名前も編集中");
    set(app.c[ROOM_NAME],L"次の部屋の下書き");
    SendMessageW(app.c[AI_MODE],CB_SETCURSEL,1,0);
    app.render->visual={4,75,true,false};
    app.rememberStyle();
    app.render->grid=true;
    app.render->camera.panX=1.25f;
    click(MOVE_RIGHT);
    expect(app.preview.has_value(),"Start with real preview pending");
    auto oldX=app.preview->x;
    auto oldId=app.selected;
    auto dir=app.saveDir();
    auto original=readFile(dir/"project.json");
    auto backup=readFile(dir/"project.json.bak");
    auto look=readFile(dir/"visual.json");
    app.mark();
    app.changed-=std::chrono::seconds(3);
    expect(app.practiceShortcut(f1)&&app.practice&&visible(GUIDE)&&!visible(ROOMS)&&
           !visible(AI_MODE)&&!IsWindowEnabled(app.c[SAVE])&&!app.preview&&
           !e.canUndo()&&e.project.rooms.size()==1&&app.render->visual.index==0,"Practice at capacity");
    f1.lParam=LPARAM(1)<<30;
    expect(app.practiceShortcut(f1)&&app.practice,"Ignore F1 repeat");
    f1.lParam=0;
    for(int width:{1114,1424}) {
        app.layoutClient(width,650);
        std::vector<RECT> boxes;
        for(int id:std::array<int,13>{GRID,PRACTICE,LESSON_FIRST,LESSON_FIRST+1,
            LESSON_FIRST+2,LESSON_FIRST+3,GUIDE,EXAMPLE,RESTART,ITEMS,PRACTICE_NOTE,PROMPT,STATUS}) {
            expect(visible(id),"Missing practice control");
            RECT rc{};GetWindowRect(app.c[id],&rc);
            MapWindowPoints(nullptr,app.win,reinterpret_cast<POINT*>(&rc),2);
            expect(rc.left>=0&&rc.top>=0&&rc.right<=app.px(width)+1&&rc.bottom<=app.px(650)+1,
                   "Practice control outside client");
            for(auto other:boxes){RECT hit{};expect(!IntersectRect(&hit,&rc,&other),"Overlapping practice controls");}
            boxes.push_back(rc);
        }
    }
    app.layout();
    app.timer();
    auto& lesson=app.practice->lesson;
    click(LESSON_FIRST+int(Tutorial::Style));
    press('V');
    expect(lesson.completed()==1&&lesson.current==Tutorial::Rewrite,"Out of order style");
    SendMessageW(app.c[ITEMS],LB_SETCURSEL,0,0);
    app.command(ITEMS,LBN_SELCHANGE);
    expect(get(app.c[PROMPT])==L"青い結晶の机","Shared tutorial prompt");
    click(GENERATE);click(CONFIRM);
    expect(!lesson.learned[Tutorial::Rewrite],"Same text must not count");
    click(EXAMPLE);click(GENERATE);
    expect(app.preview&&app.preview->prompt=="赤い結晶の机"&&!app.job,"Demo only");
    press(VK_ESCAPE);
    expect(app.practice&&!app.preview&&lesson.completed()==1,"Cancel does not give credit or leave");
    SendMessageW(app.view,WM_KEYDOWN,VK_ESCAPE,LPARAM(1)<<30);
    expect(app.practice.has_value(),"Holding Escape must not leave after cancel");
    click(GENERATE);
    press(VK_RETURN);
    expect(lesson.learned[Tutorial::Rewrite]&&lesson.current==Tutorial::Move,"Replace confirmed");
    click(MOVE);
    app.preview->x=6.f;
    app.previewStatus();
    press(VK_RETURN);
    expect(app.preview&&!IsWindowEnabled(app.c[CONFIRM])&&lesson.completed()==2,"No invalid credit");
    press(VK_ESCAPE);
    press(VK_RIGHT);
    press(VK_RETURN);
    expect(lesson.learned[Tutorial::Move]&&lesson.current==Tutorial::AddLamp,"Move confirmed");
    click(EXAMPLE);click(GENERATE);
    expect(app.preview&&get(app.c[GUIDE]).find(L"上書き")!=std::wstring::npos,"Lamp overwrite warning");
    click(CANCEL);click(OTHER);
    expect(app.preview&&isLampPrompt(app.preview->prompt)&&!lesson.finished(),"New lamp preview");
    click(CONFIRM);
    expect(lesson.finished()&&e.room().items.size()==6,"Finish by actual actions");
    click(UNDO);
    expect(e.room().items.size()==5&&lesson.finished(),"Tutorial undo is local");
    click(SAVE);click(LOAD);click(EXPORT);click(INSTALL);click(NEW_ROOM);
    app.save();app.timer();
    expect(readFile(dir/"project.json")==original&&readFile(dir/"project.json.bak")==backup&&
           readFile(dir/"visual.json")==look&&e.project.rooms.size()==1&&app.dirty,
           "Practice leaked to user storage");
    click(RESTART);
    expect(!lesson.completed()&&!e.canUndo()&&!e.canRedo()&&!app.preview&&
           fingerprint()==dump(toJson(tutorialProject())),"Fresh practice");
    press(VK_ESCAPE);
    expect(!app.practice&&!visible(GUIDE)&&visible(ROOM_TAB)&&!visible(ROOMS)&&fingerprint()==real&&e.canUndo()&&
           e.canRedo()&&app.selected==oldId&&app.preview&&app.preview->x==oldX&&
           app.replaceId==oldId&&app.render->camera.panX==1.25f&&app.render->grid&&
           app.render->visual.compare&&app.render->visual.strength==75&&app.render->visual.index==4&&
           get(app.c[PROMPT])==L"保存前の指示"&&get(app.c[NAME])==L"名前も編集中"&&
           get(app.c[ROOM_NAME])==L"次の部屋の下書き"&&app.GetSelection(AI_MODE)==1,"Return to draft");
    press(VK_ESCAPE);
    set(app.c[PROMPT],app.loadedPrompt);
    app.beginCopy(3);
    click(PRACTICE);
    expect(app.practice&&app.practice->lesson.completed()==0,"Replay from room transfer");
    app.select(e.room().items.front().id);
    click(MOVE);
    app.practiceShortcut(f1);
    expect(!app.practice&&app.preview&&app.visibleIndex()==3&&app.selected==oldId,"Return to transfer");
    press(VK_ESCAPE);
    expect(app.render->camera.panX==1.25f&&fingerprint()==real,"Unwind transfer");
    app.timer();
    expect(readFile(dir/"project.json")==real&&!app.dirty,"Resume normal autosave");
    click(PRACTICE);
    app.select(e.room().items.front().id);
    click(MOVE_RIGHT);click(CONFIRM);
    expect(app.close()&&!app.practice&&readFile(dir/"project.json")==real&&
           readFile(dir/"visual.json")==look,"Exit inside practice only saves real project");
    std::puts("Optional practice, validation, replay, copy and draft isolation passed");
}
