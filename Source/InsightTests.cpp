#include <windows.h>
#include <cstdio>
#include <cstring>
typedef unsigned char U8;typedef unsigned short U16;typedef unsigned U32;
static U8*Thing(int id){return(U8*)(0x5044a0+id*124);}static U16&Word(U8*p,int n){return*(U16*)(p+n);}static U8*Unit(int id){return(U8*)(0x4ea7a0+Word(Thing(id),2)*120);}static U32 Flags(U8*p){return*(U32*)(p+16);}
static unsigned randomValue,visuals;static int researchCharges;
static int Native(U32 fn,int a=0,int d=0,int b=0,int c=0){if(fn==0x421844){++researchCharges;return 1;}if(fn==0x49a7cc)return randomValue;if(fn==0x47c264){++visuals;return 0;}int out;__asm{pushad
mov eax,a
mov edx,d
mov ebx,b
mov ecx,c
call fn
mov out,eax
popad}return out;}
#include "Insight-Source.h"
static int checks;static void Check(bool ok,const char*n){++checks;if(!ok){printf("FAIL %s\n",n);ExitProcess(1);}}
static U8*clan=(U8*)0x5440f8;
static void Actor(int type){memset(Thing(1),0,124);memset(Unit(1),0,120);Thing(1)[0]=type;Thing(1)[1]=2;Thing(1)[24]=1;Word(Thing(1),2)=1;memset(Unit(1),0,120);Word(Unit(1),0)=1;Word(Unit(1),16)=100;Unit(1)[18]=20;Unit(1)[39]=4;Unit(1)[29]=7;visuals=0;}
static LONG CALLBACK Crash(EXCEPTION_POINTERS*p){printf("Fault %08lx at %08lx memory %08lx\n",p->ExceptionRecord->ExceptionCode,p->ContextRecord->Eip,(unsigned long)p->ExceptionRecord->ExceptionInformation[1]);fflush(stdout);ExitProcess(4);}
int main(int argc,char**argv){AddVectoredExceptionHandler(1,Crash);if(VirtualAlloc((void*)0x400000,0x270000,MEM_COMMIT|MEM_RESERVE,PAGE_EXECUTE_READWRITE)!=(void*)0x400000)return 77;
 FILE*f=fopen(argv[1],"rb");if(!f)return 3;fseek(f,0,SEEK_END);int size=ftell(f);rewind(f);U8*file=new U8[size];fread(file,1,size,f);fclose(f);auto*nt=(IMAGE_NT_HEADERS*)(file+((IMAGE_DOS_HEADER*)file)->e_lfanew);auto*sections=IMAGE_FIRST_SECTION(nt);for(int i=0;i<nt->FileHeader.NumberOfSections;++i)if(sections[i].PointerToRawData&&sections[i].PointerToRawData+sections[i].SizeOfRawData<=(unsigned)size)memcpy((void*)(0x400000+sections[i].VirtualAddress),file+sections[i].PointerToRawData,sections[i].SizeOfRawData);delete[]file;
 memset(clan,0,257);clan[42]=3;clan[65]=1;clan[124]=1;insightResearch=2;
 for(int t=0;t<71;++t){Actor(t);Unit(1)[39]=0;bool allowed=(((t>=42&&t<=51)||(t>=58&&t<=60)||t==70)&&t!=43&&t!=44)&&(t==51||InsightResearched(1));int role=*(U8*)(0x4b3c38+t*32);unsigned original=Native(0x455674,role,1,(int)clan);unsigned result=Native((U32)InsightLearningEntry,role,1,(int)clan);Check(bool(result&0x40000)==allowed,"learning access across complete roster");Check((result&~0x40100u)==(original&~0x40100u),"other spell access preserved except removed Summoning");}insightResearch=1;
 Actor(50);Unit(1)[39]=31;InsightTick();Check((Unit(1)[39]&16)==0&&(Unit(1)[39]&15)==15,"old-save Summoning cleared without changing other spells");Check(!(InsightLearning(0x100,9,1,clan)&0x100),"Summoning removed from learning menu");
 Actor(51);Unit(1)[39]=0;clan[65]=0;Check(!(InsightLearning(0,5,1,clan)&0x40000),"Temple prerequisite retained");clan[65]=1;clan[124]=0;Check(!(InsightLearning(0,5,1,clan)&0x40000),"Shama Temple presence retained");clan[124]=1;Unit(1)[39]=4;Check(!(InsightLearning(0x40000,5,1,clan)&0x40000),"already learned cannot learn twice");
 for(int part=0;part<5;++part){Actor(50);randomValue=0;Unit(1)[35]=31^(1<<part);U8 before[120];memcpy(before,Unit(1),120);int result=Native((U32)InsightEffectEntry,0x12340001);Check(result==0&&Unit(1)[35]==31&&Unit(1)[18]==0&&Word(Unit(1),16)==100,"effect ABI: one missing part, twenty mana, caster survives");Check(visuals==1,"cast animation emitted");Check(Unit(1)[26]==(part==0)&&Unit(1)[30]==(part==1)&&Unit(1)[28]==(part==2?4:0)&&Unit(1)[27]==(part==3)&&Unit(1)[29]==(part==3?5:part==4?9:7),"native upgrade stat effects match each body part");Check(!(Unit(1)[39]&4),"last upgrade removes exhausted Insight from spell list");}
 Actor(50);Unit(1)[35]=31;InsightEffect(1);Check(Unit(1)[18]==20&&!visuals,"fully upgraded caster not charged");Actor(50);Unit(1)[18]=19;InsightEffect(1);Check(Unit(1)[18]==19&&!Unit(1)[35],"insufficient mana rejected");Actor(43);InsightEffect(1);Check(Unit(1)[18]==20&&!Unit(1)[35],"worker cannot cast");Actor(44);InsightEffect(1);Check(Unit(1)[18]==20&&!Unit(1)[35],"specialist cannot cast");Actor(50);Unit(1)[39]=0;InsightEffect(1);Check(Unit(1)[18]==20&&!Unit(1)[35],"unlearned spell rejected");
 unsigned seen=0;for(unsigned n=0;n<5;++n){Actor(50);randomValue=n;InsightEffect(1);seen|=Unit(1)[35];}Check(seen==31,"random choice reaches all five parts");
 Check(InsightIcon(0x800100ca,118)==122&&InsightIcon(0x800100ca,119)==123&&InsightIcon(0x800100ca,122)==122&&InsightIcon(1,118)==118,"Summoning icon frames and unrelated resources");
 Actor(48);Unit(1)[39]=0;*(U8*)(0x4b3c38+48*32+18)=20;Check((Native((U32)InsightLearningEntry,7,1,(int)clan)&~0x40000u)==0,"new mana does not unlock unrelated spells");
 Actor(43);Unit(1)[39]=0;*(U8*)(0x4b3c38+43*32+18)=20;Check(Native((U32)InsightLearningEntry,2,1,(int)clan)==0,"workers gain mana but no new spell learning");
 // Exercise the native spell dispatcher and its real completion/idle cleanup.
 *(U8*)0x45486c=0xe9;*(int*)0x45486d=(int)InsightEffectEntry-0x454871;
 Actor(50);Unit(1)[18]=100;Unit(1)[21]=67;*(int*)0x4b3ae4=0;randomValue=0;
 for(int tick=0;tick<10;++tick)if(Unit(1)[21]==67){__asm{pushad
 push 0
 mov eax,1
 mov edx,67
 xor ebx,ebx
 xor ecx,ecx
 mov esi,0x455184
 call esi
 popad}}
 Check(Unit(1)[18]==80&&Unit(1)[35]==1&&Word(Unit(1),16)==100,"native dispatcher with excess mana grants exactly one upgrade and charges twenty once");
 Check(Unit(1)[21]==0,"native spell completion returns casting unit to idle");Check(Unit(1)[39]&4,"Insight remains available while body parts remain");
 Actor(50);Unit(1)[35]=31;Unit(1)[39]=15;InsightTick();Check(Unit(1)[39]==11,"loaded fully upgraded units hide Insight and preserve other spells");Check(!(InsightLearning(0,10,1,clan)&0x40000),"fully upgraded unit cannot relearn exhausted Insight");
 InsightReset();Actor(50);InsightEffect(1);Check(Unit(1)[18]==20&&!Unit(1)[35],"non-worker cast locked before clan research");
 Actor(51);Unit(1)[39]=0;Check(InsightLearning(0,10,1,clan)&0x40000,"Guru may begin clan research");Check(Native((U32)InsightPriceEntry,17,1)==1250,"Guru research costs 1250");
 Actor(50);Unit(1)[39]=0;Check(!(InsightLearning(0,9,1,clan)&0x40000),"other non-workers cannot learn before research");
 Actor(51);Unit(1)[39]=0;InsightTick();Check(!InsightResearched(1),"unfinished research does not unlock clan");Unit(1)[39]=4;InsightTick();Check(InsightResearched(1)&&!InsightResearched(2)&&!(Unit(1)[39]&4),"Guru research completion unlocks only own clan and consumes its spell bit");
 Actor(50);Unit(1)[39]=0;Check(InsightLearning(0,9,1,clan)&0x40000,"Shaman learning unlocked after Guru research");
 Actor(51);Check(!(InsightLearning(0,9,1,clan)&0x40000),"Guru cannot learn Insight as a castable spell after research");
 Actor(45);Unit(1)[39]=0;*(U8*)(0x544122)=3;researchCharges=0;InsightCavalierLearn(1);Check((Unit(1)[39]&4)&&researchCharges==1,"Herdmaster learns Insight in field after clan unlock");
 for(int spell=0;spell<20;++spell)if(spell!=17)Check(Native((U32)InsightPriceEntry,spell,1)==Native(0x4516e4,spell,1),"other spell learning prices preserved");
 printf("PASS %d Insight native learning ABI, effect and policy checks\n",checks);return 0;}


