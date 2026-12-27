#include <windows.h>
#include <stdio.h>
#include <string.h>
typedef unsigned U32;static int checks;static void Check(bool ok,const char*s){++checks;if(!ok){printf("FAIL %s\n",s);ExitProcess(1);}}
static LONG WINAPI Crash(EXCEPTION_POINTERS*p){printf("CRASH eip=%lx address=%lx checks=%d\n",p->ContextRecord->Eip,(unsigned long)p->ExceptionRecord->ExceptionInformation[1],checks);fflush(stdout);ExitProcess(1);return 0;}
static unsigned Load(const char*name,void*where){FILE*f=fopen(name,"rb");if(!f)ExitProcess(2);fseek(f,0,SEEK_END);unsigned n=ftell(f);rewind(f);fread(where,1,n,f);fclose(f);return n;}
__declspec(naked) static void Input(int key,U32 flags){__asm{pushad
 mov eax,0x100
 mov edx,[esp+36]
 mov ebx,[esp+40]
 mov esi,0x650004
 call esi
 popad
 ret
}}
__declspec(naked) static void Frame(){__asm{pushad
 mov eax,0x650056
 call eax
 popad
 ret
}}
int main(){AddVectoredExceptionHandler(1,Crash);if(VirtualAlloc((void*)0x400000,0x260000,0x3000,PAGE_EXECUTE_READWRITE)!=(void*)0x400000)return 77;if(VirtualAlloc((void*)0x22000000,0x1000000,0x3000,PAGE_EXECUTE_READWRITE)!=(void*)0x22000000)return 77;Load("work/shared-native-image.bin",(void*)0x400000);unsigned size=Load("work/load-crash/image.bin",(void*)0x22000000);Load("work/load-crash/fixed.bin",(void*)0x650000);Load("work/load-crash/eligibility.bin",(void*)0x65c100);FILE*f=fopen("work/load-crash/installed.bin","rb");if(!f)return 2;for(int i=0;i<3;i++){U32 site;unsigned char jump[5];fread(&site,4,1,f);fread(jump,1,5,f);memcpy((void*)site,jump,5);U32 target=site+5+*(int*)(jump+1);Check(target>=0x22000000&&target<0x22000000+size,"installed jump lands in allocated image");}U32 controlAddress;fread(&controlAddress,4,1,f);fclose(f);U32*control=(U32*)controlAddress;Check(control[0]==0x4c525757&&control[1]==4,"exact exported launcher image has expected replay ABI");
 *(void**)0x620564=(void*)GetModuleHandleA;*(void**)0x620568=(void*)GetProcAddress;
 // Return only at untouched native continuations, after executing real installed hooks.
 unsigned char inputReturn[]={0xc7,5,0,0xff,0x65,0,3,0,0,0,0x5d,0x5f,0x5e,0x59,0xc3};memcpy((void*)0x41fd5e,inputReturn,sizeof(inputReturn));unsigned char frameReturn[]={0xc7,5,0,0xff,0x65,0,1,0,0,0,0xc3};memcpy((void*)0x41a64b,frameReturn,sizeof(frameReturn));frameReturn[6]=2;memcpy((void*)0x41a8a8,frameReturn,sizeof(frameReturn));
 *(U32*)0x4b66ec=1;*(U32*)0x612550=1;*(unsigned char*)0x5440da=0;*(unsigned char*)0x650000=0;control[2]=0;
 Input('1',0);Check(*(U32*)0x65ff00==3,"ordinary input crosses fixed jump and preserves native continuation");Input('1',0x40000000);Check(*(U32*)0x65ff00==3,"repeat input crosses fixed jump safely");Input(32,0);Check(*(unsigned char*)0x650000==1,"space reaches installed pause-toggle hook");Input(32,0x40000000);Check(*(unsigned char*)0x650000==1,"held space does not repeatedly toggle pause");Input(32,0);Check(*(unsigned char*)0x650000==0,"space resumes through installed hook");
 Frame();Check(*(U32*)0x65ff00==1,"unpaused mission enters original running branch");*(unsigned char*)0x650000=1;Frame();Check(*(U32*)0x65ff00==2,"paused mission enters original frozen branch");*(U32*)0x612550=2;Frame();Check(*(U32*)0x65ff00==1,"network session remains excluded from tactical pause");*(U32*)0x4b66ec=0;Frame();Check(*(U32*)0x65ff00==2,"campaign mission safely uses installed pause guard");
 *(U32*)0x4b66ec=1;*(U32*)0x612550=1;*(U32*)0x542530=16;memset((void*)0x5044a0,0,2048*124);control[13]=16;control[2]=9;Frame();Check(control[2]==5&&control[15]==16&&*(unsigned char*)0x650000==1,"Stop completes through actual installed guard without resuming");
 printf("PASS %d exact-installed-image jump/input/pause/campaign/network/Stop execution checks. Native continuations are fixture returns, not a full game launch.\n",checks);
}
