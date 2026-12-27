#include "HallHeroArt-Data.h"
#include "BoncaSpellArt-Data.h"
static const U8 hallHeroRaces[15]={0,0,0,2,2,2,3,3,3,1,1,1,1,2,0};
static const char* HallHeroResource(U32 key){if(key==0x800400f0u)return (const char*)HallHeroArt;if(key==0x800100cau)return (const char*)BoncaSpellArt;return 0;}
// The native Hall picks ordinary role thumbnails from frames 8..11. Hero role
// 12 otherwise selects frame 0 (the entire briefing background). Give heroes
// their own compact portraits and retain the native upgrades/spells overlays.
extern "C" __declspec(naked) void HallPortraitEntry(){__asm{
 pushfd
 cmp eax,52
 jb ordinaryPortrait
 cmp eax,66
 ja ordinaryPortrait
 sub eax,52
 mov edx,eax
 movzx esi,byte ptr [hallHeroRaces+edx]
 mov eax,0xf0
 popfd
 ret
 ordinaryPortrait:
 popfd
 push 0x46a578
 ret
}}

// The sprite cache reads resource flags through a second raw archive lookup.
// Keep that lookup consistent with the virtual resource getter.
extern "C" __declspec(naked) void HallRawResourceEntry(){__asm{
 cmp eax,17
 jne checkHeroArt
 cmp ebx,0xca
 jne nativeRawResource
 lea eax,BoncaSpellArt
 ret
 checkHeroArt:
 cmp eax,20
 jne nativeRawResource
 cmp ebx,0xf0
 jne nativeRawResource
 lea eax,HallHeroArt
 ret
 nativeRawResource:
 mov eax,dword ptr [eax*4+0x4c2a00]
 add eax,dword ptr [edx+ebx*4]
 ret
}}
