#define UNICODE
#define _UNICODE
#define NOMINMAX
#include "render.hpp"
#include "local_ai.hpp"
#include "tutorial.hpp"
#include <windowsx.h>
#include <commdlg.h>
#include <mutex>
#include <thread>
#include <memory>
#include <cstdio>
#include <cwchar>
namespace {
using namespace pr;
std::wstring wide(std::string_view s){if(s.empty())return {};int n=MultiByteToWideChar(CP_UTF8,MB_ERR_INVALID_CHARS,s.data(),int(s.size()),nullptr,0);if(!n)return L"[Invalid UTF-8]";std::wstring w(n,L'\0');MultiByteToWideChar(CP_UTF8,MB_ERR_INVALID_CHARS,s.data(),int(s.size()),w.data(),n);return w;}
std::string narrow(std::wstring_view s){if(s.empty())return {};int n=WideCharToMultiByte(CP_UTF8,WC_ERR_INVALID_CHARS,s.data(),int(s.size()),nullptr,0,nullptr,nullptr);if(!n)throw std::runtime_error("invalid Unicode");std::string a(n,'\0');WideCharToMultiByte(CP_UTF8,WC_ERR_INVALID_CHARS,s.data(),int(s.size()),a.data(),n,nullptr,nullptr);return a;}
std::wstring get(HWND h){int n=GetWindowTextLengthW(h);std::wstring s(n+1,L'\0');GetWindowTextW(h,s.data(),n+1);s.resize(n);return s;}
void set(HWND h,std::wstring_view s){SetWindowTextW(h,std::wstring(s).c_str());}
std::wstring reason(std::string_view e){if(e=="object limit")return L"家具数の上限です。整理するか新しい部屋を作成してください。";if(e=="part limit")return L"部品数の上限です。家具を簡略化するか別室へ。";if(e=="outside room")return L"部屋の境界・高さを超えています。";if(e=="overlap")return L"他の家具と重なっています。";if(e=="stale selection")return L"対象の家具が変更されました。";return wide(e);}
void atomicSave(const fs::path& path,const Project& project) {
    const auto bytes=dump(toJson(project));
    if(bytes.size()>20*1024*1024)throw std::runtime_error("save exceeds 20 MiB");
    fromJson(Parser(bytes).parse());
    if(path.has_parent_path())fs::create_directories(path.parent_path());
    const bool exists=fs::exists(path);
    fs::path backup=path;
    if(exists){
        bool valid=false;
        try {
            auto previous=readFile(path);
            // Autosave, Ctrl+S and exit may all save the same snapshot. Keep
            // the previous distinct generation available for recovery.
            if(previous==bytes)return;
            fromJson(Parser(previous).parse());
            valid=true;
        } catch(const std::exception&) {}
        backup+=valid?L".bak":L".corrupt";
    }
    auto tmp=path;
    tmp+=L".part";
    try {
        writeFile(tmp,bytes);
        if(exists&&!CopyFileW(path.c_str(),backup.c_str(),FALSE))
            throw std::runtime_error("backup failed");
        if(!MoveFileExW(tmp.c_str(),path.c_str(),MOVEFILE_REPLACE_EXISTING|MOVEFILE_WRITE_THROUGH))
            throw std::runtime_error("save replace failed");
    } catch(...) {
        std::error_code ec;
        fs::remove(tmp,ec);
        throw;
    }
}
enum Id{ROOMS=101,ITEMS,ROOM_NAME,SIZE,NEW_ROOM,DUP_ROOM,DEL_ROOM,FREE_MODE,PROMPT,GENERATE,OTHER,NEW_ITEM,DUP,DELETE_ITEM,MOVE,ROT_L,ROT_R,SCALE_UP,SCALE_DOWN,CONFIRM,CANCEL,UNDO,REDO,SAVE,LOAD,EXPORT,RESET,GRID,AI_MODE,INSTALL,STOP,NAME,RENAME,COPY_ROOM,STATUS,MOVE_LEFT,MOVE_RIGHT,MOVE_UP,MOVE_DOWN,STYLE_PREV,STYLE_LIST,STYLE_NEXT,STYLE_LEVEL,STYLE_COMPARE,
    PRACTICE,GUIDE,PRACTICE_NOTE,EXAMPLE,RESTART,LESSON_FIRST};
struct Async{
 std::thread thread;std::atomic_bool cancel{false},done{false};std::atomic_uint64_t progress{0};std::optional<Item> result;std::string error;bool installing=false;int target=0,room=0;~Async(){cancel=true;if(thread.joinable())thread.join();}
};
struct App{
 HWND win=nullptr,view=nullptr;HINSTANCE inst=nullptr;HFONT font=nullptr,titleFont=nullptr;HBRUSH bg=nullptr,panel=nullptr;std::map<int,HWND> c;std::vector<HWND> labels;HWND heading{},roomInfo{},itemInfo{},promptInfo{},modeInfo{};Editor e;std::unique_ptr<Renderer> render;std::optional<Item> preview;int replaceId=0,selected=0;int copyDest=-1;
 Camera sourceCamera;
 struct Pointer {
    POINT down{};
    Grab grip;
    bool moved=false,hadPreview=false,hitPreview=false;
    Vec oldPosition{};
 };
 std::optional<Pointer> pointer;
 std::unique_ptr<Async> job;bool dirty=false,drawing=true,dpiLayout=false,recoveryMode=false;POINT last{};int drag=0;bool testMode=false;fs::path testSaveDir;std::wstring loadedPrompt;int dpi=96;std::chrono::steady_clock::time_point changed=std::chrono::steady_clock::now();
 App(HINSTANCE h,bool testing=false):inst(h),testMode(testing){dpi=int(GetDpiForSystem());bg=CreateSolidBrush(RGB(24,33,38));panel=CreateSolidBrush(RGB(38,48,54));}
 ~App(){job.reset();render.reset();if(font)DeleteObject(font);if(titleFont)DeleteObject(titleFont);if(bg)DeleteObject(bg);if(panel)DeleteObject(panel);}
 HWND ctrl(const wchar_t* cls,const wchar_t* text,DWORD style,int id,DWORD ex=0){HWND h=CreateWindowExW(ex,cls,text,WS_CHILD|WS_VISIBLE|style,0,0,1,1,win,(HMENU)INT_PTR(id),inst,nullptr);if(!h)throw std::runtime_error("control creation");if(id)c[id]=h;else labels.push_back(h);return h;}
 HWND label(const wchar_t* t){return ctrl(L"STATIC",t,SS_LEFT,0);}
 HWND button(int id,const wchar_t* t){return ctrl(L"BUTTON",t,WS_TABSTOP|BS_PUSHBUTTON,id);}
 HWND edit(int id,const wchar_t* t,bool multiline=false){return ctrl(L"EDIT",t,WS_TABSTOP|WS_BORDER|(multiline?ES_MULTILINE|ES_AUTOVSCROLL|ES_WANTRETURN|WS_VSCROLL:ES_AUTOHSCROLL),id);}
 void fonts(){if(font)DeleteObject(font);if(titleFont)DeleteObject(titleFont);font=CreateFontW(-MulDiv(15,dpi,96),0,0,0,FW_NORMAL,0,0,0,DEFAULT_CHARSET,0,0,CLEARTYPE_QUALITY,0,L"Yu Gothic UI");titleFont=CreateFontW(-MulDiv(23,dpi,96),0,0,0,FW_BOLD,0,0,0,DEFAULT_CHARSET,0,0,CLEARTYPE_QUALITY,0,L"Yu Gothic UI");for(auto&[id,h]:c)SendMessageW(h,WM_SETFONT,WPARAM(font),TRUE);for(auto h:labels)SendMessageW(h,WM_SETFONT,WPARAM(font),TRUE);SendMessageW(heading,WM_SETFONT,WPARAM(titleFont),TRUE);}
 #include "tutorial_ui.inl"
 HWND styleLabel=nullptr;
 void buildStyleBar() {
    styleLabel=label(L"画風");
    button(STYLE_PREV,L"前へ");
    auto listStyle=CBS_DROPDOWNLIST|CBS_NOINTEGRALHEIGHT|WS_VSCROLL|WS_TABSTOP;
    ctrl(L"COMBOBOX",L"",listStyle,STYLE_LIST);
    for(const auto& s:styles)SendMessageW(c[STYLE_LIST],CB_ADDSTRING,0,LPARAM(s.label));
    button(STYLE_NEXT,L"次へ");
    ctrl(L"COMBOBOX",L"",listStyle,STYLE_LEVEL);
    for(auto s:{L"強さ  25%",L"強さ  50%",L"強さ  75%",L"強さ 100%"})
        SendMessageW(c[STYLE_LEVEL],CB_ADDSTRING,0,LPARAM(s));
    ctrl(L"BUTTON",L"標準と比較",BS_AUTOCHECKBOX|BS_PUSHLIKE|WS_TABSTOP,STYLE_COMPARE);
 }
 int layoutStyleBar(int x,int w) {
    const bool compact=w<556;
    const int group=compact?w:std::min(420,w-240);
    auto move=[&](HWND child,int offset,int y,int width,int height) {
        MoveWindow(child,px(x+offset),px(y),px(width),px(height),TRUE);
    };
    move(styleLabel,0,59,36,24);
    move(c[STYLE_PREV],38,54,51,32);
    move(c[STYLE_LIST],95,56,std::max(80,group-152),374);
    SendMessageW(c[STYLE_LIST],CB_SETDROPPEDWIDTH,px(208),0);
    move(c[STYLE_NEXT],group-51,54,51,32);
    int right=compact?38:w-232,top=compact?91:54;
    move(c[STYLE_LEVEL],right,top+2,110,148);
    move(c[STYLE_COMPARE],right+116,top,116,32);
    return top+39;
 }
 void syncStyles() {
    if(!render)return;
    auto& look=render->visual;
    bool available=render->hasEffects(),enabled=available&&look.index!=0;
    if(GetSelection(STYLE_LIST)!=look.index)SendMessageW(c[STYLE_LIST],CB_SETCURSEL,look.index,0);
    if(GetSelection(STYLE_LEVEL)!=look.strength/25-1)
        SendMessageW(c[STYLE_LEVEL],CB_SETCURSEL,look.strength/25-1,0);
    for(int id:{STYLE_LIST,STYLE_PREV,STYLE_NEXT})EnableWindow(c[id],available);
    EnableWindow(c[STYLE_LEVEL],enabled&&!look.compare);
    EnableWindow(c[STYLE_COMPARE],enabled);
    SendMessageW(c[STYLE_COMPARE],BM_SETCHECK,look.compare||look.held?BST_CHECKED:BST_UNCHECKED,0);
    set(c[STYLE_COMPARE],!available?L"標準のみ":look.compare?L"画風に戻す":look.held?L"標準を表示中":L"標準と比較");
 }
 void restoreStyles() {
    try {render->visual=Visual::decode(readFile(saveDir()/"visual.json",4096));}
    catch(const std::exception&){render->visual={};}
    syncStyles();
 }
 void rememberStyle() {
    syncStyles();
    if(practice)return;
    try {
        auto path=saveDir()/"visual.json";
        TempFile tmp(path.parent_path());
        writeFile(tmp.path,render->visual.encode());
        if(!MoveFileExW(tmp.path.c_str(),path.c_str(),MOVEFILE_REPLACE_EXISTING|MOVEFILE_WRITE_THROUGH))
            throw std::runtime_error("style save");
    } catch(const std::exception&){
        status(L"画風の設定を保存できません。今回の表示には反映しています。");
    }
 }
 void changeStyle(int index) {
    if(!render||!render->hasEffects())return;
    render->visual.select(index);
    rememberStyle();
    if(practice&&render->visual.active()!=0){
        practice->lesson.credit(Tutorial::Style);
        syncPractice();
    }
 }
 void styleCommand(int id,int code) {
    if(!render||!render->hasEffects())return;
    auto& look=render->visual;
    if(id==STYLE_LIST||id==STYLE_LEVEL){
        if(code==CBN_SELCHANGE){
            int at=GetSelection(id);
            if(id==STYLE_LIST&&at>=0)changeStyle(at);
            else if(id==STYLE_LEVEL&&at>=0&&at<4){
                look.strength=(at+1)*25;
                rememberStyle();
            }
        }
        return;
    }
    if(code!=BN_CLICKED)return;
    if(id==STYLE_COMPARE&&look.index){
        look.compare=!look.compare;
        look.held=false;
        syncStyles();
    } else if(id==STYLE_PREV||id==STYLE_NEXT) {
        changeStyle(look.index+(id==STYLE_PREV?-1:1));
    }
    SetFocus(view);
 }
 void build(HWND h){
 win=h;dpi=GetDpiForWindow(win);heading=label(L"PROMPT ROOM / 家具工房");roomInfo=label(L"部屋");itemInfo=label(L"家具");promptInfo=label(L"家具をつくる");modeInfo=label(L"デモ生成");
 ctrl(L"LISTBOX",L"",WS_BORDER|WS_VSCROLL|LBS_NOTIFY|WS_TABSTOP,ROOMS);edit(ROOM_NAME,L"新しい部屋");ctrl(L"COMBOBOX",L"",CBS_DROPDOWNLIST|WS_VSCROLL|WS_TABSTOP,SIZE);for(auto s:{L"S  6×6m",L"M  10×10m",L"L  14×14m"})SendMessageW(c[SIZE],CB_ADDSTRING,0,LPARAM(s));SendMessageW(c[SIZE],CB_SETCURSEL,1,0);
 button(NEW_ROOM,L"＋ 部屋作成");button(DUP_ROOM,L"部屋を複製");button(DEL_ROOM,L"部屋を削除");ctrl(L"BUTTON",L"自由配置（重複可）",BS_AUTOCHECKBOX|WS_TABSTOP,FREE_MODE);ctrl(L"LISTBOX",L"",WS_BORDER|WS_VSCROLL|LBS_NOTIFY|WS_TABSTOP,ITEMS);
 edit(PROMPT,L"",true);SendMessageW(c[PROMPT],EM_SETLIMITTEXT,500,0);button(GENERATE,L"家具を生成");button(OTHER,L"別家具として生成");button(NEW_ITEM,L"＋ 新規家具");edit(NAME,L"");SendMessageW(c[NAME],EM_SETLIMITTEXT,80,0);button(RENAME,L"名前変更");button(DUP,L"複製");button(DELETE_ITEM,L"削除");button(COPY_ROOM,L"他室へコピー");button(MOVE,L"配置移動");button(ROT_L,L"↶ 45°");button(ROT_R,L"↷ 45°");button(SCALE_DOWN,L"縮小");button(SCALE_UP,L"拡大");button(MOVE_LEFT,L"←");button(MOVE_RIGHT,L"→");button(MOVE_UP,L"↑");button(MOVE_DOWN,L"↓");button(CONFIRM,L"配置／置換を確定");button(CANCEL,L"取消");
 button(UNDO,L"元に戻す");button(REDO,L"やり直す");button(SAVE,L"保存");button(LOAD,L"読込");button(EXPORT,L"書出");button(RESET,L"視点リセット");button(GRID,L"グリッド");buildStyleBar();
 ctrl(L"COMBOBOX",L"",CBS_DROPDOWNLIST|WS_TABSTOP,AI_MODE);SendMessageW(c[AI_MODE],CB_ADDSTRING,0,LPARAM(L"デモ生成（AIなし）"));SendMessageW(c[AI_MODE],CB_ADDSTRING,0,LPARAM(L"Qwen ローカル"));SendMessageW(c[AI_MODE],CB_SETCURSEL,0,0);button(INSTALL,L"Qwenモデル導入");button(STOP,L"処理を取消");ctrl(L"STATIC",L"",SS_LEFT,STATUS);
 buildPractice();
 view=CreateWindowExW(0,L"PRView",L"",WS_CHILD|WS_VISIBLE|WS_CLIPSIBLINGS|WS_TABSTOP,0,0,1,1,win,nullptr,inst,this);if(!view)throw std::runtime_error("viewport");fonts();layout();
 if(!testMode)restore();
 render=std::make_unique<Renderer>();render->init(view,testMode);
 if(testMode)syncStyles();else restoreStyles();
 if(!render->hasEffects())status(L"画風を初期化できないため、標準表示で続行します。");
 refresh(true);if(get(c[STATUS]).empty())roomOpened();
 if(!testMode)SetTimer(win,1,30,nullptr);}
 int px(int n){return MulDiv(n,dpi,96);}
 void layout(){
    if(!win||!view)return;
    RECT client{};
    GetClientRect(win,&client);
    layoutClient(MulDiv(client.right,96,dpi),MulDiv(client.bottom,96,dpi));
 }
 void layoutClient(int W,int H){
 int left=244,right=326,rx=W-right-12;int vw=std::max(40,rx-left-20);auto pos=[&](HWND h,int x,int y,int w,int hgt){MoveWindow(h,px(x),px(y),px(w),px(hgt),TRUE);};auto p=[&](int id,int x,int y,int w,int h){pos(c[id],x,y,w,h);};
 layoutPractice(W,rx);
 pos(heading,12,8,290,36);int x=310;for(auto id:{UNDO,REDO,SAVE,LOAD,EXPORT,RESET,GRID}){int w=id==RESET?100:76;p(id,x,12,w,30);x+=w+5;}pos(roomInfo,12,55,left-16,24);p(ROOMS,12,82,left-16,100);p(ROOM_NAME,12,188,left-16,26);p(SIZE,12,220,left-16,120);p(NEW_ROOM,12,252,left-16,32);p(DUP_ROOM,12,290,110,29);p(DEL_ROOM,130,290,98,29);p(FREE_MODE,12,326,left-16,24);pos(itemInfo,12,357,left-16,26);p(ITEMS,12,387,left-16,std::max(70,H-444));int viewTop=layoutStyleBar(left+4,vw);
 pos(view,left+4,viewTop,vw,std::max(40,H-viewTop-49));
 pos(promptInfo,rx,55,right,24);p(PROMPT,rx,81,right,100);p(GENERATE,rx,188,right,34);p(OTHER,rx,228,206,29);p(NEW_ITEM,rx+211,228,115,29);p(NAME,rx,264,208,27);p(RENAME,rx+213,264,113,27);p(DUP,rx,298,100,29);p(DELETE_ITEM,rx+105,298,100,29);p(COPY_ROOM,rx+210,298,116,29);p(MOVE,rx,334,107,29);p(ROT_L,rx+112,334,105,29);p(ROT_R,rx+222,334,104,29);p(SCALE_DOWN,rx,370,160,28);p(SCALE_UP,rx+166,370,160,28);int j=0;for(int id:{MOVE_LEFT,MOVE_RIGHT,MOVE_UP,MOVE_DOWN}){p(id,rx+j*82,405,77,28);j++;}p(CONFIRM,rx,440,220,34);p(CANCEL,rx+226,440,100,34);
 pos(modeInfo,rx,484,right,24);p(AI_MODE,rx,511,right,120);p(INSTALL,rx,548,205,29);p(STOP,rx+212,548,114,29);p(STATUS,12,H-40,W-24,34);
 if(render){RECT v;GetClientRect(view,&v);render->resize(v.right,v.bottom);syncStyles();
    if(practice&&!render->hasEffects()){
        practice->lesson.effectsUnavailable();
        ShowWindow(c[LESSON_FIRST+int(Tutorial::Style)],SW_HIDE);
        syncPractice();
    }
 }}
 void status(std::wstring s){set(c[STATUS],s);}
 void roomOpened(){status(L"「"+wide(e.room().name)+L"」を開きました。");}
 Item* item(){for(auto&i:e.room().items)if(i.id==selected)return &i;return nullptr;}
 bool allowDiscard(){if(get(c[PROMPT])==loadedPrompt)return true;if(testMode)return false;return MessageBoxW(win,L"未適用のプロンプトを破棄しますか？",L"下書き",MB_YESNO|MB_ICONQUESTION|MB_DEFBUTTON2)==IDYES;}
 void mark(){if(practice)return;dirty=true;changed=std::chrono::steady_clock::now();}
 bool hasRuntime() const {
    std::error_code ec;
    return fs::is_regular_file(runtimePath(),ec);
 }
 bool hasModel() const {
    std::error_code ec;
    return fs::is_regular_file(modelPath(),ec);
 }
 void syncModelUI() {
    if(practice){set(modeInfo,L"練習室   /   デモ生成（AIなし）");return;}
    bool local=GetSelection(AI_MODE)==1;
    bool installed=hasModel();
    set(c[INSTALL],installed?L"モデルを再検証":L"Qwenを導入  ·  491 MB");
    if(job) set(modeInfo,job->installing?L"Qwen  /  ダウンロード・検証中":L"Qwen  /  家具を生成中");
    else if(!hasRuntime()) set(modeInfo,L"推論用ファイルが不足しています");
    else if(!installed) set(modeInfo,L"Qwen  /  モデル未導入");
    else set(modeInfo,local?L"Qwen  /  端末内で生成":L"Qwen  /  導入済み・デモ選択中");
 }
 int visibleIndex()const {return copyDest<0?e.project.active:copyDest;}
 const Room& shownRoom()const {return e.project.rooms.at(visibleIndex());}
 void refresh(bool prompt=false){auto&r=shownRoom();auto t=types[r.type];set(roomInfo,L"部屋  "+std::to_wstring(e.project.rooms.size())+L"/12");set(itemInfo,L"家具 "+std::to_wstring(r.items.size())+L"/"+std::to_wstring(t.objects)+L"   部品 "+std::to_wstring(partCount(r))+L"/"+std::to_wstring(t.parts));SendMessageW(c[ROOMS],LB_RESETCONTENT,0,0);for(auto&rm:e.project.rooms){auto s=wide(rm.name)+L"  ["+wide(types[rm.type].name)+L"]";SendMessageW(c[ROOMS],LB_ADDSTRING,0,LPARAM(s.c_str()));}SendMessageW(c[ROOMS],LB_SETCURSEL,visibleIndex(),0);SendMessageW(c[ITEMS],LB_RESETCONTENT,0,0);for(size_t k=0;k<r.items.size();k++){auto&it=r.items[k];auto s=wide(it.name);SendMessageW(c[ITEMS],LB_ADDSTRING,0,LPARAM(s.c_str()));if(it.id==selected)SendMessageW(c[ITEMS],LB_SETCURSEL,k,0);}SendMessageW(c[FREE_MODE],BM_SETCHECK,r.free?BST_CHECKED:BST_UNCHECKED,0);
 Item* i=item();if(!i)selected=0;set(promptInfo,copyDest>=0?L"家具をつくる — 他室へコピー":i?L"家具をつくる — 選択中":L"家具をつくる — 新規");set(c[GENERATE],i?L"上書き再生成":L"家具を生成");if(prompt){loadedPrompt=i?wide(i->prompt):L"";set(c[PROMPT],loadedPrompt);set(c[NAME],i?wide(i->name):L"");}syncModelUI();bool busy=bool(job),pending=bool(preview);for(int id:{ROOMS,ITEMS,NEW_ROOM,DUP_ROOM,DEL_ROOM,FREE_MODE,GENERATE,OTHER,NEW_ITEM,DUP,DELETE_ITEM,COPY_ROOM,MOVE,RENAME,UNDO,REDO,LOAD,AI_MODE,INSTALL})EnableWindow(c[id],!busy&&!pending);EnableWindow(c[OTHER],i&&!busy&&!pending);for(int id:{ROT_L,ROT_R,SCALE_UP,SCALE_DOWN,MOVE_LEFT,MOVE_RIGHT,MOVE_UP,MOVE_DOWN})EnableWindow(c[id],!busy&&(i||pending));for(int id:{DUP,DELETE_ITEM,COPY_ROOM,MOVE,RENAME})EnableWindow(c[id],i&&!busy&&!pending);EnableWindow(c[UNDO],!pending&&!busy&&e.canUndo());
 EnableWindow(c[REDO],!pending&&!busy&&e.canRedo());
 EnableWindow(c[CONFIRM],pending&&!busy&&validate(r,*preview,replaceId).empty());EnableWindow(c[CANCEL],pending);EnableWindow(c[STOP],busy);EnableWindow(c[PROMPT],!busy&&!pending);EnableWindow(c[NAME],i&&!busy&&!pending);
 syncPractice();}
 int GetSelection(int id){return int(SendMessageW(c[id],CB_GETCURSEL,0,0));}
 void select(int id){if(id==selected)return;if(job||preview||!allowDiscard()){refresh(false);return;}selected=id;refresh(true);}
 void cancelPreview() {
    if(!preview)return;
    if(copyDest>=0)render->camera=sourceCamera;
    preview.reset();
    replaceId=0;
    copyDest=-1;
    refresh(false);
    status(L"取り消しました。元の家具は変更されていません。");
    SetFocus(view);
 }
 void showPreview(Item i,int target) {
    if(target) {
        auto old=item();
        if(!old||old->id!=target){status(L"対象が変更されています。");return;}
        i.id=target;
        i.name=old->name;
        i.x=old->x;
        i.z=old->z;
        i.yaw=old->yaw;
        i.scale=old->scale;
    } else {
        i.id=0;
        if(copyDest>=0 && !validate(shownRoom(),i).empty())i.x=i.z=0;
        findSpace(shownRoom(),i);
    }
    replaceId=target;
    preview=std::move(i);
    refresh(false);
    previewStatus();
    SetFocus(view);
 }
 void previewStatus() {
    if(!preview)return;
    auto err=validate(shownRoom(),*preview,replaceId);
    wchar_t coords[128]{};
    std::swprintf(coords,128,L"X %.2f m   Z %.2f m   %.0f°   %.1f×     ",
        preview->x,preview->z,preview->yaw*180/pi,preview->scale);
    std::wstring prefix=copyDest<0?L"":L"コピー先「"+wide(clipUtf8(shownRoom().name,42))+L"」    ";
    status(prefix+coords+(err.empty()?L"左ドラッグで調整    Shift  0.1 m    Alt  自由    Enter  確定    Esc  取消":
           L"配置不可    "+reason(err)+L"    Esc  取消"));
    EnableWindow(c[CONFIRM],err.empty());
    syncGuide();
 }
 void confirm() {
    if(!preview)return;
    bool keepDraft=replaceId&&item()&&item()->prompt==preview->prompt&&get(c[PROMPT])!=loadedPrompt;
    std::optional<Item> old;
    if(practice&&replaceId&&item())old=*item();
    auto err=e.commitTo(visibleIndex(),*preview,replaceId);
    if(!err.empty()){previewStatus();return;}
    if(practice)practice->lesson.confirmed(old,*preview);
    selected=replaceId?replaceId:e.room().items.back().id;
    preview.reset();
    replaceId=0;
    copyDest=-1;
    mark();
    refresh(!keepDraft);
    status(L"家具を確定しました。");
    SetFocus(view);
 }
 void beginCopy(int dest) {
    auto src=item();
    if(practice||!src||preview||job||dest<0||dest>=int(e.project.rooms.size())||dest==e.project.active)return;
    if(!hasCapacity(e.project.rooms[dest],*src)){status(L"コピー先の家具数または部品数の上限です。");return;}
    if(!allowDiscard())return;
    sourceCamera=render->camera;
    render->camera={};
    copyDest=dest;
    showPreview(*src,0);
 }
 void chooseCopyRoom() {
    if(!item())return;
    if(e.project.rooms.size()<2){status(L"先に別の部屋を作成してください。");return;}
    HMENU menu=CreatePopupMenu();
    if(!menu){status(L"部屋一覧を開けませんでした。");return;}
    for(int k=0;k<int(e.project.rooms.size());++k){
        if(k==e.project.active)continue;
        const auto& room=e.project.rooms[k];
        const auto type=types[room.type];
        std::wstring name;
        for(auto ch:wide(room.name)){
            if(ch==L'&')name+=L'&';
            name+=ch<32?L' ':ch;
        }
        const bool fits=hasCapacity(room,*item());
        auto caption=std::to_wstring(k+1)+L"   "+name+L"  ["+wide(type.name)+L"]    残り "+
              std::to_wstring(type.objects-int(room.items.size()))+L" 個  /  "+
              std::to_wstring(type.parts-partCount(room))+L" 部品"+(fits?L"":L"   容量不足");
        AppendMenuW(menu,MF_STRING|(fits?MF_ENABLED:MF_GRAYED),UINT_PTR(k+1),caption.c_str());
    }
    RECT rect{};
    GetWindowRect(c[COPY_ROOM],&rect);
    int result=TrackPopupMenu(menu,TPM_RETURNCMD|TPM_NONOTIFY|TPM_RIGHTALIGN|TPM_RIGHTBUTTON,
                              rect.right,rect.bottom,0,win,nullptr);
    DestroyMenu(menu);
    if(result)beginCopy(result-1);
 }
 void generate(bool separate){auto p=narrow(get(c[PROMPT]));if(p.empty()||p.size()>2000){status(L"家具の指示を入力してください（500文字まで）。");return;}int target=separate?0:selected;if(!target&&e.room().items.size()>=size_t(types[e.room().type].objects)){status(reason("object limit"));return;}if(practice||GetSelection(AI_MODE)==0){showPreview(demo(p),target);return;}
 if(!hasRuntime()){status(L"配布版の runtime フォルダが必要です。ZIPをすべて展開してください。");return;}
 if(!hasModel()){status(L"「Qwenを導入」を押してください。入力した指示はそのまま残ります。");return;}
 job=std::make_unique<Async>();auto* j=job.get();j->target=target;j->room=e.room().id;j->thread=std::thread([j,p]{try{j->result=generateLocal(p,j->cancel);}catch(const std::exception&x){j->error=x.what();}j->done=true;});refresh(false);status(L"Qwenが生成中です。停止できます。");}
 void install(){
 if(practice)return;
 if(!hasRuntime()){status(L"推論用ファイルが見つかりません。配布版をフォルダごと展開してください。");return;}
 if(MessageBoxW(win,L"Qwen2.5-0.5B Instruct（Apache-2.0）を検証し、必要な場合は Hugging Face から約491 MBを取得します。\n\n完了後はQwenで生成します。デモにも戻せます。続行しますか？",L"モデル導入",MB_YESNO|MB_ICONQUESTION|MB_DEFBUTTON2)!=IDYES)return;job=std::make_unique<Async>();auto*j=job.get();j->installing=true;j->thread=std::thread([j]{try{installModel(j->cancel,j->progress);}catch(const std::exception&x){j->error=x.what();}j->done=true;});refresh(false);status(L"モデルを取得中…");}
 void adjust(float x,float z,float yaw,float scale){if(!preview){if(auto*i=item()){preview=*i;replaceId=i->id;}else return;}preview->x+=x;preview->z+=z;preview->yaw=std::fmod(preview->yaw+yaw+2*pi,2*pi);preview->scale=std::clamp(preview->scale+scale,.4f,1.8f);refresh(false);previewStatus();SetFocus(view);}
 fs::path saveDir()const {
    if(!testMode)return dataFolder();
    if(testSaveDir.empty())throw std::runtime_error("missing test sandbox");
    return testSaveDir;
 }
 void restore() {
    recoveryMode=false;
    try {
        auto path=saveDir()/"project.json";
        auto backup=path;
        backup+=L".bak";
        if(!fs::exists(path)&&!fs::exists(backup))return;
        try {
            e.replace(fromJson(Parser(readFile(path)).parse()));
        } catch(const std::exception&) {
            e.replace(fromJson(Parser(readFile(backup)).parse()));
            status(L"バックアップから復元しました。");
        }
        dirty=false;
    } catch(const std::exception&) {
        recoveryMode=true;
        status(L"セーブを復元できませんでした。元データを残して project-recovery.json に保存します。");
    }
 }
 void save(bool report=true) {
    if(practice)return;
    atomicSave(saveDir()/(recoveryMode?"project-recovery.json":"project.json"),e.project);
    dirty=false;
    if(report)status(preview?L"確定済みの家具を保存しました。配置候補は保存されません。":L"保存しました。");
 }
 std::optional<fs::path> chooseFile(bool write){wchar_t name[32768]=L"";OPENFILENAMEW d{};d.lStructSize=sizeof(d);d.hwndOwner=win;d.lpstrFilter=L"Prompt Room project (*.json)\0*.json\0All files\0*.*\0\0";d.lpstrFile=name;d.nMaxFile=32768;d.lpstrDefExt=L"json";d.Flags=OFN_PATHMUSTEXIST|OFN_NOCHANGEDIR|(write?OFN_OVERWRITEPROMPT:OFN_FILEMUSTEXIST);if(write?GetSaveFileNameW(&d):GetOpenFileNameW(&d))return fs::path(name);return {};}
 void command(int id,int code){
 if(practiceCommand(id,code))return;
 if(id>=STYLE_PREV&&id<=STYLE_COMPARE){styleCommand(id,code);return;}
 if(id==ROOMS&&code==LBN_SELCHANGE){int k=int(SendMessageW(c[ROOMS],LB_GETCURSEL,0,0));if(k>=0&&k<int(e.project.rooms.size())&&k!=e.project.active&&!job&&!preview&&allowDiscard()){e.project.active=k;selected=0;mark();refresh(true);render->camera={};roomOpened();}else refresh(false);return;}if(id==ITEMS&&code==LBN_SELCHANGE){int k=int(SendMessageW(c[ITEMS],LB_GETCURSEL,0,0));if(k>=0&&k<int(e.room().items.size()))select(e.room().items[k].id);return;}if(id==AI_MODE&&code==CBN_SELCHANGE){refresh(false);return;}if(code!=BN_CLICKED)return;
 if(id==STOP&&job){job->cancel=true;status(L"処理を取り消しています…");return;}if(id==SAVE){save();return;}if(id==EXPORT){if(auto p=chooseFile(true)){atomicSave(*p,e.project);status(L"書き出しました。");}return;}if(id==GRID){render->grid=!render->grid;return;}if(id==RESET){render->camera={};return;}if(job)return;
 if(id==CANCEL){cancelPreview();return;}if(id==CONFIRM){confirm();return;}if(id==ROT_L){adjust(0,0,-pi/4,0);return;}if(id==ROT_R){adjust(0,0,pi/4,0);return;}if(id==SCALE_DOWN){adjust(0,0,0,-.1f);return;}if(id==SCALE_UP){adjust(0,0,0,.1f);return;}if(id==MOVE_LEFT){adjust(-.5f,0,0,0);return;}if(id==MOVE_RIGHT){adjust(.5f,0,0,0);return;}if(id==MOVE_UP){adjust(0,-.5f,0,0);return;}if(id==MOVE_DOWN){adjust(0,.5f,0,0);return;}if(preview)return;
 switch(id){case GENERATE:generate(false);break;case OTHER:generate(true);break;case NEW_ITEM:if(selected){select(0);}else if(allowDiscard()){loadedPrompt=L"";set(c[PROMPT],L"");}break;case INSTALL:install();break;case MOVE:if(auto*i=item())showPreview(*i,i->id);break;case DUP:if(auto*i=item();i&&allowDiscard()){Item q=*i;q.name="Copy "+clipUtf8(q.name,300);q.x+=.5f;showPreview(q,0);}break;
 case COPY_ROOM:chooseCopyRoom();break;
 case DELETE_ITEM:if(selected&&allowDiscard()&&e.erase(selected)){selected=0;mark();refresh(true);status(L"削除しました。元に戻すことができます。");}break;
 case RENAME:if(auto*i=item()){auto n=narrow(get(c[NAME]));if(!n.empty()&&n.size()<=320){e.checkpoint();i->name=n;mark();refresh(false);status(L"名前を変更しました。");}}break;
 case NEW_ROOM:if(allowDiscard()){if(e.newRoom(narrow(get(c[ROOM_NAME])),GetSelection(SIZE))){selected=0;mark();refresh(true);render->camera={};status(L"新しい部屋を作成しました。");}else status(L"部屋数の上限（12）または名前の制限です。");}break;
 case DUP_ROOM:if(allowDiscard()&&e.cloneRoom()){selected=0;mark();refresh(true);status(L"部屋を複製しました。");}else status(L"部屋を複製できません。");break;
 case DEL_ROOM:if(e.project.rooms.size()<=1){status(L"最後の部屋は削除できません。");break;}if(allowDiscard()&&MessageBoxW(win,(L"「"+wide(e.room().name)+L"」を削除しますか？ Undoで復旧可能です。").c_str(),L"部屋削除",MB_YESNO|MB_ICONWARNING|MB_DEFBUTTON2)==IDYES){save(false);if(e.deleteRoom()){mark();selected=0;refresh(true);status(L"部屋を削除しました。");}}break;
 case FREE_MODE:{auto&r=e.room();bool desired=SendMessageW(c[FREE_MODE],BM_GETCHECK,0,0)==BST_CHECKED;if(!desired){Room tmp=r;tmp.free=false;for(auto&i:tmp.items)if(!validate(tmp,i,i.id).empty()){refresh(false);status(L"重複している家具を整理してから切り替えてください。");return;}}if(desired!=r.free){e.checkpoint();r.free=desired;mark();}refresh(false);break;}
 case UNDO:case REDO:if(allowDiscard()&&(id==UNDO?e.undo():e.redo())){selected=0;mark();refresh(true);status(id==UNDO?L"元に戻しました。":L"やり直しました。");}break;
 case LOAD:if(allowDiscard()){if(auto p=chooseFile(false)){auto q=fromJson(Parser(readFile(*p)).parse());if(MessageBoxW(win,L"ファイルの作品に切り替えますか？ 現在の作品を先に保存します。",L"読込",MB_YESNO|MB_DEFBUTTON2)==IDYES){save(false);e.replace(std::move(q));selected=0;mark();refresh(true);roomOpened();}}}break;
 default:break;}}
 void timer(){if(job){if(job->done){auto j=std::move(job);if(j->thread.joinable())j->thread.join();refresh(false);if(j->cancel){status(L"処理を取り消しました。");}else if(!j->error.empty()){status(L"処理失敗： "+wide(j->error));}else if(j->installing){SendMessageW(c[AI_MODE],CB_SETCURSEL,1,0);syncModelUI();status(L"Qwenの検証が完了しました。次の家具は端末内で生成します。");}else if(j->result&&j->room==e.room().id&&j->target==selected){showPreview(std::move(*j->result),j->target);}else if(j->result&&j->room==e.room().id&&j->target==0){showPreview(std::move(*j->result),0);}else status(L"生成先が変更されたため結果を破棄しました。");}else if(job->installing&&!job->cancel)status(L"Qwenを取得・検証中  "+std::to_wstring(job->progress.load()/1000000)+L" MB / 約491 MB");}
 if(!practice&&dirty&&std::chrono::steady_clock::now()-changed>std::chrono::seconds(2)){try{save(false);}catch(const std::exception&x){changed=std::chrono::steady_clock::now()+std::chrono::seconds(10);status(L"自動保存失敗： "+wide(x.what()));}}
 if(drawing&&render&&!IsIconic(win)){try{render->draw(shownRoom(),selected,preview,replaceId);}catch(const std::exception&x){drawing=false;status(L"描画エラー： "+wide(x.what())+L"。保存は引き続き可能です。");}}}
 void startPointer(int x,int y) {
    if(drag||pointer||job)return;
    SetFocus(view);
    Vec floor;
    if(!render->floorPoint(x,y,shownRoom(),floor))return;
    Pointer p;
    p.down={x,y};
    if(preview){
        p.hadPreview=true;
        p.oldPosition={preview->x,0,preview->z};
        p.hitPreview=render->hits(x,y,shownRoom(),*preview);
        if(p.hitPreview)p.grip=Grab::start(*preview,floor);
    }else{
        int hit=render->pick(x,y,e.room());
        // A draft confirmation may consume the mouse-up. Do not take capture
        // for that press, even if the user accepts the new selection.
        bool dialog=hit!=selected&&get(c[PROMPT])!=loadedPrompt;
        select(hit);
        if(dialog||!hit||!item())return;
        p.grip=Grab::start(*item(),floor);
    }
    pointer=p;
    SetCapture(view);
 }
 void trackPointer(int x,int y,WPARAM keys,bool release) {
    if(!pointer)return;
    auto& p=*pointer;
    if(!p.moved) {
        bool threshold=std::abs(x-p.down.x)>=px(4)||std::abs(y-p.down.y)>=px(4);
        if(!threshold&&!(release&&p.hadPreview&&!p.hitPreview))return;
        if(!p.hadPreview){
            if(!item()||selected!=p.grip.id)return;
            showPreview(*item(),selected);
        }
        p.moved=true;
    }
    Vec floor;
    if(!preview||!render->floorPoint(x,y,shownRoom(),floor))return;
    float step=(GetKeyState(VK_MENU)&0x8000)?0.f:((keys&MK_SHIFT)?.1f:.5f);
    p.grip.update(*preview,floor,step);
    previewStatus();
 }
 void stopPointer(bool interrupted) {
    auto p=pointer;
    pointer.reset();
    drag=0;
    if(GetCapture()==view)ReleaseCapture();
    if(interrupted&&p&&p->moved&&preview){
        if(p->hadPreview){
            preview->x=p->oldPosition.x;
            preview->z=p->oldPosition.z;
            previewStatus();
        } else cancelPreview();
    }
 }
 void key(WPARAM w) {
    if(w==VK_ESCAPE) {
        stopPointer(false);
        if(job)command(STOP,0);
        else if(preview)cancelPreview();
        else if(practice)leavePractice();
        else select(0);
        return;
    }
    if(drag||pointer)return;
    bool ctrl=(GetKeyState(VK_CONTROL)&0x8000)!=0;
    if(w==VK_RETURN)command(CONFIRM,0);
    else if(w=='Q')command(ROT_L,0);
    else if(w=='E')command(ROT_R,0);
    else if(w==VK_DELETE)command(DELETE_ITEM,0);
    else if(w==VK_HOME)command(RESET,0);
    else if(w=='G')command(GRID,0);
    else if(ctrl&&w=='D')command(DUP,0);
    else if(ctrl&&w=='S')command(SAVE,0);
    else if(ctrl&&w=='Z')command(UNDO,0);
    else if(ctrl&&w=='Y')command(REDO,0);
    else if(!job&&w>=VK_LEFT&&w<=VK_DOWN) {
        float step=(GetKeyState(VK_SHIFT)&0x8000)?.1f:.5f;
        adjust(w==VK_LEFT?-step:w==VK_RIGHT?step:0,
               w==VK_UP?-step:w==VK_DOWN?step:0,0,0);
    }
 }
 void mouse(UINT m,WPARAM w,LPARAM l) {
    if(m==WM_CAPTURECHANGED||m==WM_CANCELMODE||m==WM_KILLFOCUS) {
        if(render&&render->visual.held){render->visual.held=false;syncStyles();}
        stopPointer(true);
        return;
    }
    if(!render||!drawing)return;
    int x=GET_X_LPARAM(l),y=GET_Y_LPARAM(l);
    switch(m){
    case WM_LBUTTONDOWN:startPointer(x,y);break;
    case WM_LBUTTONUP:
        if(pointer){trackPointer(x,y,w,true);stopPointer(false);}
        break;
    case WM_RBUTTONDOWN:case WM_MBUTTONDOWN:
        if(!drag&&!pointer) {
            SetFocus(view);
            SetCapture(view);
            drag=m==WM_RBUTTONDOWN?1:2;
            last={x,y};
        }
        break;
    case WM_RBUTTONUP:case WM_MBUTTONUP:
        if(drag==(m==WM_RBUTTONUP?1:2))stopPointer(false);
        break;
    case WM_MOUSEMOVE:
        if(pointer)trackPointer(x,y,w,false);
        else if(drag) {
            float dx=float(x-last.x),dy=float(y-last.y);
            auto& cam=render->camera;
            if(drag==1){
                cam.yaw+=dx*.008f;
                cam.elev=std::clamp(cam.elev+dy*.007f,.2f,1.35f);
            }else{
                float a=cam.yaw;
                cam.panX+=(std::cos(a)*dx+std::sin(a)*dy)*-.018f/cam.zoom;
                cam.panZ+=(-std::sin(a)*dx+std::cos(a)*dy)*-.018f/cam.zoom;
            }
            last={x,y};
        }
        break;
    case WM_MOUSEWHEEL:
        if(!pointer)render->camera.zoom=std::clamp(render->camera.zoom*
            std::pow(1.12f,GET_WHEEL_DELTA_WPARAM(w)/120.f),.5f,2.6f);
        break;
    case WM_KEYUP:
        if(w==VK_SPACE&&render->visual.held){render->visual.held=false;syncStyles();}
        break;
    case WM_KEYDOWN:
        if(w==VK_ESCAPE&&(l&(LPARAM(1)<<30)))break;
        if((w=='V'||w=='0'||w==VK_SPACE)&&!(GetKeyState(VK_CONTROL)&0x8000)) {
            if((l&(LPARAM(1)<<30))||pointer||drag||!render->hasEffects())break;
            auto& look=render->visual;
            if(w=='V')changeStyle(look.index+((GetKeyState(VK_SHIFT)&0x8000)?-1:1));
            else if(w=='0')changeStyle(0);
            else if(look.index&&!look.compare){look.held=true;syncStyles();}
        } else key(w);
        break;
    }
 }
 bool close(){if(practice)leavePractice();if(job){if(MessageBoxW(win,L"処理を取り消して終了しますか？",L"終了",MB_YESNO|MB_DEFBUTTON2)!=IDYES)return false;job->cancel=true;job.reset();}if(preview&&MessageBoxW(win,L"未確定の家具を取り消して終了しますか？",L"終了",MB_YESNO|MB_DEFBUTTON2)!=IDYES)return false;try{save(false);}catch(const std::exception&x){if(testMode)throw;if(MessageBoxW(win,(L"保存に失敗： "+wide(x.what())+L"\n保存せず終了しますか？").c_str(),L"保存失敗",MB_YESNO|MB_ICONERROR|MB_DEFBUTTON2)!=IDYES)return false;}return true;}
};
LRESULT CALLBACK viewProc(HWND h,UINT m,WPARAM w,LPARAM l){auto*a=reinterpret_cast<App*>(GetWindowLongPtrW(h,GWLP_USERDATA));if(m==WM_NCCREATE){a=static_cast<App*>(reinterpret_cast<CREATESTRUCTW*>(l)->lpCreateParams);SetWindowLongPtrW(h,GWLP_USERDATA,LONG_PTR(a));}if(a){try{switch(m){case WM_ERASEBKGND:return 1;case WM_LBUTTONDOWN:case WM_LBUTTONUP:case WM_RBUTTONDOWN:case WM_RBUTTONUP:case WM_MBUTTONDOWN:case WM_MBUTTONUP:case WM_CAPTURECHANGED:case WM_CANCELMODE:case WM_KILLFOCUS:case WM_MOUSEMOVE:case WM_MOUSEWHEEL:case WM_KEYDOWN:case WM_KEYUP:a->mouse(m,w,l);return 0;case WM_GETDLGCODE:return DLGC_WANTCHARS|DLGC_WANTARROWS;}}catch(const std::exception&x){a->status(wide(x.what()));}}return DefWindowProcW(h,m,w,l);}
LRESULT CALLBACK mainProc(HWND h,UINT m,WPARAM w,LPARAM l){auto*a=reinterpret_cast<App*>(GetWindowLongPtrW(h,GWLP_USERDATA));if(m==WM_NCCREATE){a=static_cast<App*>(reinterpret_cast<CREATESTRUCTW*>(l)->lpCreateParams);SetWindowLongPtrW(h,GWLP_USERDATA,LONG_PTR(a));}if(!a)return DefWindowProcW(h,m,w,l);try{switch(m){case WM_CREATE:a->build(h);return 0;case WM_SIZE:if(w!=SIZE_MINIMIZED)a->layout();return 0;case WM_DPICHANGED:a->dpi=HIWORD(w);a->fonts();{auto*r=reinterpret_cast<RECT*>(l);SetWindowPos(h,nullptr,r->left,r->top,r->right-r->left,r->bottom-r->top,SWP_NOZORDER|SWP_NOACTIVATE);}a->layout();return 0;case WM_GETMINMAXINFO:{auto*p=reinterpret_cast<MINMAXINFO*>(l);p->ptMinTrackSize.x=a->px(1130);p->ptMinTrackSize.y=a->px(690);return 0;}case WM_COMMAND:a->command(LOWORD(w),HIWORD(w));return 0;case WM_TIMER:a->timer();return 0;case WM_CTLCOLORSTATIC:case WM_CTLCOLOREDIT:case WM_CTLCOLORLISTBOX:{HDC dc=HDC(w);bool accent=a->practice&&(HWND(l)==a->roomInfo||HWND(l)==a->modeInfo);
 SetTextColor(dc,accent?RGB(255,204,123):RGB(228,235,231));SetBkColor(dc,m==WM_CTLCOLORSTATIC?RGB(24,33,38):RGB(38,48,54));return LRESULT(m==WM_CTLCOLORSTATIC?a->bg:a->panel);}case WM_CLOSE:if(a->close())DestroyWindow(h);return 0;case WM_DESTROY:KillTimer(h,1);PostQuitMessage(0);return 0;}}catch(const std::exception&x){if(m==WM_CREATE){if(a->testMode){std::fprintf(stderr,"editor startup: %s\n",x.what());return -1;}MessageBoxW(h,wide(x.what()).c_str(),L"初期化エラー",MB_ICONERROR);return -1;}if(a->c.count(STATUS))a->status(L"エラー： "+wide(x.what()));}return DefWindowProcW(h,m,w,l);}
}
#include "../tests/visuals.inl"
int smoke(HINSTANCE instance){
 HWND parent=CreateWindowExW(0,L"STATIC",L"Prompt Room smoke",WS_OVERLAPPEDWINDOW,0,0,800,600,nullptr,nullptr,instance,nullptr);
 if(!parent){std::fprintf(stderr,"smoke: parent creation failed\n");return 2;}
 HWND child=CreateWindowExW(0,L"STATIC",L"",WS_CHILD|WS_VISIBLE,0,0,512,448,parent,nullptr,instance,nullptr);
 if(!child){DestroyWindow(parent);return 3;}
 try{ {Renderer r;r.init(child,true);auto project=initial();verifyStyles(r,project.rooms[0]);MoveWindow(child,0,0,700,500,FALSE);r.resize(700,500);verifyMarkers(r,project.rooms[0]);r.draw(project.rooms[0],project.rooms[0].items[0].id,{},0);auto u=demo("blue chair");u.x=3;u.z=2;r.draw(project.rooms[0],0,u,0);}DestroyWindow(parent);std::puts("D3D12 WARP initialization, draw and resize passed");return 0;}
 catch(const std::exception&x){std::fprintf(stderr,"D3D12 WARP smoke failed: %s\n",x.what());DestroyWindow(parent);return 4;}
}
#include "../tests/editor_interaction.inl"
int WINAPI wWinMain(HINSTANCE instance,HINSTANCE,LPWSTR commandLine,int show){SetProcessDpiAwarenessContext(DPI_AWARENESS_CONTEXT_PER_MONITOR_AWARE_V2);CoInitializeEx(nullptr,COINIT_APARTMENTTHREADED);if(commandLine&&std::wstring_view(commandLine)==L"--smoke-test"){int result=smoke(instance);CoUninitialize();return result;}bool testing=commandLine&&std::wstring_view(commandLine)==L"--editor-test";try{App app(instance,testing);WNDCLASSW vc{};vc.hInstance=instance;vc.lpszClassName=L"PRView";vc.lpfnWndProc=viewProc;vc.hCursor=LoadCursorW(nullptr,IDC_ARROW);RegisterClassW(&vc);WNDCLASSW wc{};wc.hInstance=instance;wc.lpfnWndProc=mainProc;wc.lpszClassName=L"PRMain";wc.hCursor=LoadCursorW(nullptr,IDC_ARROW);wc.hbrBackground=app.bg;wc.hIcon=LoadIconW(nullptr,IDI_APPLICATION);RegisterClassW(&wc);HWND w=CreateWindowExW(WS_EX_CONTROLPARENT,L"PRMain",L"Prompt Room DX12  |  家具工房",WS_OVERLAPPEDWINDOW|WS_CLIPCHILDREN|WS_CLIPSIBLINGS,CW_USEDEFAULT,CW_USEDEFAULT,app.px(1440),app.px(850),nullptr,nullptr,instance,&app);if(!w){CoUninitialize();return 1;}if(testing) {
    int result=1;
    try {result=editorInteraction(app);}
    catch(const std::exception& ex){std::fprintf(stderr,"Win32 editor test: %s\n",ex.what());}
    DestroyWindow(w);
    CoUninitialize();
    return result;
 }
 ShowWindow(w,show);UpdateWindow(w);MSG msg;while(GetMessageW(&msg,nullptr,0,0)>0){
    if(app.practiceShortcut(msg))continue;
    if(msg.message==WM_KEYDOWN&&msg.wParam==VK_TAB&&IsDialogMessageW(w,&msg))continue;TranslateMessage(&msg);DispatchMessageW(&msg);}CoUninitialize();return int(msg.wParam);}catch(const std::exception&x){if(testing)std::fprintf(stderr,"Editor: %s\n",x.what());else MessageBoxW(nullptr,wide(x.what()).c_str(),L"Prompt Room initialization",MB_ICONERROR);CoUninitialize();return 1;}}
