#pragma once
#include <windows.h>
namespace game{
inline void** const lpPrimary=(void**)0x4c2c04;inline void** const lpBackBuffer=(void**)0x4c2b30;
inline int* const screenWidth=(int*)0x4c2bf0;inline int* const screenHeight=(int*)0x4c2bec;
inline HWND* const hwndMain=(HWND*)0x4c2c20;inline DWORD* const currentScreenHandler=(DWORD*)0x4b25a4;
inline BYTE* const smallStartX=(BYTE*)0x5440e5;inline BYTE* const smallStartY=(BYTE*)0x5440e4;
inline short* const mouseX=(short*)0x4c2c25;inline short* const mouseY=(short*)0x4c2c27;
inline WORD* const modalDialog=(WORD*)0x4b2648;inline WORD* const endScreen=(WORD*)0x4b26ca;inline BYTE* const videoPlaying=(BYTE*)0x4c2d57;
// Yavaun Unbound's native save/load protocol lives in its fixed private allocation.
// This DLL also works without the launcher, so query before dereferencing it.
inline bool CmdPauseSaveLoadActive(){
 MEMORY_BASIC_INFORMATION info={};
 if(!VirtualQuery((void*)0x652000,&info,sizeof(info))||info.State!=MEM_COMMIT||info.AllocationBase!=(void*)0x650000||(info.Protect&(PAGE_GUARD|PAGE_NOACCESS)))return false;
 return *(volatile DWORD*)0x652000!=0;
}
constexpr DWORD fnInGameScreenHandler=0x41fd58,fnRedrawMapSurface=0x41913c;
}
