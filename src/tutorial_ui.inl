// Included inside App. The editor, including both history stacks, stays in
// memory while the same Win32 controls and DX12 viewport run the exercise.
struct Practice {
    Editor parked;
    std::optional<Item> candidate;
    int selected,replaceId,copyDest;
    Camera camera;
    Visual visual;
    bool grid;
    std::wstring prompt,name,message,loaded;
    DWORD first=0,last=0;
    HWND focus=nullptr;
    Tutorial lesson;

    explicit Practice(App& app)
        :selected(app.selected),replaceId(app.replaceId),copyDest(app.copyDest),
         camera(app.render->camera),visual(app.render->visual),grid(app.render->grid),
         prompt(get(app.c[PROMPT])),name(get(app.c[NAME])),message(get(app.c[STATUS])),
         loaded(app.loadedPrompt),focus(GetFocus()),lesson(app.render->hasEffects()){
        visual.held=false; // a temporary Space press cannot outlive focus
        SendMessageW(app.c[PROMPT],EM_GETSEL,WPARAM(&first),LPARAM(&last));
    }
};
std::optional<Practice> practice;

void buildPractice() {
    button(PRACTICE,L"練習   F1");
    for(int k=0;k<Tutorial::Count;++k)
        ctrl(L"BUTTON",L"",WS_TABSTOP|BS_CHECKBOX|BS_PUSHLIKE|BS_LEFT,LESSON_FIRST+k);
    ctrl(L"STATIC",L"",SS_LEFT|SS_NOPREFIX,GUIDE);
    button(EXAMPLE,L"例文を入れる");
    button(RESTART,L"最初から");
    ctrl(L"STATIC",L"練習内容は保存されません。\r\n「作品に戻る」で元の編集を再開します。",SS_LEFT,PRACTICE_NOTE);
    practiceControls(false);
}

void practiceControls(bool on) {
    set(heading,on?L"PROMPT ROOM / 練習室":L"PROMPT ROOM / 家具工房");
    set(c[PRACTICE],on?L"作品に戻る   F1":L"練習   F1");
    for(int id:{ROOMS,ROOM_NAME,SIZE,NEW_ROOM,DUP_ROOM,DEL_ROOM,FREE_MODE,AI_MODE,INSTALL,STOP})
        ShowWindow(c[id],on?SW_HIDE:SW_SHOWNA);
    for(int id:{SAVE,LOAD,EXPORT,COPY_ROOM})EnableWindow(c[id],!on);
    for(int id:{GUIDE,EXAMPLE,RESTART,PRACTICE_NOTE})ShowWindow(c[id],on?SW_SHOWNA:SW_HIDE);
    for(int k=0;k<Tutorial::Count;++k)
        ShowWindow(c[LESSON_FIRST+k],on&&k<practice->lesson.total?SW_SHOWNA:SW_HIDE);
}
void layoutPractice(int width,int rx) {
    auto place=[&](int id,int x,int y,int w,int h) {
        MoveWindow(c[id],px(x),px(y),px(w),px(h),TRUE);
    };
    place(PRACTICE,width-150,12,138,30);
    for(int k=0;k<Tutorial::Count;++k)place(LESSON_FIRST+k,12,82+k*34,228,30);
    place(GUIDE,12,226,228,88);
    place(EXAMPLE,12,318,119,30);
    place(RESTART,136,318,104,30);
    place(PRACTICE_NOTE,rx,514,326,75);
}

std::wstring exampleText() {
    if(practice->lesson.current==Tutorial::AddLamp)return L"黄色く光るランプ";
    return loadedPrompt==L"赤い結晶の机"?L"緑の結晶の机":L"赤い結晶の机";
}

std::wstring instruction() {
    if(preview) {
        auto err=validate(shownRoom(),*preview,replaceId);
        if(!err.empty()){
            if(err=="object limit"||err=="part limit")
                return L"容量が足りません。\r\n「取消」の後、家具を削除\r\nするか「最初から」で再開。";
            return (err=="overlap"?std::wstring(L"家具が重なっています。"):std::wstring(L"部屋に収まりません。"))+
                    L"\r\n別の床をクリックするか、\r\n縮小して位置を調整。\r\nEsc で取り消せます。";
        }
        auto goal=practice->lesson.current;
        if(goal==Tutorial::Move&&replaceId&&item()&&
           std::abs(item()->x-preview->x)<=.001f&&std::abs(item()->z-preview->z)<=.001f)
            return L"まだ元と同じ位置です。\r\n別の床をクリックするか、\r\n矢印で動かして確定します。";
        if(goal==Tutorial::AddLamp&&replaceId&&isLampPrompt(preview->prompt))
            return L"今の候補は上書きです。\r\n追加するには「取消」のあと\r\n「別家具として生成」を\r\n押します。";
        return L"まだ仮置きです。\r\n床をクリックして位置を調整。\r\nEnter または右のボタンで\r\n確定。Esc で取り消せます。";
    }
    auto goal=practice->lesson.current;
    if((goal==Tutorial::Rewrite||goal==Tutorial::Move)&&e.room().items.empty())
        return L"家具がありません。\r\n家具を作るか「最初から」で\r\n練習室を戻せます。";
    switch(goal){
    case Tutorial::Rewrite:
        if(!item())
            return L"左下の一覧か部屋で家具を\r\n選びます。元の指示が右の\r\n「家具をつくる」に出ます。\r\n色を変えてみましょう。";
        return L"右の「家具をつくる」で\r\n元の文を書き換えます。\r\n例  "+exampleText()+L"\r\n「上書き再生成」を押します。";
    case Tutorial::Move:
        return L"家具を左ドラッグで移動。\r\nまたは家具を選び、右側の\r\n矢印で動かします。\r\n元と違う位置で確定します。";
    case Tutorial::AddLamp:
        return selected ? L"明かりをひとつ足します。\r\n右の欄に「黄色く光るランプ」\r\nと入れ、「別家具として生成」\r\nを押します。"
                        : L"右の「家具をつくる」に\r\n「黄色く光るランプ」と入力。\r\n「家具を生成」を押して\r\n好きな場所に置きます。";
    case Tutorial::Style:
        return L"中央上の「画風」で標準以外を\r\n選びます。おすすめは夕暮れ。\r\nビューで V キーを押しても\r\n切り替えられます。";
    default:
        return L"練習完了！\r\nこのまま自由に試せます。\r\nF1 で元の作品に戻ります。";
    }
}

