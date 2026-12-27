#include <windows.h>
#include <stdio.h>
typedef unsigned char U8;typedef unsigned short U16;
static U8*Thing(int id){return (U8*)(0x5044a0+id*124);}
static U16&Word(U8*p,int n){return *(U16*)(p+n);}
#include "BuildingSpeed-Source.h"
static unsigned checks;static void Check(bool ok){++checks;if(!ok){printf("FAIL check %u\n",checks);ExitProcess(1);}}
static int Run(int id,int amount){int result;__asm{mov eax,id
 mov edx,amount
 call BuildingConstructionEntry
 mov result,eax
 }return result;}
int main(){if(VirtualAlloc((void*)0x400000,0x260000,MEM_COMMIT|MEM_RESERVE,PAGE_EXECUTE_READWRITE)!=(void*)0x400000)return 77;
 // Native callee fixture returns received progress; the real assembly wrapper is exercised.
 U8 stub[]={0x89,0xd0,0xc3};memcpy((void*)0x44c028,stub,3);U8*t=Thing(1);t[1]=1;Word(t,2)=1;U8*b=(U8*)0x503f2f;
 for(int type=0;type<24;++type){t[0]=type;*(U16*)(0x4b5e4d+type*24)=100;Word(b,2)=0;Word(b,5)=0;Check(Run(1,2)==8);Word(b,2)=96;Check(Run(1,2)==4);Word(b,2)=40;Word(b,5)=75;Check(Run(1,2)==8);Word(b,2)=97;Check(Run(1,2)==3);}
 Word(b,5)=0;Word(b,2)=40;for(int category=2;category<=8;++category){t[1]=category;Check(Run(1,2)==2);}t[1]=1;t[0]=24;Check(Run(1,2)==2);t[0]=0;Check(Run(1,-2)==-2);Check(Run(0,2)==2);Check(Run(2048,2)==2);Word(t,2)=200;Check(Run(1,2)==2);
 printf("PASS %u checks: four faction building sets, native wrapper, completion clamp, repair and excluded categories.\n",checks);}
