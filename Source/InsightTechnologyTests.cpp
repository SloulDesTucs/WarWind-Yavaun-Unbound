#include <windows.h>
#include <cstdio>
#include <cstring>
typedef unsigned char U8;typedef unsigned short U16;typedef unsigned U32;
static U8*Thing(int id){return(U8*)(0x5044a0+id*124);}static U16&Word(U8*p,int n){return*(U16*)(p+n);}static U8*Unit(int id){return(U8*)(0x4ea7a0+Word(Thing(id),2)*120);}static U32 Flags(U8*p){return*(U32*)(p+16);}
static unsigned randomValue,visuals;
static int Native(U32 fn,int a=0,int d=0,int b=0,int c=0){if(fn==0x49a7cc)return randomValue;if(fn==0x47c264){++visuals;return 0;}int out;__asm{pushad
mov eax,a
mov edx,d
mov ebx,b
mov ecx,c
call fn
mov out,eax
popad}return out;}

struct Point{short x,y;};static Point Pos(int id){return *(Point*)(Thing(id)+4);}
static const int BoncaSpellIconFrameA=1,BoncaSpellIconFrameB=2;static void BoncaTameGrant(int){}
#include "Insight-Source.h"
#include "RacialResearch-Source.h"
#include "ResearchCost-Source.h"
static int checks;static void Check(bool ok,const char*n){++checks;if(!ok){printf("FAIL %s\n",n);ExitProcess(1);}}
static U8*clan=(U8*)(0x5440f8+257);static LONG CALLBACK Crash(EXCEPTION_POINTERS*p){printf("FAULT %lx checks=%d\n",p->ContextRecord->Eip,checks);ExitProcess(4);return 0;}
static void Hook(U32 site,void*fn){*(U8*)site=0xe9;*(U32*)(site+1)=(U32)fn-site-5;}
int main(int argc,char**argv){AddVectoredExceptionHandler(1,Crash);if(VirtualAlloc((void*)0x400000,0x270000,MEM_COMMIT|MEM_RESERVE,PAGE_EXECUTE_READWRITE)!=(void*)0x400000)return 77;
 FILE*f=fopen(argv[1],"rb");if(!f)return 3;fseek(f,0,SEEK_END);int size=ftell(f);rewind(f);U8*file=new U8[size];fread(file,1,size,f);fclose(f);auto*nt=(IMAGE_NT_HEADERS*)(file+((IMAGE_DOS_HEADER*)file)->e_lfanew);auto*sections=IMAGE_FIRST_SECTION(nt);for(int i=0;i<nt->FileHeader.NumberOfSections;++i)if(sections[i].PointerToRawData&&sections[i].PointerToRawData+sections[i].SizeOfRawData<=(unsigned)size)memcpy((void*)(0x400000+sections[i].VirtualAddress),file+sections[i].PointerToRawData,sections[i].SizeOfRawData);delete[]file;


 memset((void*)0x5440f8,0,12*257);memset((void*)0x5044a0,0,2048*124);memset((void*)0x4ea7a0,0,255*120);*(U8*)0x4b342c=1;
 clan[42]=3;clan[63]=clan[65]=1;clan[116]=8;*(U32*)(clan+44)=5000;*(U32*)(clan+52)=10000;
 Check(*(U16*)0x4b61bc==1500,"former Guild House racial research fee is 1500");
 for(int type=46;type<=49;++type){Word((U8*)(0x4b3c38+type*32),26)=0;Check(!(Native(0x42b958,(int)clan,type)&0xffff0000u),"ShamaLi scout and warrior definitions have no research requirement");}
 for(int role=5;role<=7;role+=2){Check(Native((U32)RacialResearchEntry,21,role,(int)clan)==0,"no elite research at Outpost");Check(Native((U32)RacialResearchEntry,23,role,(int)clan)==0,"no obsolete elite research at Temple");}
 Check(Native((U32)RacialResearchEntry,23,10,(int)clan)==0x8000,"Guru offered Insight through technology research at Temple");
 Check(Native((U32)RacialResearchEntry,23,2,(int)clan)==0,"no obsolete basic Defender unlock");
 for(int race=0;race<3;++race){clan[42]=race;for(int site=0;site<24;++site)for(int role=2;role<=10;++role)Check(Native((U32)RacialResearchEntry,site,role,(int)clan)==Native(0x4500b0,site,role,(int)clan),"other races' research unchanged");}
 clan[42]=3;Thing(1)[0]=51;Thing(1)[1]=2;Thing(1)[24]=2;Word(Thing(1),2)=1;Word(Unit(1),0)=1;Word(Unit(1),16)=60;*(U32*)(Thing(1)+16)=0x80;*(Point*)(Thing(1)+4)={10,10};
 Thing(200)[1]=1;Thing(200)[0]=23;Thing(200)[24]=2;Word(Thing(200),2)=1;*(U16*)(0x503f2a+7)=100;
 *(U8*)0x423e58=0xb8;*(U32*)0x423e59=200;*(U8*)0x423e5d=0xc3;*(U8*)0x44c208=0x31;*(U8*)0x44c209=0xc0;*(U8*)0x44c20a=0xc3;
 Check(ElementalResearchActor(1),"hired living Guru recognised inside Temple");
 Check(RacialResearchCharge(1000,2500,2,Thing(1))==1&&*(U32*)(clan+44)==3750,"native research payment debits Insight fee of 1250");
 Check(!(*(U32*)(clan+144)&0x4000),"paying starts work without granting unlock");
 *(U32*)(clan+44)=1249;Check(!RacialResearchCharge(1000,2500,2,Thing(1))&&*(U32*)(clan+44)==1249,"insufficient bank cannot pay ordinary Temple fee instead");
 *(U32*)(clan+44)=5000;Thing(2)[0]=51;Thing(2)[1]=2;Thing(2)[24]=2;Word(Thing(2),2)=2;Word(Unit(2),0)=2;Word(Unit(2),16)=60;*(U32*)(Thing(2)+16)=0x80;Unit(2)[21]=19;
 Check(!RacialResearchCharge(1000,2500,2,Thing(1))&&*(U32*)(clan+44)==5000,"second Guru cannot pay for concurrent Elemental research");Thing(2)[1]=0;
 *(U8*)0x49a7cc=0x31;*(U8*)0x49a7cd=0xc0;*(U8*)0x49a7ce=0xc3;Hook(0x4500b0,(void*)RacialResearchEntry);Native(0x450758,1);
 Check(InsightResearched(2)&&(*(U32*)(clan+144)&0x8000),"native technology completion persists the Insight unlock in own clan");
 Check(!InsightResearched(1),"research does not unlock another clan");
 Check(Native((U32)RacialResearchEntry,23,10,(int)clan)==0x4000,"Guru can next research Elemental");
 Check(RacialResearchCharge(1000,2500,2,Thing(1))&&*(U32*)(clan+44)==3500,"Elemental retains its 1500 fee after Insight");
 *(U32*)(clan+44)=5000;Native(0x450758,1);
 Check((*(U32*)(clan+144)&0x4000)!=0,"real native research-completion callback grants saved Elemental bit");
 Check(Native((U32)RacialResearchEntry,23,10,(int)clan)==0,"completed research not offered again");Check(!RacialResearchCharge(1000,2500,2,Thing(1))&&*(U32*)(clan+44)==5000,"completed research cannot charge again");
 Unit(1)[35]=31;clan[64]=0;clan[63]=0;Check(ElementalTransform(1,clan)==1,"fully upgraded Guru transforms with Temple and Elemental research, no Guild House or Outpost");
 Check(Native((U32)ElementalTransformEntry,1,(int)clan)==1,"native transform wrapper returns new Guru eligibility");
 Unit(1)[35]=15;Check(!ElementalTransform(1,clan),"all five body upgrades still required");Unit(1)[35]=31;clan[65]=0;Check(!ElementalTransform(1,clan),"Temple still required");clan[65]=1;*(U32*)(clan+144)=0;Check(!ElementalTransform(1,clan),"Elemental research must be complete");
 *(U32*)(clan+144)=0xc000;*(U8*)0x4b342c=2;*(U16*)0x4b2640=1;Check(!strcmp(ResearchCostText(0x800000f1),"Elemental  1500R"),"HUD name and cost match actual charge");
 for(int race=0;race<3;++race){clan[42]=race;Thing(1)[0]=17+race*10;Check(Native((U32)ElementalTransformEntry,1,(int)clan)==Native(0x4513bc,1,(int)clan),"other racial transformations preserve native verdict");}

 clan[42]=3;Thing(1)[0]=51;clan[65]=1;Unit(1)[35]=31;*(U32*)(clan+144)=0x4000;*(U8*)0x4b342c=1;
 Hook(0x4513bc,(void*)ElementalTransformEntry);Native(0x42b47c,1,51);Check(Thing(1)[0]==70,"real native transformation creates an Elemental without Guild House or Outpost");

 Thing(1)[0]=51;*(U32*)(clan+144)=0;*(U32*)(clan+44)=5000;*(U32*)(clan+52)=10000;Unit(1)[21]=0;int chargeResult=0,chargeRole=0,chargeActor=(int)Thing(1);
 __asm{pushad
 mov esi,chargeActor
 mov eax,1000
 mov edx,2500
 mov ebx,2
 mov ecx,5
 call RacialResearchPriceEntry
 mov chargeResult,eax
 mov chargeRole,ecx
 popad}
 Check(chargeResult==1&&chargeRole==5&&*(U32*)(clan+44)==3750,"injected research charge wrapper preserves role and debits 1250");
 *(U32*)(clan+144)=0;InsightReset();clan[65]=clan[124]=1;
 Thing(1)[0]=51;Unit(1)[39]=4;Unit(1)[35]=0;InsightTick();
 Check(!InsightResearched(2)&&(Unit(1)[39]&4),"Guru knowing the spell does not count as technology research");
 Unit(1)[39]=0;Check(!(InsightLearning(0x40000,5,1,clan)&0x40000),"Guru learning menu cannot research Insight");
 for(int type=42;type<=51;++type){Thing(1)[0]=type;Check(!(InsightLearning(0,5,1,clan)&0x40000),"ordinary learning locked before technology completion");}
 *(U32*)(clan+144)|=0x8000;
 for(int type=42;type<=51;++type){Thing(1)[0]=type;Check(bool(InsightLearning(0,5,1,clan)&0x40000)==(type!=43&&type!=44),"all Shama non-workers including Guru can individually learn after research");}
 Thing(1)[0]=50;Unit(1)[39]=4;*(U32*)(clan+144)=0;Unit(1)[18]=20;Unit(1)[35]=0;
 InsightEffect(1);Check(Unit(1)[18]==0&&(Unit(1)[35]&31),"already-known Insight casts without research");
 printf("PASS %d Insight technology, learning, payment, native completion and Elemental regression checks\n",checks);return 0;}

