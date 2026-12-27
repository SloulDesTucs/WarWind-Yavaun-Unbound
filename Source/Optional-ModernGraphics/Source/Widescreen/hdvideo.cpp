// Video playback adapted from WarWind Artificial Remaster.
// Copyright (c) 2026 Jean-Laurent Rouzies, MIT license; see LICENSE-ArtificialRemaster.txt.
#define _WIN32_WINNT 0x0602
#include "compat.h"
#include "game.h"
#include "../hook.h"
#include "log.h"
#include "hdvideo.h"

#include <windows.h>
#include <mfapi.h>
#include <mfmediaengine.h>

#include <stdio.h>
#include <string.h>
#include <string>





namespace
{
static HWND gTestWindow;
static DWORD gTestDuration;
static bool gTestSuccess,gCancelWindow;
static char gVideoRoot[MAX_PATH];
constexpr DWORD kPlayVideoResume = 0x411D3D;  // after the 5 single-byte pushes we displace
const BYTE kPlayVideoOrig[] = { 0x53, 0x51, 0x56, 0x57, 0x55 };  // push ebx/ecx/esi/edi/ebp
const char kWindowClass[] = "WarWindHDVideo";

class EngineEvents : public IMFMediaEngineNotify
{
public:
    explicit EngineEvents(HANDLE done) : done_(done) {}

