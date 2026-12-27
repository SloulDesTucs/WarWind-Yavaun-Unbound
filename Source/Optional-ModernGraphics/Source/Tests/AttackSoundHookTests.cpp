#include <windows.h>
#include <stdio.h>
#include <initializer_list>
static DWORD soundId,targetPtr,arg,answer;static int calls;
__declspec(naked) void OriginalSound(){__asm{
 mov soundId,eax
 mov targetPtr,ecx
 mov arg,ebx
 inc calls
 mov eax,0x11223344
 ret
}}
static DWORD site;
static void Invoke(){__asm{
 pushad
 mov eax,0x80020092
 mov ecx,0x50451c
 mov ebx,0xffffd8f0
 xor edx,edx
 call site
 mov answer,eax
 popad
}}
int main(){for(DWORD a:{0x410000u,0x450000u,0x4b0000u,0x4c0000u,0x500000u,0x540000u,0x650000u})if(VirtualAlloc((void*)a,65536,0x3000,0x40)!=(void*)a)return 77;
 *(DWORD*)0x4b25a4=0x41fd58;*(DWORD*)0x4c2bf0=640;*(DWORD*)0x4c2bec=480;*(BYTE*)0x4b342c=1;*(BYTE*)(0x50451c+24)=1;*(WORD*)(0x50451c+4)=180;*(WORD*)(0x50451c+6)=180;
 *(BYTE*)0x4111f8=0xe9;*(DWORD*)0x4111f9=(DWORD)OriginalSound-0x4111fd;
 for(DWORD a:{0x45b3e0u,0x45b788u,0x45b8f9u}){*(BYTE*)a=0xe8;*(DWORD*)(a+1)=0x4111f8-a-5;*(BYTE*)(a+5)=0xc3;}
 HMODULE dll=LoadLibraryA("work/attack-alerts/test-dsound.dll");if(!dll)return 2;((void(__cdecl*)())GetProcAddress(dll,"CmdPauseTestAttackInstall"))();
 int checks=0;for(DWORD a:{0x45b3e0u,0x45b788u,0x45b8f9u}){site=a;Invoke();if(soundId!=0x80020092||targetPtr!=0x50451c||arg!=0xffffd8f0||answer!=0x11223344)return 3;checks+=4;}
 int point[2];int latest=((int(__cdecl*)(int*))GetProcAddress(dll,"CmdPauseTestAttackLatest"))(point);if(calls!=3||!latest||point[0]!=180||point[1]!=180)return 4;
 printf("PASS %d native attack sound hook checks (all three classes, arguments and return preserved).\n",checks+4);return 0;}
