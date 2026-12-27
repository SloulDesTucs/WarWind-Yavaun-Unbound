#include <windows.h>
#include <cstdio>
#include <cstring>
#include "VehicleGather-Source.cpp"
static int checks,messages,lastResource;static char lastText[90];
static const char* Name(int r){lastResource=r;return "Object";}
static void Message(const char*s,int ticks){++messages;strncpy(lastText,s,89);if(ticks!=150)ExitProcess(3);}
__declspec(naked) static void NameEntry(){__asm{push eax
 call Name
 add esp,4
 ret}}
__declspec(naked) static void MessageEntry(){__asm{pushad
 push edx
 push eax
 call Message
 add esp,8
 popad
 ret}}
static void Check(bool b,const char*m){++checks;if(!b){printf("FAIL %s\n",m);ExitProcess(1);}}
static void Jump(U32 at,U32 to){*(U8*)at=0xe9;*(U32*)(at+1)=to-at-5;}
static void World(){memset((void*)0x5044a0,0,2048*124);memset((void*)0x4ea7a0,0,255*120);memset((void*)0x4e9800,0,100*40);memset((void*)0x503f28,0,200*7);*(U8*)0x4b342c=1;*(U8*)0x544122=3;messages=0;}
static void Actor(int type,int task=0){U8*t=Thing(1);t[0]=type;t[1]=2;t[24]=1;Word(t,2)=1;Word(Unit(1),0)=1;Word(Unit(1),16)=100;Flags(t)=0x80;Unit(1)[21]=task;}
static void Target(int cat,int type,int hp){U8*t=Thing(2);t[0]=type;t[1]=cat;t[24]=1;Word(t,2)=1;if(cat==1){U8*b=(U8*)(0x503f28+7);Word(b,0)=2;Word(b,2)=hp;}else{Word(Truck(2),0)=2;Truck(2)[21]=hp;}}
static void FakeTransform(){Thing(1)[0]=50;}
__declspec(naked) static void FakeRun(){__asm{pushad
 call FakeTransform
 popad
 pop ebp
 pop edi
 pop esi
 pop ecx
 pop ebx
 mov eax,0x12345678
 ret}}
