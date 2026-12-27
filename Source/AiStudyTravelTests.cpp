#include <windows.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
typedef unsigned char U8;typedef unsigned short U16;typedef unsigned U32;
struct Point{short x,y;};
static U8*Thing(int id){return(U8*)(0x5044a0+id*124);}static U16&Word(U8*p,int o){return*(U16*)(p+o);}static U8*Unit(int id){return(U8*)(0x4ea7a0+Word(Thing(id),2)*120);}static U32&Flags(U8*p){return*(U32*)(p+16);}static Point Pos(int id){return*(Point*)(Thing(id)+4);}static int Abs(int n){return n<0?-n:n;}static bool Near(Point a,Point b,int n){return Abs(a.x-b.x)<=n&&Abs(a.y-b.y)<=n;}static bool Inside(Point p){return(unsigned)p.x<192&&(unsigned)p.y<192;}
static bool reserved[2048],localFight[2048],committed[2048],tacticsManaged[2048],visible[2048],canPath=true,allowLearning=true;static U32 learnBits,researchBits;static int lookup=22;static int checks,calls,insightEffectCalls;struct Seen{int id,code,target;Point dest;};static Seen seen[128];static U32 lastOrder[2048];
static bool GoalLeader(int id){return Thing(id)[0]==12||Thing(id)[0]==22||Thing(id)[0]==32||Thing(id)[0]==42;}static bool GoalUnit(int id){return id>0&&id<2048&&Thing(id)[1]==2&&Word(Thing(id),2)>0&&Word(Thing(id),2)<255&&Word(Unit(id),0)==id&&Word(Unit(id),16)>0;}
static bool AiPlayer(int p){return p>=1&&p<=8&&p!=*(U8*)0x4b342c&&(*(U8*)(0x544194+(p-1)*257)&8)&&!(*(U8*)(0x544194+(p-1)*257)&0x14);}
static bool AiBuilding(int id){return id>0&&id<2048&&Thing(id)[1]==1&&Word(Thing(id),2)>0&&Word(Thing(id),2)<200&&Word((U8*)(0x503f28+Word(Thing(id),2)*7),2)>0;}
static int AiBuildingHp(int id){return AiBuilding(id)?Word((U8*)(0x503f28+Word(Thing(id),2)*7),2):0;}
static int AiRole(int id){return GoalUnit(id)&&(Flags(Thing(id))&0x80)&&!(Flags(Thing(id))&0x200024)?*(U8*)(0x4b3c38+Thing(id)[0]*32):0;}
static bool AllyRequestedUnit(int id,U32){return reserved[id];}static bool AiLocalFight(int id,int){return localFight[id];}static bool AiReady(int id,U32 f){return !lastOrder[id]||f<lastOrder[id]||f-lastOrder[id]>=192;}static bool AiEnemy(int p,int id){return GoalUnit(id)&&Thing(id)[24]!=p;}static bool GoalAllied(int a,int b){return a==b||((a==2||a==4)&&(b==2||b==4));}static bool GoalSpotted(int,int id){return visible[id];}static bool AiAssaultCommitted(int id,U32){return committed[id];}static bool TacticsManaged(int id){return tacticsManaged[id];}static bool Worker(int id){int r=AiRole(id);return r==2||r==3;}
static int Native(U32 f,int a,int=0,int=0,int=0){if(f==0x42b3c0)return (Thing(a)[0]-12)/10;if(f==0x48198c)return canPath;if(f==0x44ae44)return lookup;if(f==0x455674)return allowLearning?learnBits:0;if(f==0x4500b0)return researchBits;if(f==0x45486c){++insightEffectCalls;Unit(a)[35]|=1;Unit(a)[18]-=20;}return 0;}
static void AiOrder(int id,int code,Point dest,int target,U32 frame,int){seen[calls++]={id,code,target,dest};lastOrder[id]=frame;Word(Unit(id),2)=target;Unit(id)[21]=code==0?0:code==99?19:code==125?20:1;Word(Unit(id),12)=dest.x;Word(Unit(id),14)=dest.y;}
#include "AiSpell-Source.h"
static void Check(bool ok,const char*n){++checks;if(!ok){printf("FAIL %s\n",n);ExitProcess(1);}}
static LONG WINAPI Crash(EXCEPTION_POINTERS*p){printf("CRASH eip=%lx address=%lx checks=%d\n",p->ContextRecord->Eip,(unsigned long)p->ExceptionRecord->ExceptionInformation[1],checks);fflush(stdout);ExitProcess(1);return 0;}
static void Actor(int id=6,int p=2,int type=50,int x=50,int y=50){U8*t=Thing(id);t[0]=type;t[1]=2;t[24]=p;Word(t,2)=id;Flags(t)=0x80;*(Point*)(t+4)={(short)x,(short)y};Word(Unit(id),0)=id;Word(Unit(id),16)=55;Unit(id)[28]=8;}
static void Building(int id=66,int p=2,int type=21,int x=70,int y=10){U8*t=Thing(id);t[0]=type;t[1]=1;t[24]=p;Word(t,2)=id%199+1;*(Point*)(t+4)={(short)x,(short)y};Word((U8*)(0x503f28+Word(t,2)*7),0)=id;Word((U8*)(0x503f28+Word(t,2)*7),2)=280;*(U8*)(0x4b5e4c+type*24)=5;*(U8*)(0x4b5e4c+type*24+7)=6;*(U8*)(0x4b5e4c+type*24+8)=6;}
static void Reset(){memset((void*)0x4ea7a0,0,255*120);memset((void*)0x503f28,0,200*7);memset((void*)0x5044a0,0,2048*124);memset((void*)0x5440f8,0,9*257);memset(aiStudy,0,sizeof(aiStudy));memset(aiSpellFrame,0,sizeof(aiSpellFrame));memset(aiSeerFrame,0,sizeof(aiSeerFrame));memset(aiInsightAttempts,0,sizeof(aiInsightAttempts));memset(aiBoncaMission,0,sizeof(aiBoncaMission));memset(reserved,0,sizeof(reserved));memset(localFight,0,sizeof(localFight));memset(committed,0,sizeof(committed));memset(tacticsManaged,0,sizeof(tacticsManaged));memset(visible,1,sizeof(visible));memset(lastOrder,0,sizeof(lastOrder));calls=0;canPath=allowLearning=true;lookup=22;learnBits=8;researchBits=0;*(U8*)0x4b342c=1;*(U8*)(0x544194+257)=8;*(U8*)(0x544122+257)=3;*(U32*)(0x544124+257)=5000;*(U8*)(0x4b3c38+50*32)=9;*(U8*)(0x4b3c38+40*32)=9;*(U8*)(0x4b3c38+43*32)=2;Word((U8*)(0x4b3c38+43*32),1)=40;Word((U8*)(0x4b3c38+50*32),1)=55;*(U8*)(0x4b63ee+16*18)=10;*(U8*)(0x4b63ef+16*18)=255;*(U32*)(0x4b6310+3*54+3*9)=8;Actor();Building();}
static void NativeAction(int id,int code,int target,int tile){__asm{pushad
 push tile
 mov eax,1
 mov edx,id
 mov ebx,code
 mov ecx,target
 mov esi,0x48a684
 call esi
 popad
 }}
