#include <windows.h>
#include <stdio.h>
#include <string.h>
typedef unsigned char U8;typedef unsigned short U16;typedef unsigned U32;
static U8*Thing(int id){return (U8*)(0x5044a0+id*124);}static U16&Word(U8*p,int n){return *(U16*)(p+n);}static U8*Unit(int id){return (U8*)(0x4ea7a0+Word(Thing(id),2)*120);}static U32&Flags(U8*p){return *(U32*)(p+16);}
static int Native(U32,int=0,int=0,int=0,int=0);
static const int BoncaSpellIconFrameA=222,BoncaSpellIconFrameB=223;
#include "BoncaTame-Source.h"
#define INSIGHT_FIXTURE
#include "Insight-Source.h"
static int targetAt=2,conversionCalls,conversionCaster;static bool conversionSetup;
static int Native(U32 fn,int a,int d,int b,int c){if(fn==0x423e58)return targetAt;if(fn==0x453ea8){conversionCalls++;conversionCaster=a;conversionSetup=Unit(a)[18]==100&&*(U8*)0x4b6532==20&&boncaGuaranteedChance;return 1;}return 0;}
static int checks;static void Check(bool ok,const char*n){++checks;if(!ok){printf("FAIL %s\n",n);ExitProcess(1);}}
static void Actor(int id,int type,int owner,int learned=0){U8*t=Thing(id);memset(t,0,124);t[0]=type;t[1]=2;t[24]=owner;Word(t,2)=id;Flags(t)=0x80;memset(Unit(id),0,120);Word(Unit(id),0)=id;Word(Unit(id),16)=90;Unit(id)[18]=20;Unit(id)[39]=learned;}
static void World(){memset((void*)0x5044a0,0,2048*124);memset((void*)0x4ea7a0,0,255*120);memset((void*)0x5440f8,0,8*257);*(U8*)0x544122=3;*(U32*)0x4b264c=0;*(U8*)0x4b6532=20;*(U8*)0x4b3c38=11;InsightReset();conversionCalls=0;conversionSetup=false;Actor(1,45,1);Actor(2,0,0);targetAt=2;}
int main(){if(VirtualAlloc((void*)0x400000,0x270000,0x3000,PAGE_EXECUTE_READWRITE)!=(void*)0x400000)return 77;
 World();Check(BoncaTameEligibleCaster(1)&&!BoncaTameCaster(1),"fresh hired Herdmaster eligible before learned bit exists");InsightTick();Check(BoncaTameCaster(1)&&(Unit(1)[39]&16),"live tick grants first spell to a newly hired Herdmaster");Check(Unit(1)[18]==20,"granting ability never spends or refills mana");
 Unit(1)[39]=7;Flags(Thing(1))|=1;InsightTick();Check(Unit(1)[39]==23,"grant preserves Insight and other learned bits");Check((*(U32*)0x4b264c&4)!=0,"selected unit requests native HUD redraw after new spell");*(U32*)0x4b264c=0;InsightTick();Check(*(U32*)0x4b264c==0,"existing spell does not redraw HUD every tick");
 World();Unit(1)[18]=0;InsightTick();Check(Unit(1)[39]&16,"empty mana retains learned spell bit (native command display still follows mana)");
 World();Flags(Thing(1))=0;InsightTick();Check(!(Unit(1)[39]&16)&&!BoncaTameCaster(1),"unhired Inn visitor cannot receive or cast the ability");Flags(Thing(1))=0x80;InsightTick();Check(BoncaTameCaster(1),"native recruitment makes the ability available");
 for(int type=42;type<=60;++type)if(type!=45){World();Thing(1)[0]=type;InsightTick();Check(!(Unit(1)[39]&16),"other Shama units and heroes do not gain Bonca taming");}
 World();*(U8*)0x544122=2;InsightTick();Check(!(Unit(1)[39]&16),"other race clan cannot receive Herdmaster racial ability");
 World();Word(Unit(1),16)=0;InsightTick();Check(!(Unit(1)[39]&16),"dead Herdmaster cannot receive spell");
 World();Flags(Thing(1))|=0x20;InsightTick();Check((Unit(1)[39]&16)&&!BoncaTameCaster(1),"contained unit knows innate spell but cannot cast until active");
 World();Word(Unit(1),0)=99;InsightTick();Check(!(Unit(1)[39]&16),"mismatched extension identity rejected");
 World();InsightTick();Check(BoncaTameValidate(1,10,10)==1&&Word(Unit(1),2)==2,"known spell selects a valid neutral Bonca through native lookup");
 Check(BoncaTameEffect(1)==1&&conversionCalls==1&&conversionCaster==1&&conversionSetup,"valid spell invokes native conversion with deterministic setup");Check(Unit(1)[18]==0&&*(U8*)0x4b6532==20&&!boncaGuaranteedChance,"cast spends twenty mana and restores temporary native settings");
 World();InsightTick();Word(Unit(1),2)=2;Unit(1)[18]=19;BoncaTameEffect(1);Check(!conversionCalls&&Unit(1)[18]==19,"insufficient mana blocks conversion without a charge");
 World();InsightTick();Thing(2)[24]=2;Check(!BoncaTameValidate(1,10,10),"owned enemy Bonca not a valid neutral taming target");
 World();InsightTick();Thing(2)[0]=1;Check(!BoncaTameValidate(1,10,10),"non-Bonca creature rejected");
 World();InsightTick();Word(Unit(1),2)=2;Flags(Thing(1))=0;BoncaTameEffect(1);Check(!conversionCalls,"casting remains blocked after hired eligibility is lost");
 FILE*image=fopen("work/shared-native-image.bin","rb");Check(image!=0,"native mapped image available for menu check");fread((void*)0x400000,1,0x260000,image);fclose(image);World();U8 menu[16]={};U32 menuAddress=(U32)menu;
 __asm{pushad
 mov eax,menuAddress
 mov edx,1
 mov esi,0x44e530
 call esi
 popad}
 Check(!(*(U32*)(menu+2)&0x80000),"original native spell menu lacks Tame before grant tick");
 __asm{pushad
 mov eax,menuAddress
 mov edx,1
 call BoncaTameMenuEntry
 popad}
 Check((*(U32*)(menu+2)&0x80000)&&*(U16*)(menu+8)==1,"actual native menu immediately exposes Tame without simulation tick");
 World();Flags(Thing(1))|=0x20;BoncaTameMenuGrant(1);Check((Unit(1)[39]&16)&&!BoncaTameCaster(1),"menu can grant knowledge inside building without allowing contained casting");
 // Exercise the native cursor-selection routine, not merely the effect wrapper.
 World();InsightTick();*(U8*)0x454de8=0x90;*(U8*)0x454de9=0x90;
 *(U8*)0x4b6543=0;*(U16*)0x4b60ec=0;*(U16*)0x4b60ee=0;
 __asm{pushad
 mov eax,1
 mov edx,0x45
 mov esi,0x454d98
 call esi
 popad}
 Check(*(U16*)0x4b60ec==0x45&&*(U16*)0x4b60ee==5,"native Tame Bonca command enters target cursor instead of self-cast");
 Check(*(U8*)0x4b6543==0,"targeted spell metadata keeps validation enabled");
 printf("PASS %d Herdmaster spell-access checks. Native HUD interaction and conversion bookkeeping require gameplay confirmation.\n",checks);return 0;
}
