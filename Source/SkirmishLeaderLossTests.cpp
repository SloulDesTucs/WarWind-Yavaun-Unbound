#include <windows.h>
#include <stdio.h>
#include <stdint.h>
#include <string.h>
static bool enabled=true;static int goalMode;static unsigned players=3;static int checks;
static bool GoalRunning(){return enabled&&*(unsigned*)0x4b66ec==1&&*(unsigned*)0x612550==1;}
static bool GoalParticipant(int p){return p>=1&&p<=8&&(players&(1u<<(p-1)));}
#include "SkirmishLeaderLoss-Source.h"
static void Check(bool ok,const char*what){++checks;if(!ok){printf("FAIL %s\n",what);ExitProcess(1);}}
static void World(int local=1){memset((void*)0x544192,0,8*257);*(unsigned*)0x4b66ec=1;*(unsigned*)0x612550=1;*(BYTE*)0x4b342c=(BYTE)local;*(unsigned*)0x65ff00=0;*(unsigned*)0x65ff04=0;enabled=true;goalMode=0;players=255;*(WORD*)(0x544192+(local-1)*257)=17;}
__declspec(naked) static void Death(int id){__asm{pushad
 mov esi,[esp+36]
 mov edi,esi
 mov eax,0x42c185
 call eax
 popad
 ret
}}
static LONG WINAPI Crash(EXCEPTION_POINTERS*p){printf("CRASH eip=%lx address=%lx checks=%d\n",p->ContextRecord->Eip,(unsigned long)p->ExceptionRecord->ExceptionInformation[1],checks);fflush(stdout);ExitProcess(1);return 0;}
int main(){AddVectoredExceptionHandler(1,Crash);if(VirtualAlloc((void*)0x400000,0x260000,0x3000,PAGE_EXECUTE_READWRITE)!=(void*)0x400000)return 77;
 FILE*f=fopen("work/shared-native-image.bin","rb");if(!f)return 1;fread((void*)0x400000,1,0xa0000,f);fclose(f);
 // Stop at the end of the real leader-reference cleanup loop, before unrelated campaign scripts.
 *(BYTE*)0x42c1e6=0xc3;BYTE findReplacement[]={0x31,0xc9,0xc3};memcpy((void*)0x4270d0,findReplacement,3);
 // Substitute only dispatch: log EDX/player and call count, keep the native ret 4 contract.
 BYTE dispatch[]={0x89,0x15,0x04,0xff,0x65,0,0xff,0x05,0,0xff,0x65,0,0xc2,4,0};memcpy((void*)0x48a684,dispatch,sizeof(dispatch));
 World();Death(17);Check(*(unsigned*)0x65ff00==1&&*(unsigned*)0x65ff04==1,"reproduces native immediate local defeat on leader death");Check(*(WORD*)0x544192==0,"native commander cleanup ran");
 Check(!memcmp((void*)0x42c1da,"\xe8\xa5\xe4\x05\x00",5),"hook matches exact original defeat call");
 *(BYTE*)0x42c1da=0xe8;*(int*)0x42c1db=(intptr_t)&GoalLeaderLossEntry-0x42c1df;
 for(int p=1;p<=8;++p){World(p);Death(17);Check(*(unsigned*)0x65ff00==0,"Annihilation leader death cannot dispatch defeat");Check(*(WORD*)(0x544192+(p-1)*257)==0,"leader cleanup preserved for every player slot");}
 World();goalMode=1;Death(17);Check(*(unsigned*)0x65ff00==1,"Assassinate retains native leader-loss handling");
 World();enabled=false;Death(17);Check(*(unsigned*)0x65ff00==1,"legacy/authored objective remains native");
 World();players=2;Death(17);Check(*(unsigned*)0x65ff00==1,"nonparticipant remains native");
 World();*(unsigned*)0x612550=2;Death(17);Check(*(unsigned*)0x65ff00==1,"network mode remains native");
 World();*(unsigned*)0x4b66ec=0;Check(!GoalIgnoreLeaderLoss(1),"campaign does not suppress leader defeat");
 World();Check(!GoalIgnoreLeaderLoss(0)&&!GoalIgnoreLeaderLoss(9),"invalid players excluded");
 World();Death(18);Check(*(unsigned*)0x65ff00==0&&*(WORD*)0x544192==17,"ordinary unit death leaves commander unchanged");
 printf("PASS %d checks, including executing the original native leader-death cleanup loop before and after the hook. Defeat dispatch is logged by a fixture substitute.\n",checks);
}

