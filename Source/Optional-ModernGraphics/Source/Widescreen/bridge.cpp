#include "compat.h"

#include <windows.h>
#include <stdio.h>
#include "game.h"
#include "../hook.h"
#include "hires.h"
#include "hud.h"
#include "input.h"
#include "saveload.h"
#include "fx.h"
#include "patch.h"
#include "log.h"
#include "launchercompat.h"
bool WidescreenInstall(const char* ini,const char* root){
 if(!GetPrivateProfileIntA("Video","HiRes",0,ini)||!LauncherPresent())return false;
 char patches[MAX_PATH];snprintf(patches,sizeof(patches),"%s\\CmdPauseGraphics",root);
 HiresInstall(ini,patches);if(!HiresEnabled()){Log("widescreen: unsupported game code; classic display retained");return false;}
 HudInstall(ini);SaveLoadInstall(ini);InputInstall(ini);WideFxInstall(ini,root);
 // Widescreen uses its canvas-aware in-game picker. Restore calls to the game's
 // wrappers, now intercepted by SaveLoadInstall; retain Yavaun Unbound's no-desktop patches.
 const DWORD sites[]={0x44466f,0x44473f,0x44480f,0x4448df};
 const BYTE calls[][5]={{0xe8,0x98,0xc4,0x05,0},{0xe8,0xc8,0xc3,0x05,0},{0xe8,0xf2,0xc2,0x05,0},{0xe8,0x22,0xc2,0x05,0}};
 for(int i=0;i<4;++i)PatchWrite(sites[i],calls[i],5);
 // The existing HP overlay is queued in canvas coordinates. Expand only its
 // clipping bounds; the compositor clips the visible map before drawing the HUD.
 BYTE* hp=(BYTE*)0x65a100;
 const BYTE oldX[]={0x3d,0xed,0x01,0,0},newX[]={0x3d,0x77,0x05,0,0};
 const BYTE oldY[]={0x81,0xfa,0xc1,0x01,0,0},newY[]={0x81,0xfa,0xdc,0x02,0,0};
 for(int i=0;i<=0x115-6;++i){if(!memcmp(hp+i,oldX,5))PatchWrite((DWORD)(hp+i),newX,5);if(!memcmp(hp+i,oldY,6))PatchWrite((DWORD)(hp+i),newY,6);}
 *(DWORD*)0x65c000=0x57494445; // WIDE: launcher overlay geometry indicator.
 Log("widescreen: Yavaun Unbound integration active, 1280x720 gameplay / 960x540 menus");return true;
}
#ifdef CMDPAUSE_TEST
extern "C" __declspec(dllexport) int __cdecl CmdPauseTestInstall(const char* ini,const char* root){return WidescreenInstall(ini,root);}
#endif