int main(){SetErrorMode(0x8003);if(VirtualAlloc((void*)0x400000,0x270000,0x3000,PAGE_EXECUTE_READWRITE)!=(void*)0x400000)return 77;FILE*f=fopen("work/shared-native-image.bin","rb");if(!f)return 2;fread((void*)0x400000,1,0x260000,f);fclose(f);Jump(0x41094c,(U32)NameEntry);Jump(0x4183cc,(U32)MessageEntry);CompletionWatch w;
 World();Actor(43,12);Target(1,18,1);Word(Unit(1),2)=2;int max=*(U16*)(0x4b5e4d+18*24);CompletionBefore(1,&w);CompletionAfter(&w);Check(!messages,"unfinished building silent");Word((U8*)(0x503f28+7),2)=max;CompletionAfter(&w);Check(messages==1&&lastResource==0x800001a9+18,"actual building completion uses racial building name");CompletionBefore(1,&w);CompletionAfter(&w);Check(messages==1,"already completed building not repeated");
 World();Actor(43,17);Target(1,18,1);Word(Unit(1),2)=2;CompletionBefore(1,&w);Word((U8*)(0x503f28+7),2)=max;CompletionAfter(&w);Check(!messages,"repair reaching max does not announce construction");
 World();Actor(43,25);*(U32*)(Thing(1)+20)|=0x1000;CompletionBefore(1,&w);CompletionAfter(&w);Check(!messages,"cancel or unfinished training silent");Thing(1)[0]=50;CompletionAfter(&w);Check(messages==1&&lastResource==0x8000015a+50&&strstr(lastText,"training"),"completed transformation announces resulting unit");
 World();Actor(24,70);*(U32*)(Thing(1)+20)|=0x10000;Target(3,0,1);Word(Unit(1),2)=2;max=*(U16*)0x4b4804;CompletionBefore(1,&w);Truck(2)[21]=max;CompletionAfter(&w);Check(messages==1&&lastResource==0x800001c5,"pre-existing vehicle construction announces only when finished");CompletionBefore(1,&w);CompletionAfter(&w);Check(messages==1,"finished vehicle not repeated");
 World();Actor(24,74);*(U32*)(Thing(1)+20)|=0x20000000;CompletionBefore(1,&w);CompletionAfter(&w);Check(!messages,"failed mine placement silent");Thing(3)[1]=5;Thing(3)[0]=0;Thing(3)[24]=1;CompletionAfter(&w);Check(messages==1&&!strcmp(lastText,"Landmine completed."),"successful new mine announces completion");
 World();Actor(24,74);*(U32*)(Thing(1)+20)|=0x20000000;Thing(3)[1]=5;Thing(3)[0]=0;Thing(3)[24]=1;CompletionBefore(1,&w);CompletionAfter(&w);Check(!messages,"existing mine and loaded world not announced");
 World();Actor(43,25);Thing(1)[24]=2;*(U32*)(Thing(1)+20)|=0x1000;CompletionBefore(1,&w);Thing(1)[0]=50;CompletionAfter(&w);Check(!messages,"enemy and ally production do not reveal information");
 World();Actor(43,25);*(U32*)(Thing(1)+20)|=0x1000;Jump(0x4306d5,(U32)FakeRun);int value=Native((U32)CompletionRunEntry,(int)Thing(1),1,0x1357,0x2468);Check(value==0x12345678&&messages==1,"native wrapper preserves return register and records completion after native execution");
 for(int race=0;race<4;++race)for(int type=52;type<=66;++type){World();Actor(type);*(U8*)0x544122=race;Check(CarryEligible(1)==(CarryHeroRace(type)==race),"all racial and scenario heroes filtered for each clan");}
 World();Actor(59);Check(CarryEligible(1),"Shama racial hero eligible");Flags(Thing(1))=4;Check(!CarryEligible(1),"unhired visitors excluded");Flags(Thing(1))=0x80;Thing(1)[24]=2;Check(!CarryEligible(1),"foreign owner excluded");Thing(1)[24]=1;Unit(1)[21]=2;Check(!CarryEligible(1),"dead hero excluded");
 World();Actor(59);*(int*)0x4b6f14=0;*(int*)0x4b6f60=3;CarryCycle(1);Check(*(int*)0x4b6f14==1&&*(int*)0x4b6f60==3,"hero selectable without changing campaign quota");Native((U32)CarryCycleEntry,-1);Check(*(int*)0x4b6f14==1,"reverse cycling terminates when only eligible hero exists");
 World();Actor(59);Thing(3)[0]=58;Thing(3)[1]=2;Thing(3)[24]=1;Word(Thing(3),2)=3;Word(Unit(3),0)=3;Word(Unit(3),16)=100;Flags(Thing(3))=0x80;*(int*)0x4b6f14=1;Native((U32)CarryCycleEntry,1);Check(*(int*)0x4b6f14==3,"next moves to another eligible hero");Native((U32)CarryCycleEntry,2047);Check(*(int*)0x4b6f14==1,"native 2047 previous increment moves backwards");Native((U32)CarryCycleEntry,2047);Check(*(int*)0x4b6f14==3,"previous wraps around to the last eligible unit");Native((U32)CarryCycleEntry,1);Check(*(int*)0x4b6f14==1,"next wraps around to the first eligible unit");
 World();Actor(59);memset((void*)0x4b6f20,0,64);memset((void*)0x5e14e0,0,960);memset((void*)0x5e18a0,0,992);*(int*)0x4b6f14=1;*(int*)0x4b6f18=-1;Jump(0x4699d4,(U32)CarryCycleEntry);Native(0x469aa8);Check(*(int*)0x4b6f20==1&&*(U8*)0x5e18a0==59&&*(U16*)0x5e14f0==100,"real native Hall transfer stores racial hero and its unit state");
 printf("PASS %d completion, cancellation, ownership, native wrapper and racial hero carryover checks.\n",checks);return 0;}