void syncGuide() {
    if(!practice)return;
    auto hint=instruction();
    if(get(c[GUIDE])!=hint)set(c[GUIDE],hint);
}

void syncPractice() {
    EnableWindow(c[PRACTICE],!job);
    if(!practice)return;
    auto& t=practice->lesson;
    set(roomInfo,L"月夜のアトリエ     "+std::to_wstring(t.completed())+L" / "+std::to_wstring(t.total));
    for(int id:{SAVE,LOAD,EXPORT,COPY_ROOM})EnableWindow(c[id],FALSE);
    constexpr const wchar_t* titles[]={L"指示を書き換える",L"家具を動かす",L"ランプを足す",L"画風を選ぶ"};
    for(int k=0;k<t.total;++k) {
        HWND b=c[LESSON_FIRST+k];
        std::wstring prefix=t.learned[k]?L"  済   ":L"  0"+std::to_wstring(k+1)+L"    ";
        set(b,prefix+titles[k]+(t.current==k?L"　←":L""));
        SendMessageW(b,BM_SETCHECK,t.current==k?BST_CHECKED:BST_UNCHECKED,0);
    }
    bool canFill=t.current==Tutorial::AddLamp||(t.current==Tutorial::Rewrite&&selected);
    EnableWindow(c[EXAMPLE],canFill&&!preview);
    syncGuide();
}

void resetPractice(Project fresh) {
    e.replace(std::move(fresh));
    preview.reset();
    selected=replaceId=0;
    copyDest=-1;
    render->camera={};
    render->camera.zoom=1.055f;
    render->grid=false;
    render->visual={};
    practice->lesson=Tutorial(render->hasEffects());
    practiceControls(true);
    syncStyles();
    refresh(true);
    status(L"好きな課題から試せます。 左のボタンで課題を選択  ·  いつでも F1 で作品に戻る");
    SetFocus(view);
}

void leavePractice() {
    if(!practice)return;
    auto& s=*practice;
    std::swap(e,s.parked);
    preview=std::move(s.candidate);
    selected=s.selected;
    replaceId=s.replaceId;
    copyDest=s.copyDest;
    render->camera=s.camera;
    render->visual=s.visual;
    render->grid=s.grid;
    loadedPrompt=std::move(s.loaded);
    auto focus=s.focus;
    set(c[PROMPT],s.prompt);
    set(c[NAME],s.name);
    SendMessageW(c[PROMPT],EM_SETSEL,s.first,s.last);
    status(s.message);
    practice.reset();
    practiceControls(false);
    syncStyles();
    refresh(false);
    if(preview)previewStatus();
    SetFocus(focus&&focus!=c[PRACTICE]&&IsChild(win,focus)&&IsWindowEnabled(focus)?focus:view);
}

void togglePractice() {
    if(drag||pointer)return;
    if(practice){leavePractice();return;}
    if(job){status(L"Qwen の処理を終えてから練習を開けます。");return;}
    auto fresh=tutorialProject();
    practice.emplace(*this);
    std::swap(e,practice->parked);
    practice->candidate=std::move(preview);
    resetPractice(std::move(fresh));
}

// Intercept F1 before a focused edit or list control handles help. Never
// toggle twice from key repeat or steal a mouse drag/drop-down selection.
bool practiceShortcut(const MSG& msg) {
    if(msg.message!=WM_KEYDOWN||msg.wParam!=VK_F1)return false;
    if(!(msg.lParam&(LPARAM(1)<<30))&&!GetCapture())
        SendMessageW(win,WM_COMMAND,MAKEWPARAM(PRACTICE,BN_CLICKED),LPARAM(c[PRACTICE]));
    return true;
}

bool practiceCommand(int id,int code) {
    if(id==PRACTICE) {
        if(code==BN_CLICKED)togglePractice();
        return true;
    }
    if(!practice)return false;
    switch(id) {
    case SAVE:case LOAD:case EXPORT:case COPY_ROOM:case ROOMS:case NEW_ROOM:
    case DUP_ROOM:case DEL_ROOM:case FREE_MODE:case AI_MODE:case INSTALL:case STOP:
        return true;
    case RESTART:
        if(code==BN_CLICKED&&!pointer&&!drag)resetPractice(tutorialProject());
        return true;
    case EXAMPLE:
        if(code==BN_CLICKED&&IsWindowEnabled(c[EXAMPLE])) {
            HWND editBox=c[PROMPT];
            auto sample=exampleText();
            SendMessageW(editBox,EM_SETSEL,0,-1);
            SendMessageW(editBox,EM_REPLACESEL,TRUE,LPARAM(sample.c_str()));
            SetFocus(editBox);
        }
        return true;
    default:
        if(id>=LESSON_FIRST&&id<LESSON_FIRST+int(Tutorial::Count)) {
            if(code==BN_CLICKED) {
                practice->lesson.choose(id-LESSON_FIRST);
                syncPractice();
                SetFocus(view);
            }
            return true;
        }
        return false;
    }
}
