#include <windows.h>
#include <stdio.h>
#include <string.h>
#include <initializer_list>
typedef unsigned char U8;typedef unsigned U32;
#include "SetupLocalPlayer-Source.h"
static int checks;static void Check(bool ok,const char*m){++checks;if(!ok){printf("FAIL %s\n",m);ExitProcess(1);}}
int main(){if(VirtualAlloc((void*)0x600000,0x30000,0x3000,PAGE_READWRITE)!=(void*)0x600000)return 77;
 for(U32 local: {0u,1u,42u,0x12345678u}){*(U32*)0x612550=1;*(U32*)0x612565=local;setupDefaultLocalPending=true;strcpy((char*)0x612510,"AnotherNickname");for(int i=0;i<8;++i){*(U8*)(0x6127c5+i*42)=i<6?3:0;*(U32*)(0x61a15a+i*14)=i==3?local:i<6?0xfd:0xff;}
 Check(SetupDefaultLocalPlayer(),"local player default applied");Check(*(U32*)0x61a15a==local,"player one uses this session participant id");Check(*(U32*)(0x61a15a+3*14)==0xfd,"existing local assignment moved without duplicate");Check(!strcmp((char*)0x612510,"AnotherNickname"),"nickname untouched");Check(*(U32*)(0x61a15a+7*14)==0xff,"unsupported slot remains closed");*(U32*)0x61a15a=0xfd;*(U32*)(0x61a15a+2*14)=local;Check(!SetupDefaultLocalPlayer()&&*(U32*)0x61a15a==0xfd,"subsequent refresh preserves manual player selection");}
 setupDefaultLocalPending=true;*(U32*)0x612550=2;Check(!SetupDefaultLocalPlayer()&&setupDefaultLocalPending,"network setup untouched");*(U32*)0x612550=1;*(U8*)0x6127c5=0;Check(!SetupDefaultLocalPlayer()&&setupDefaultLocalPending,"wait for supported player one slot");*(U8*)0x6127c5=3;*(U32*)0x612565=0xfd;Check(!SetupDefaultLocalPlayer(),"reserved AI id cannot become user");
 printf("PASS %d local-player default checks.\n",checks);
}
