#include "Widescreen/attackalerts.h"
#include <windows.h>
#include <stdio.h>
#include <stdarg.h>
#include "proxy.h"
#include "fx.h"
#include "game.h"
#include "Widescreen/hdvideo.h"
bool WidescreenInstall(const char*,const char*);
static char config[MAX_PATH],logPath[MAX_PATH];static WNDPROC previous;
void Log(const char* text,...){if(!*logPath)return;FILE*f=fopen(logPath,"a");if(!f)return;va_list a;va_start(a,text);vfprintf(f,text,a);va_end(a);fputc('\n',f);fclose(f);}
bool PatchWrite(DWORD address,const void* bytes,size_t size){DWORD old,unused;if(!VirtualProtect((void*)address,size,PAGE_EXECUTE_READWRITE,&old))return false;memcpy((void*)address,bytes,size);FlushInstructionCache(GetCurrentProcess(),(void*)address,size);return VirtualProtect((void*)address,size,old,&unused)!=0;}
static LRESULT CALLBACK GraphicsProc(HWND w,UINT m,WPARAM p,LPARAM l){if(AttackAlertsInput(m,p,l))return 0;if(m==WM_KEYDOWN&&p==VK_F7){if(!(l&(1L<<30)))FxOnKeyDown(p);return 0;}if(m==WM_KEYUP&&p==VK_F7)return 0;return CallWindowProcA(previous,w,m,p,l);}
void EnsureGraphicsKeyHandler(){if(previous||!*game::hwndMain)return;SetLastError(0);LONG old=SetWindowLongA(*game::hwndMain,GWL_WNDPROC,(LONG)GraphicsProc);if(old)previous=(WNDPROC)old;}
// Artificial Remaster fix-gdi-palette.wwp (MIT, Jean-Laurent Rouzies).
// GDI's 236-entry palette starts at 10; cnc-ddraw realizes it at 0 and shifts
// the DirectDraw colours. Keep the existing DD palette and discard the one
// stdcall argument instead. Both instruction sequences are checked first.
static bool InstallPaletteCompatibility(){
 const DWORD sites[]={0x414c9d,0x486576};
 const BYTE original[]={0x2e,0xff,0x15,0xd4,0x01,0x62,0x00};
 const BYTE fixed[]={0x83,0xc4,0x04,0x90,0x90,0x90,0x90};
 for(DWORD address:sites)if(memcmp((void*)address,original,sizeof(original))&&memcmp((void*)address,fixed,sizeof(fixed))){Log("palette: unsupported code at %08X; compatibility fix not applied",address);return false;}
 for(DWORD address:sites)if(memcmp((void*)address,fixed,sizeof(fixed))&&!PatchWrite(address,fixed,sizeof(fixed))){Log("palette: cannot patch %08X",address);return false;}
 Log("palette: legacy GDI realization disabled; DirectDraw colours preserved");return true;
}
BOOL WINAPI DllMain(HINSTANCE module,DWORD reason,LPVOID){if(reason!=DLL_PROCESS_ATTACH)return TRUE;DisableThreadLibraryCalls(module);if(!ProxyLoadRealDll())return FALSE;char exe[MAX_PATH];GetModuleFileNameA(nullptr,exe,MAX_PATH);char*name=strrchr(exe,'\\');if(!name||_stricmp(name+1,"WW.EXE"))return TRUE;
const BYTE expected[]={0x53,0x51,0x52,0x56,0x57,0x55};if(memcmp((void*)0x4193d4,expected,6))return TRUE;
char local[MAX_PATH];GetEnvironmentVariableA("LOCALAPPDATA",local,MAX_PATH);strcat_s(local,"\\WarWindTacticalPause");CreateDirectoryA(local,nullptr);snprintf(config,MAX_PATH,"%s\\graphics.ini",local);snprintf(logPath,MAX_PATH,"%s\\graphics.log",local);
*name=0;AttackAlertsInstall();HdVideoInstall(config);InstallPaletteCompatibility();if(!WidescreenInstall(config,exe))FxInstall(config,exe);Log("Yavaun Unbound graphics add-on installed; F7 toggles the pass. Default OFF.");return TRUE;}

#ifdef CMDPAUSE_TEST
extern "C" __declspec(dllexport) void __cdecl CmdPauseTestSetLog(const char* p){lstrcpynA(logPath,p,MAX_PATH);}
#endif
