#pragma once
#include "room.hpp"
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>
#include <winhttp.h>
#include <bcrypt.h>
#include <shlobj.h>
#include <filesystem>
#include <fstream>
#include <atomic>
#include <chrono>
#include <thread>
#include <memory>
namespace pr {
namespace fs=std::filesystem;
inline fs::path dataFolder(){PWSTR value=nullptr;if(FAILED(SHGetKnownFolderPath(FOLDERID_LocalAppData,KF_FLAG_CREATE,nullptr,&value)))throw std::runtime_error("LocalAppData unavailable");fs::path p(value);CoTaskMemFree(value);p/="PromptRoomDX12";fs::create_directories(p);return p;}
inline fs::path appFolder(){std::wstring s(32768,L'\0');DWORD n=GetModuleFileNameW(nullptr,s.data(),DWORD(s.size()));if(!n||n==s.size())throw std::runtime_error("executable path");s.resize(n);return fs::path(s).parent_path();}
inline fs::path modelPath(){return dataFolder()/"models"/"qwen2.5-0.5b-instruct-q4_k_m.gguf";}
inline fs::path runtimePath(){return appFolder()/"runtime"/"llama-completion.exe";}
inline constexpr const char* modelHash="74a4da8c9fdbcd15bd1f6d01d621410d31c6fc00986f5eb687824e7b93d7a9db";
inline std::string readFile(const fs::path&p,size_t cap=20*1024*1024){std::ifstream f(p,std::ios::binary);if(!f)throw std::runtime_error("cannot open file");auto n=fs::file_size(p);if(n>cap)throw std::runtime_error("file too large");std::string s(size_t(n),'\0');f.read(s.data(),std::streamsize(s.size()));if(!f||f.peek()!=EOF)throw std::runtime_error("read failure");return s;}
inline void writeFile(const fs::path&p,std::string_view s){std::ofstream f(p,std::ios::binary|std::ios::trunc);if(!f)throw std::runtime_error("cannot write");f.write(s.data(),std::streamsize(s.size()));f.flush();if(!f)throw std::runtime_error("write failed");f.close();if(!f)throw std::runtime_error("close failed");}

struct ShaHandles {
    BCRYPT_ALG_HANDLE alg = nullptr;
    BCRYPT_HASH_HANDLE hash = nullptr;
    ~ShaHandles() {
        if (hash) BCryptDestroyHash(hash);
        if (alg) BCryptCloseAlgorithmProvider(alg,0);
    }
};

inline std::string sha256(const fs::path& path, std::atomic_bool& cancel) {
    // BCrypt references the buffer until BCryptDestroyHash.
    std::vector<UCHAR> object;
    ShaHandles state;
    if (BCryptOpenAlgorithmProvider(&state.alg, BCRYPT_SHA256_ALGORITHM, nullptr, 0) < 0)
        throw std::runtime_error("SHA256 init");
    DWORD len=0, n=0;
    if (BCryptGetProperty(state.alg, BCRYPT_OBJECT_LENGTH,
                          reinterpret_cast<PUCHAR>(&len), sizeof(len), &n, 0) < 0)
        throw std::runtime_error("SHA256 property");
    object.resize(len);
    if (BCryptCreateHash(state.alg, &state.hash, object.data(), len, nullptr, 0, 0) < 0)
        throw std::runtime_error("SHA256 create");
    std::ifstream f(path,std::ios::binary);
    if (!f || fs::file_size(path)>600ull*1024*1024) throw std::runtime_error("model file invalid");
    std::vector<UCHAR> buf(1024*1024);
    while (f) {
        if (cancel) throw std::runtime_error("cancelled");
        f.read(reinterpret_cast<char*>(buf.data()),std::streamsize(buf.size()));
        if (f.gcount() && BCryptHashData(state.hash,buf.data(),ULONG(f.gcount()),0)<0)
            throw std::runtime_error("SHA256 update");
    }
    if (!f.eof()) throw std::runtime_error("model read failure");
    UCHAR digest[32];
    if (BCryptFinishHash(state.hash,digest,32,0)<0) throw std::runtime_error("SHA256 finish");
    const char* x="0123456789abcdef";
    std::string s;
    for (auto c:digest) {s+=x[c>>4];s+=x[c&15];}
    return s;
}

struct HttpHandle {
    HINTERNET h=nullptr;
    explicit HttpHandle(HINTERNET v):h(v) {if(!h)throw std::runtime_error("HTTPS connection failed");}
    ~HttpHandle(){if(h)WinHttpCloseHandle(h);}
    HttpHandle(const HttpHandle&)=delete;
};

struct TempFile {
    fs::path path;
    explicit TempFile(const fs::path& dir) {
        wchar_t name[MAX_PATH]{};
        if (dir.wstring().size()>=MAX_PATH-20 || !GetTempFileNameW(dir.c_str(),L"prq",0,name))
            throw std::runtime_error("一時ファイルを作成できません。保存先のパスと権限を確認してください。");
        path = name;
    }
    TempFile(const TempFile&)=delete;
    ~TempFile() {std::error_code ec;fs::remove(path,ec);}
};

inline void installModel(std::atomic_bool& cancel, std::atomic_uint64_t& progress,
                         const fs::path& dst=modelPath()) {
    fs::create_directories(dst.parent_path());
    if (fs::is_regular_file(dst) && sha256(dst,cancel)==modelHash) return;
    if (fs::space(dst.parent_path()).available<500000000)
        throw std::runtime_error("モデルの保存には500 MB以上の空き容量が必要です。");
    TempFile tmp(dst.parent_path());
    HttpHandle session(WinHttpOpen(L"PromptRoomDX12/0.2", WINHTTP_ACCESS_TYPE_AUTOMATIC_PROXY,
                                   WINHTTP_NO_PROXY_NAME,WINHTTP_NO_PROXY_BYPASS,0));
    WinHttpSetTimeouts(session.h,5000,7000,15000,20000);
    HttpHandle connect(WinHttpConnect(session.h,L"huggingface.co",INTERNET_DEFAULT_HTTPS_PORT,0));
    HttpHandle req(WinHttpOpenRequest(connect.h,L"GET",
        L"/Qwen/Qwen2.5-0.5B-Instruct-GGUF/resolve/6dd44a1fb35d11b5d1b28902876ce3cc9e882d0e/"
        L"qwen2.5-0.5b-instruct-q4_k_m.gguf",
        nullptr,WINHTTP_NO_REFERER,WINHTTP_DEFAULT_ACCEPT_TYPES,WINHTTP_FLAG_SECURE));
    DWORD policy=WINHTTP_OPTION_REDIRECT_POLICY_DISALLOW_HTTPS_TO_HTTP;
    if (!WinHttpSetOption(req.h,WINHTTP_OPTION_REDIRECT_POLICY,&policy,sizeof(policy)))
        throw std::runtime_error("HTTPS redirect policy");
    if (!WinHttpSendRequest(req.h,WINHTTP_NO_ADDITIONAL_HEADERS,0,WINHTTP_NO_REQUEST_DATA,0,0,0) ||
        !WinHttpReceiveResponse(req.h,nullptr))
        throw std::runtime_error("ダウンロードできません。接続を確認してください。 WinHTTP "+std::to_string(GetLastError()));
    DWORD status=0,len=sizeof(status);
    if (!WinHttpQueryHeaders(req.h,WINHTTP_QUERY_STATUS_CODE|WINHTTP_QUERY_FLAG_NUMBER,
                             WINHTTP_HEADER_NAME_BY_INDEX,&status,&len,WINHTTP_NO_HEADER_INDEX) || status!=200)
        throw std::runtime_error("モデル配布元の応答を確認できません。HTTP "+std::to_string(status));
    std::ofstream out(tmp.path,std::ios::binary|std::ios::trunc);
    if (!out) throw std::runtime_error("モデルを保存できません。");
    std::vector<char> b(256*1024);
    uint64_t total=0;
    while (!cancel) {
        DWORD got=0;
        if (!WinHttpReadData(req.h,b.data(),DWORD(b.size()),&got))
            throw std::runtime_error("ダウンロードが中断されました。再度お試しください。");
        if (!got) break;
        total+=got;
        if (total>600ull*1024*1024) throw std::runtime_error("model too large");
        out.write(b.data(),got);
        if (!out) throw std::runtime_error("ディスクに書き込めません。空き容量を確認してください。");
        progress=total;
    }
    out.close();
    if (cancel) throw std::runtime_error("cancelled");
    if (!out || sha256(tmp.path,cancel)!=modelHash)
        throw std::runtime_error("モデルの SHA-256 が一致しないため導入を中止しました。");
    if (cancel) throw std::runtime_error("cancelled");
    if (!MoveFileExW(tmp.path.c_str(),dst.c_str(),MOVEFILE_REPLACE_EXISTING|MOVEFILE_WRITE_THROUGH))
        throw std::runtime_error("モデルを導入できません。");
}

struct Handle {
    HANDLE h=nullptr;
    explicit Handle(HANDLE v=nullptr):h(v){}
    ~Handle(){close();}
    Handle(const Handle&)=delete;
    void close(){if(h&&h!=INVALID_HANDLE_VALUE)CloseHandle(h);h=nullptr;}
};

inline std::wstring arg(const fs::path& p) {
    auto s=p.wstring();
    if(s.find(L'"')!=std::wstring::npos) throw std::runtime_error("invalid path");
    return L"\""+s+L"\"";
}

inline std::string extractObject(std::string_view s) {
    size_t start=s.find('{');
    if (start==s.npos) throw std::runtime_error("Qwenから家具データを取得できませんでした。");
    bool str=false,escape=false;
    int depth=0;
    for (size_t i=start;i<s.size();i++) {
        char c=s[i];
        if (str) {
            if (escape) escape=false;
            else if (c=='\\') escape=true;
            else if (c=='"') str=false;
        } else if (c=='"') str=true;
        else if (c=='{') ++depth;
        else if (c=='}' && --depth==0) return std::string(s.substr(start,i-start+1));
    }
    throw std::runtime_error("生成が途中で終了しました。短い指示で再度お試しください。");
}

inline Item generateLocal(std::string prompt, std::atomic_bool& cancel,
                          const fs::path& model=modelPath(), const fs::path& dir=dataFolder(),
                          int seed=-1) {
    const auto exe=runtimePath(),grammar=appFolder()/"assets"/"furniture.gbnf";
    if (!fs::is_regular_file(exe))
        throw std::runtime_error("推論ランタイムがありません。配布版をフォルダごと展開してください。");
    if (!fs::is_regular_file(model) || sha256(model,cancel)!=modelHash)
        throw std::runtime_error("Qwenモデルを導入または再検証してください。");
    if (!fs::is_regular_file(grammar)) throw std::runtime_error("家具の生成規則がありません。再展開してください。");
    if (cancel) throw std::runtime_error("cancelled");
    TempFile input(dir);
    writeFile(input.path,
        "Design a low-poly 3D furniture object. Return only JSON with name and parts. "
        "Use 1 to 6 simple parts. Dimensions in meters, y is up. "
        "Size is width,height,depth between 0.05 and 3. Coordinates near the origin. "
        "Use [0,0,0] rotation in radians unless needed. "
        "Available shapes: box, sphere, cylinder, cone, torus, icosahedron. "
        "Example for a low stand: "
        R"({"name":"Stand","parts":[{"shape":"box","size":[1,0.5,1],"position":[0,0.25,0],"rotation":[0,0,0],"color":"#8DBCCC","glow":false}]})"
        "\nMake a new design for this request: "+quote(prompt));
    SECURITY_ATTRIBUTES sa{sizeof(sa),nullptr,TRUE};
    HANDLE rd=nullptr,wr=nullptr;
    if(!CreatePipe(&rd,&wr,&sa,0)) throw std::runtime_error("pipe failed");
    Handle read(rd),write(wr),nullFile(CreateFileW(L"NUL",GENERIC_READ|GENERIC_WRITE,
        FILE_SHARE_READ|FILE_SHARE_WRITE,&sa,OPEN_EXISTING,0,nullptr));
    if (nullFile.h==INVALID_HANDLE_VALUE || !SetHandleInformation(read.h,HANDLE_FLAG_INHERIT,0))
        throw std::runtime_error("pipe configuration");

    // Pass file paths as arguments. Never interpolate the user's prompt into a shell command.
    std::wstring command=arg(exe)+L" -m "+arg(model)+L" -f "+arg(input.path)+
        L" --grammar-file "+arg(grammar)+
        L" --offline --single-turn --simple-io --no-display-prompt --no-escape --color off"
        L" --no-warmup -n 1152 -c 4096 -t 3 -ngl 0 --temp 0.45 -s "+std::to_wstring(seed);
    STARTUPINFOW si{};
    si.cb=sizeof(si);
    si.dwFlags=STARTF_USESTDHANDLES;
    si.hStdInput=nullFile.h;
    si.hStdOutput=write.h;
    si.hStdError=nullFile.h;
    PROCESS_INFORMATION info{};
    if (!CreateProcessW(exe.c_str(),command.data(),nullptr,nullptr,TRUE,CREATE_NO_WINDOW|CREATE_SUSPENDED,
                        nullptr,exe.parent_path().c_str(),&si,&info))
        throw std::runtime_error("推論ランタイムを起動できません。");
    Handle proc(info.hProcess),thread(info.hThread),job(CreateJobObjectW(nullptr,nullptr));
    JOBOBJECT_EXTENDED_LIMIT_INFORMATION limits{};
    limits.BasicLimitInformation.LimitFlags=JOB_OBJECT_LIMIT_KILL_ON_JOB_CLOSE;
    if (!job.h || !SetInformationJobObject(job.h,JobObjectExtendedLimitInformation,&limits,sizeof(limits)) ||
        !AssignProcessToJobObject(job.h,proc.h) || ResumeThread(thread.h)==DWORD(-1)) {
        TerminateProcess(proc.h,1);
        throw std::runtime_error("推論プロセスを管理できません。");
    }
    write.close();
    std::string output;
    auto start=std::chrono::steady_clock::now();
    bool finished=false;
    for (;;) {
        if (cancel || std::chrono::steady_clock::now()-start>std::chrono::minutes(3)) {
            TerminateJobObject(job.h,1);
            WaitForSingleObject(proc.h,3000);
            throw std::runtime_error(cancel?"cancelled":"生成が3分を超えたため終了しました。");
        }
        DWORD avail=0;
        if (PeekNamedPipe(read.h,nullptr,0,nullptr,&avail,nullptr) && avail) {
            char b[4096];
            DWORD n;
            if (!ReadFile(read.h,b,std::min(avail,DWORD(sizeof(b))),&n,nullptr))
                throw std::runtime_error("推論結果の読み取りに失敗しました。");
            output.append(b,n);
            if (output.size()>65536) throw std::runtime_error("model output too long");
            continue;
        }
        // Drain any final bytes produced between the last peek and process exit.
        if (finished) break;
        DWORD wait=WaitForSingleObject(proc.h,25);
        if (wait==WAIT_FAILED) throw std::runtime_error("runtime wait failed");
        finished=(wait==WAIT_OBJECT_0);
    }
    DWORD code=1;
    if (!GetExitCodeProcess(proc.h,&code) || code!=0)
        throw std::runtime_error("推論ランタイムが異常終了しました。終了コード "+std::to_string(code));
    if (cancel) throw std::runtime_error("cancelled");
    return modelItem(extractObject(output),std::move(prompt));
}
}