    STDMETHODIMP QueryInterface(REFIID riid, void** out) override
    {
        if (riid == __uuidof(IUnknown) || riid == __uuidof(IMFMediaEngineNotify))
        {
            *out = static_cast<IMFMediaEngineNotify*>(this);
            AddRef();
            return S_OK;
        }
        *out = nullptr;
        return E_NOINTERFACE;
    }
    STDMETHODIMP_(ULONG) AddRef() override { return InterlockedIncrement(&refs_); }
    STDMETHODIMP_(ULONG) Release() override
    {
        ULONG n = InterlockedDecrement(&refs_);
        if (!n)
            delete this;
        return n;
    }
    STDMETHODIMP EventNotify(DWORD event, DWORD_PTR param1, DWORD) override
    {
        if (event == MF_MEDIA_ENGINE_EVENT_ENDED)
            SetEvent(done_);
        else if (event == MF_MEDIA_ENGINE_EVENT_ERROR)
        {
            InterlockedExchange(&failed_,1);
            Log("video: media engine error %u", (unsigned)param1);
            SetEvent(done_);
        }
        return S_OK;
    }

private:
    LONG refs_ = 1;
    HANDLE done_;
public:
    volatile LONG failed_=0;
};

bool FileExists(const char* path)
{
    DWORD a = GetFileAttributesA(path);
    return a != INVALID_FILE_ATTRIBUTES && !(a & FILE_ATTRIBUTE_DIRECTORY);
}

// The game passes "VIDS\TH\TH1CH.AVI" relative to its Data folder (it prepends "DATA\" itself).
// Resolves to the matching MP4 in this package's Videos folder, or uses the original player.
bool ResolveHdPath(const char* gamePath, char* out, size_t outSize)
{
    if(!gamePath || strlen(gamePath)>=MAX_PATH)return false;
    char input[MAX_PATH];strcpy(input,gamePath);
    for(char* p=input;*p;++p)if(*p=='/')*p='\\';
    char* name=strrchr(input,'\\');if(!name)return false;*name++=0;
    char* group=strrchr(input,'\\');group=group?group+1:input;
    if(_stricmp(group,"OPEN") && _stricmp(group,"EA") && _stricmp(group,"OB") && _stricmp(group,"SH") && _stricmp(group,"TH"))return false;
    char* dot=strrchr(name,'.');if(!dot || _stricmp(dot,".AVI"))return false;*dot=0;
    if(!*name)return false;
    for(const char* p=name;*p;++p)if(!((*p>='A'&&*p<='Z')||(*p>='a'&&*p<='z')||(*p>='0'&&*p<='9')||*p=='_'))return false;
    if(!*gVideoRoot)return false;
    int n=snprintf(out,outSize,"%s\\%s\\%s.mp4",gVideoRoot,group,name);
    if(n<0||(size_t)n>=outSize)return false;
    return FileExists(out);
}

LRESULT CALLBACK VideoWndProc(HWND hwnd, UINT msg, WPARAM wp, LPARAM lp)
{
    if (msg == WM_CLOSE) { gCancelWindow=true; return 0; }
    if (msg == WM_SETCURSOR)
    {
        SetCursor(nullptr);
        return TRUE;
    }
    return DefWindowProcA(hwnd, msg, wp, lp);
}

HWND CreateVideoWindow()
{
    static bool registered = false;
    if (!registered)
    {
        WNDCLASSA wc = {};
        wc.lpfnWndProc = VideoWndProc;
        wc.hInstance = GetModuleHandleA(nullptr);
        wc.hbrBackground = (HBRUSH)GetStockObject(BLACK_BRUSH);
        wc.lpszClassName = kWindowClass;
        registered = RegisterClassA(&wc) != 0;
    }
    // cnc-ddraw fakes GetClientRect/MapWindowPoints to report the game's own resolution;
    // GetWindowInfo is not hooked and gives the real client area in screen coordinates.
    HWND owner = gTestWindow ? gTestWindow : *game::hwndMain;
    WINDOWINFO wi = { sizeof(wi) };
    if(!owner||!GetWindowInfo(owner, &wi))return nullptr;
    const RECT& rc = wi.rcClient;
    return CreateWindowExA(WS_EX_NOACTIVATE, kWindowClass, "", WS_POPUP | WS_VISIBLE, rc.left, rc.top,
                           rc.right - rc.left, rc.bottom - rc.top, owner, nullptr, GetModuleHandleA(nullptr), nullptr);
}

bool IsSkipKey(WPARAM vk)
{
    return vk == VK_ESCAPE || vk == VK_SPACE || vk == VK_RETURN;
}

// Skip on a key or click message delivered to this thread (the game window and the
// video window both belong to it), plus a foreground poll for the physical keys.
bool SkipRequested(const MSG& m, HWND videoWindow)
{
    if ((m.message == WM_KEYDOWN && IsSkipKey(m.wParam)) || m.message == WM_LBUTTONDOWN)
        return true;
    HWND fg = GetForegroundWindow();
    if (fg != videoWindow && fg != (gTestWindow ? gTestWindow : *game::hwndMain))
        return false;
    const int keys[] = { VK_ESCAPE, VK_SPACE, VK_RETURN, VK_LBUTTON };
    for (int vk : keys)
        if (GetAsyncKeyState(vk) & 1)
            return true;
    return false;
}

void DrainInput()
{
    MSG m;
    while (PeekMessageA(&m, nullptr, WM_KEYFIRST, WM_KEYLAST, PM_REMOVE)) {}
    while (PeekMessageA(&m, nullptr, WM_MOUSEFIRST, WM_MOUSELAST, PM_REMOVE)) {}
}

bool PlayFile(const char* path)
{
    gCancelWindow=false; gTestSuccess=false;
    HRESULT coInit = CoInitializeEx(nullptr, COINIT_APARTMENTTHREADED);
    // Use the installed Windows media platform; its absence leaves native AVIs usable.
    HMODULE media=LoadLibraryExW(L"mfplat.dll",nullptr,LOAD_LIBRARY_SEARCH_SYSTEM32);
    typedef HRESULT(WINAPI*StartFn)(ULONG,DWORD);typedef HRESULT(WINAPI*StopFn)();typedef HRESULT(WINAPI*AttrsFn)(IMFAttributes**,UINT32);
    auto start=media?(StartFn)GetProcAddress(media,"MFStartup"):nullptr;
    auto stop=media?(StopFn)GetProcAddress(media,"MFShutdown"):nullptr;
    auto attributes=media?(AttrsFn)GetProcAddress(media,"MFCreateAttributes"):nullptr;
    if(!start||!stop||!attributes){if(media)FreeLibrary(media);if(SUCCEEDED(coInit))CoUninitialize();return false;}
    HRESULT mf = start(MF_VERSION,MFSTARTUP_FULL);
    if (FAILED(mf)) {FreeLibrary(media); if (SUCCEEDED(coInit)) CoUninitialize(); return false; }
    HANDLE done = CreateEventA(nullptr, TRUE, FALSE, nullptr);
    HWND window = CreateVideoWindow();
    if (!done || !window) { if(window)DestroyWindow(window); if(done)CloseHandle(done); stop();FreeLibrary(media); if(SUCCEEDED(coInit))CoUninitialize(); return false; }

    IMFMediaEngineClassFactory* factory = nullptr;
    IMFAttributes* attrs = nullptr;
    IMFMediaEngine* engine = nullptr;
    auto* events = new EngineEvents(done);
    bool played = false;

    HRESULT hr = CoCreateInstance(CLSID_MFMediaEngineClassFactory, nullptr, CLSCTX_INPROC_SERVER, IID_PPV_ARGS(&factory));
    if (SUCCEEDED(hr))
        hr = attributes(&attrs, 2);
    if (SUCCEEDED(hr))
        hr = attrs->SetUnknown(MF_MEDIA_ENGINE_CALLBACK, events);
    if (SUCCEEDED(hr))
        hr = attrs->SetUINT64(MF_MEDIA_ENGINE_PLAYBACK_HWND, (UINT64)(UINT_PTR)window);
    if (SUCCEEDED(hr))
        hr = factory->CreateInstance(0, attrs, &engine);
    if (SUCCEEDED(hr))
    {
        wchar_t wide[MAX_PATH];
        MultiByteToWideChar(CP_ACP, 0, path, -1, wide, MAX_PATH);
        BSTR url = SysAllocString(wide);
        hr = engine->SetSource(url);
        SysFreeString(url);
    }
    if (SUCCEEDED(hr))
        hr = engine->Play();

    if (SUCCEEDED(hr))
    {
        played = false;
        if(!gTestWindow)*game::videoPlaying = 1;
        const DWORD started = GetTickCount();
        const char* outcome = "ended";
        GetAsyncKeyState(VK_ESCAPE); GetAsyncKeyState(VK_SPACE); GetAsyncKeyState(VK_RETURN); GetAsyncKeyState(VK_LBUTTON);
        bool skip = false;
        DWORD lastProgress = started; double lastTime = -1;
        bool hasFrames = false;
        while (!skip && MsgWaitForMultipleObjects(1, &done, FALSE, 15, QS_ALLINPUT) != WAIT_OBJECT_0)
        {
            DWORD now = GetTickCount(); double position = engine->GetCurrentTime();
            if (position > lastTime + 0.01) { lastTime = position; lastProgress = now; }
            if (!hasFrames && engine->GetReadyState() >= MF_MEDIA_ENGINE_READY_HAVE_CURRENT_DATA) { hasFrames = true; Log("video: first data ready"); }
            if (now-started > 180000 || (!hasFrames && now-started > 10000) || (hasFrames && now-lastProgress > 10000)) { outcome = "timeout"; break; }
            if(hasFrames && position > 0.1){gTestSuccess=true;played=true;}
            if (gTestDuration && now-started > gTestDuration) { outcome = "test completed"; break; }
            MSG m = {};
            while (!skip && PeekMessageA(&m, nullptr, 0, 0, PM_REMOVE))
            {
                skip = SkipRequested(m, window);
                if (m.message >= WM_KEYFIRST && m.message <= WM_KEYLAST)
                    continue;  // the game must not see keys pressed during the cinematic
                if (m.message >= WM_MOUSEFIRST && m.message <= WM_MOUSELAST)
                    continue;
                TranslateMessage(&m);
                DispatchMessageA(&m);
            }
            skip = skip || gCancelWindow || SkipRequested(MSG{}, window);
        }
        if (skip)
            outcome = "skipped";
        if(!events->failed_&&(skip||engine->IsEnded()))played=true;
        DrainInput();
        if(!gTestWindow)*game::videoPlaying = 0;
        Log("video: %s after %u ms", outcome, GetTickCount() - started);
    }
    else
        Log("video: cannot play %s (hr=%08X), using original player", path, hr);

    if (engine)
    {
        engine->Shutdown();
        engine->Release();
    }
    if (attrs)
        attrs->Release();
    if (factory)
        factory->Release();
    events->Release();
    DestroyWindow(window);
    CloseHandle(done);
    stop();FreeLibrary(media);
    if (SUCCEEDED(coInit))
        CoUninitialize();
    return played;
}

void ClearScreen()
{
    DWORD w = *game::screenWidth, h = *game::screenHeight, fill = game::fnFillRect, flip = game::fnFlip;
    __asm
    {
        push 0
        xor eax, eax
        xor edx, edx
        mov ebx, w
        mov ecx, h
        call fill
        call flip
    }
}

// Mirrors the bookkeeping the original PlayVideo does around playback so the
// callers' resume logic finds the state it expects.
void EnterVideoState()
{
    if (*game::displaySuspend == 1 && *game::displayFlag4C2BF4 == 0)
        WatcomCall(game::fnSuspendDisplay, (DWORD)*game::lpPrimary, *game::displayFlag4C2DAE ^ 1);
    --*game::displaySuspend;
}

void LeaveVideoState()
{
    ClearScreen();
    ClearScreen();
    *game::videoPlaying = 0;
}

bool __cdecl PlayVideoHD(const char* path, DWORD)
{
    char hd[MAX_PATH];
    if (!ResolveHdPath(path, hd, sizeof(hd)))
    {
        Log("video: %s: no HD version, original player", path);
        return false;
    }
    Log("video: %s -> %s", path, hd);
    EnterVideoState();
    if (!PlayFile(hd))
    {
        ++*game::displaySuspend;
        return false;
    }
    LeaveVideoState();
    return true;
}

// Replaces PlayVideo's first 5 bytes. Watcom callers expect every register except eax preserved.
__declspec(naked) void PlayVideoThunk()
{
    __asm
    {
        pushad
        push edx
        push eax
        call PlayVideoHD
        add esp, 8
        test al, al
        jz fallback
        popad
        ret
    fallback:
        popad
    original:
        push ebx
        push ecx
        push esi
        push edi
        push ebp
        push kPlayVideoResume
        ret
    }
}
}  // namespace