static void LoadImage(const char*file){FILE*f=fopen(file,"rb");Check(f!=0,"native WW.EXE available");fseek(f,0,SEEK_END);int size=ftell(f);rewind(f);U8*raw=new U8[size];Check(fread(raw,1,size,f)==(unsigned)size,"native executable read");fclose(f);IMAGE_NT_HEADERS32*nt=(IMAGE_NT_HEADERS32*)(raw+((IMAGE_DOS_HEADER*)raw)->e_lfanew);Check(nt->Signature==0x4550&&nt->OptionalHeader.ImageBase==0x400000,"expected native image layout");memcpy((void*)0x400000,raw,nt->OptionalHeader.SizeOfHeaders);IMAGE_SECTION_HEADER*sec=IMAGE_FIRST_SECTION(nt);for(int i=0;i<nt->FileHeader.NumberOfSections;i++)if(sec[i].PointerToRawData)memcpy((void*)(0x400000+sec[i].VirtualAddress),raw+sec[i].PointerToRawData,sec[i].SizeOfRawData);delete[]raw;}
int main(int argc,char**argv){AddVectoredExceptionHandler(1,Crash);if(VirtualAlloc((void*)0x400000,0x270000,0x3000,PAGE_EXECUTE_READWRITE)!=(void*)0x400000)return 77;
 Reset();Unit(6)[39]=4;Unit(6)[18]=20;insightEffectCalls=0;Check(AiInsightOrderAllowed(6,67,100),"valid AI Insight attempt is tracked");AiInsightRecoveryTick(2,227);Check(insightEffectCalls==0,"Insight fallback waits eight simulation seconds");AiInsightRecoveryTick(2,228);Check(insightEffectCalls==1&&Unit(6)[35]==1&&Unit(6)[18]==0,"unchanged AI Insight attempt resolves once through patched effect");AiInsightRecoveryTick(2,400);Check(insightEffectCalls==1,"successful fallback cannot repeat without a fresh attempt");
 Reset();AiPrepareSpells(2,100);Check(calls==1&&seen[0].code==0&&seen[0].target==0,"study trip uses plain movement without a building attack target");Check(aiStudy[2].actor==6&&seen[0].dest.x==73&&seen[0].dest.y==13,"study trip keeps identity and aims inside owned facility");Check(*(U32*)(0x544124+257)==5000,"travel does not grant or deduct resources");AiPrepareSpells(2,150);Check(calls==1,"outside actor cannot research just because another tile has same definition");*(Point*)(Thing(6)+4)={73,13};AiPrepareSpells(2,160);Check(calls==2&&seen[1].code==125&&seen[1].target==18&&!aiStudy[2].actor,"actual owned facility arrival dispatches native PVQ learning once");
 Reset();researchBits=0x4000;learnBits=0;AiPrepareSpells(2,100);*(Point*)(Thing(6)+4)={73,13};AiPrepareSpells(2,120);Check(calls==2&&seen[1].code==99&&seen[1].target==0,"owned facility arrival dispatches normal research when native availability permits");
 Reset();AiPrepareSpells(2,100);*(Point*)(Thing(6)+4)={73,13};lookup=16;AiPrepareSpells(2,120);Check(calls==1,"physical footprint without matching native facility definition is not accepted");
 Reset();Thing(66)[24]=3;AiPrepareSpells(2,100);Check(!calls&&!aiStudy[2].actor,"foreign study facility is never selected");
 Reset();*(U8*)0x4b342c=2;AiPrepareSpells(2,100);Check(!calls,"local human never has study orders commandeered");Reset();*(U8*)(0x544194+257)=4;AiPrepareSpells(2,100);Check(!calls,"other human clan is excluded");
 Reset();reserved[6]=true;AiPrepareSpells(2,100);Check(!calls,"explicit allied request prevents initial study trip");Reset();localFight[6]=true;AiPrepareSpells(2,100);Check(!calls,"nearby combat prevents initial study trip");
 Reset();Unit(6)[21]=27;AiPrepareSpells(2,100);Check(!calls,"productive native task is preserved");Reset();Flags(Thing(6))=4;AiPrepareSpells(2,100);Check(!calls,"unhired Inn visitor cannot study");
 Reset();canPath=false;AiPrepareSpells(2,100);Check(!calls&&!aiStudy[2].actor,"native path rejection does not issue a trip");
 Reset();AiPrepareSpells(2,100);reserved[6]=true;AiPrepareSpells(2,150);Check(!aiStudy[2].actor&&calls==1,"new allied request releases an existing study lease");Reset();AiPrepareSpells(2,100);Thing(66)[24]=3;AiPrepareSpells(2,150);Check(!aiStudy[2].actor&&calls==1,"facility ownership change invalidates pending lease");Reset();AiPrepareSpells(2,100);Word(Thing(66),2)++;AiPrepareSpells(2,150);Check(!aiStudy[2].actor&&calls==1,"reused facility identity cannot complete old trip");
 Reset();AiPrepareSpells(2,100);Thing(6)[0]=40;Check(!AiStudying(6,150),"transformed actor invalidates old study lease");Reset();AiPrepareSpells(2,100);Check(!AiStudying(6,99),"clock reset invalidates pending trip");Reset();AiPrepareSpells(2,100);Check(!AiStudying(6,1541),"travel lease has bounded lifetime");
 Reset();AiPrepareSpells(2,100);AiPrepareSpells(2,292);Check(calls==2&&seen[1].code==0&&seen[1].target==0,"stalled approach retries safe plain movement");AiPrepareSpells(2,484);AiPrepareSpells(2,676);Check(calls==3&&!aiStudy[2].actor,"retries are bounded without repeated paid actions");
 Reset();AiPrepareSpells(2,100);Unit(6)[21]=20;AiPrepareSpells(2,300);Check(calls==1,"native learning/training activity is not interrupted");
 Reset();*(U32*)(0x544124+257)=100;Unit(6)[21]=1;Word(Unit(6),2)=66;AiPrepareSpells(2,100);Check(calls==1&&seen[0].code==0&&seen[0].target==0,"loaded stale self-facility attack is cleared even with low funds");
 Reset();Unit(6)[21]=1;Word(Unit(6),2)=66;reserved[6]=true;AiPrepareSpells(2,100);Check(!calls,"self-target recovery preserves explicit ping reservation");
 // Recorded-match regression: unusable learning masks must not pull casters
 // across the map, and an existing assault owns its caster until released.
 Reset();learnBits=0;AiPrepareSpells(2,100);Check(calls==0&&!aiStudy[2].actor,"no study trip for a spell rejected by native learning mask");
 Reset();committed[6]=true;AiPrepareSpells(2,100);Check(calls==0&&!aiStudy[2].actor,"committed assault caster is not recalled for routine study");
 Reset();Actor(7,2,50,51,50);AiPrepareSpells(2,100);AiPrepareSpells(2,110);Check(calls==1&&aiStudy[2].actor==6,"one study trip per clan remains stable across passes");
 Reset();Actor(20,2,43,52,50);Word(Unit(20),16)=20;Unit(6)[39]=2;Unit(6)[18]=10;AiTacticalSpells(2,100);Check(calls==1&&seen[0].id==6&&seen[0].code==66&&seen[0].target==20,"Shama caster issues native Healing on an injured hired worker");Check(Unit(6)[18]==10&&Word(Unit(20),16)==20,"policy does not bypass native mana spending or healing effect");
 Reset();Actor(20,4,43,52,50);Word(Unit(20),16)=20;Unit(6)[39]=2;Unit(6)[18]=10;AiTacticalSpells(2,100);Check(calls==1&&seen[0].target==20,"Healing can support a visible mutually allied clan");
 Reset();Actor(20,3,43,52,50);Word(Unit(20),16)=20;Unit(6)[39]=2;Unit(6)[18]=10;AiTacticalSpells(2,100);Check(calls==0,"Healing does not target enemy troops");
 Reset();Actor(20,2,43,52,50);Word(Unit(20),16)=39;Unit(6)[39]=2;Unit(6)[18]=10;AiTacticalSpells(2,100);Check(calls==0,"one missing HP does not waste a native ten-mana heal pulse");
 Reset();Actor(20,2,43,52,50);Word(Unit(20),16)=20;Unit(6)[39]=2;Unit(6)[18]=9;AiTacticalSpells(2,100);Check(calls==0,"insufficient mana prevents Healing order");Unit(6)[18]=10;Unit(6)[39]=0;AiTacticalSpells(2,100);Check(calls==0,"unknown Healing spell is not granted by AI");
 Reset();Actor(20,2,43,52,50);Word(Unit(20),16)=20;Unit(6)[39]=2;Unit(6)[18]=10;Flags(Thing(20))=4;AiTacticalSpells(2,100);Check(calls==0,"unhired Inn visitor is not a Healing target");Flags(Thing(20))=0x82;AiTacticalSpells(2,100);Check(calls==0,"hidden or contained target is not selected");Flags(Thing(20))=0x80;visible[20]=false;AiTacticalSpells(2,100);Check(calls==0,"Healing target visibility is respected");
 Reset();Actor(20,2,43,60,50);Word(Unit(20),16)=20;Unit(6)[39]=2;Unit(6)[18]=10;AiTacticalSpells(2,100);Check(calls==0,"Healing respects native sight-limited range");
 Reset();Actor(20,2,43,52,50);Word(Unit(20),16)=20;Unit(6)[39]=2;Unit(6)[18]=10;reserved[6]=true;AiTacticalSpells(2,100);Check(calls==0,"explicit ally-request reservation protects caster");reserved[6]=false;Unit(6)[21]=20;AiTacticalSpells(2,100);Check(calls==0,"paid learning or other productive native work is not interrupted for Healing");
 Reset();Actor(20,2,43,52,50);Word(Unit(20),16)=20;Unit(6)[39]=2;Unit(6)[18]=10;*(U8*)0x4b342c=2;AiTacticalSpells(2,100);Check(calls==0,"human caster control is excluded from tactical spell helper");
 Reset();Actor(20,2,43,52,50);Actor(7,2,50,51,50);Word(Unit(20),16)=20;Unit(6)[39]=Unit(7)[39]=2;Unit(6)[18]=Unit(7)[18]=10;AiTacticalSpells(2,100);Check(calls==1&&seen[0].target==20,"two casters do not both reserve the same patient on one helper pass");
 Reset();Actor(20,2,43,52,50);Word(Unit(20),16)=20;Unit(6)[39]=2;Unit(6)[18]=10;committed[6]=true;AiTacticalSpells(2,100);Check(calls==1&&seen[0].code==66,"assault commitment permits tactical Healing while preventing study recall");
 Reset();tacticsManaged[6]=true;AiPrepareSpells(2,100);Check(calls==0&&!aiStudy[2].actor,"Guard/Patrol caster cannot be recalled for study");
 Reset();AiPrepareSpells(2,100);tacticsManaged[6]=true;AiPrepareSpells(2,150);Check(calls==1&&!aiStudy[2].actor,"new Guard/Patrol plan releases an existing study lease without issuing another order");
 Reset();Unit(6)[21]=1;Word(Unit(6),2)=66;tacticsManaged[6]=true;AiPrepareSpells(2,100);Check(calls==0,"Guard/Patrol caster is excluded from stale facility-target recovery");
 Reset();Actor(20,2,43,52,50);Word(Unit(20),16)=20;Unit(6)[39]=2;Unit(6)[18]=10;tacticsManaged[6]=true;AiTacticalSpells(2,100);Check(calls==0,"Guard/Patrol caster does not receive automatic Healing orders");
 Reset();*(U32*)(0x544124+257)=200;AiPrepareSpells(2,100);Check(calls==1&&seen[0].code==0,"affordable spell study no longer requires a 1500 bank");
 Reset();*(U8*)(0x544122+257)=2;Thing(6)[0]=40;*(U32*)(0x4b6310+2*54+3*9)=2;Check(AiStudyWanted(6,2)==12,"basic Eaggra Druid prepares Regenerative Touch");Unit(6)[39]=8;Check(AiStudyWanted(6,2)==-1,"already-known regeneration is not learned repeatedly");
 Reset();*(U8*)(0x544122+257)=2;Thing(6)[0]=40;Unit(6)[39]=8;Unit(6)[18]=20;*(U8*)(0x4b63ee+12*18)=10;*(U8*)(0x4b63ef+12*18)=1;Actor(20,2,43,51,50);Word(Unit(20),16)=20;AiTacticalSpells(2,100);Check(calls==1&&seen[0].code==62&&seen[0].target==20,"Druid uses known regeneration on a nearby wounded ally");
 Reset();*(U8*)(0x544122+257)=2;Thing(6)[0]=40;Unit(6)[39]=8;Unit(6)[18]=20;*(U8*)(0x4b63ee+12*18)=10;*(U8*)(0x4b63ef+12*18)=1;Actor(20,2,43,51,50);Word(Unit(20),16)=20;Thing(20)[27]=6;AiTacticalSpells(2,100);Check(!calls,"regeneration does not replace an existing buff");
 if(argc==2){LoadImage(argv[1]);Reset();
 // Keep the real dispatcher and task setter. Replace only rendering refresh,
 // path computation and attack-path probes; this checks actual task/target ABI,
 // not whether a live pathfinder accepts a whole route through a busy entrance.
 *(U8*)0x424204=0xc3;*(U8*)0x42421c=0xc3;U8 zero[]={0x31,0xc0,0xc3};memcpy((void*)0x443b78,zero,3);memcpy((void*)0x43a948,zero,3);memcpy((void*)0x43a850,zero,3);
 NativeAction(6,1,66,73+13*192);Check(Unit(6)[21]==1&&Word(Unit(6),2)==66,"real native dispatcher reproduces unsafe attack task and own-facility target");NativeAction(6,0,0,73+13*192);Check(Unit(6)[21]==0&&Word(Unit(6),2)==0,"real native dispatcher plain movement clears attack target");Check(Word(Unit(6),84)==73&&Word(Unit(6),86)==13,"real native dispatcher writes requested interior destination");
 }
 printf("PASS %d study-travel policy/native-dispatch checks. Route arrival and native paid work need live-match validation.\n",checks);return 0;
}