void HdVideoInstall(const char* iniPath){
 if(!GetPrivateProfileIntA("Cutscenes","HDVideos",1,iniPath))return;
 DWORD n=GetEnvironmentVariableA("CMDPAUSE_HD_VIDEO_ROOT",gVideoRoot,MAX_PATH);
 if(!n||n>=MAX_PATH){*gVideoRoot=0;Log("video: no HD media root; original player retained");return;}
 if(!FileExists((std::string(gVideoRoot)+"\\OPEN\\WWOPEN.mp4").c_str())){Log("video: media root unavailable; original player retained");return;}
 if(!HookVerify(game::fnPlayVideo,kPlayVideoOrig,sizeof(kPlayVideoOrig),"HD cinematic entry"))return;
 if(HookJump(game::fnPlayVideo,PlayVideoThunk,sizeof(kPlayVideoOrig)))Log("video: experimental HD playback installed through display add-on");
}
#ifdef CMDPAUSE_TEST
extern "C" __declspec(dllexport) int __cdecl CmdPauseTestHdPath(const char* root,const char* path,char*out,unsigned size){lstrcpynA(gVideoRoot,root,MAX_PATH);return ResolveHdPath(path,out,size);}
extern "C" __declspec(dllexport) int __cdecl CmdPauseTestHdPlayer(const char* path,unsigned ms){
 gTestWindow=CreateWindowExA(0,"STATIC","Yavaun Unbound HD playback test",WS_OVERLAPPEDWINDOW|WS_VISIBLE,80,80,800,640,nullptr,nullptr,GetModuleHandleA(nullptr),nullptr);
 if(!gTestWindow)return 0;gTestDuration=ms;bool result=PlayFile(path);DestroyWindow(gTestWindow);gTestWindow=nullptr;gTestDuration=0;return result&&gTestSuccess;
}
#endif
