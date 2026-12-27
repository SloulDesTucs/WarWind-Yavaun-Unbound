#include <windows.h>
#include <stdio.h>
#include <string.h>
typedef unsigned char U8;typedef unsigned short U16;typedef unsigned U32;
struct Point{short x,y;};
static U8*Thing(int id){return(U8*)(0x5044a0+id*124);}static U16&Word(U8*p,int n){return*(U16*)(p+n);}static U32&Flags(U8*p){return*(U32*)(p+16);}static U8*Unit(int id){return(U8*)(0x4ea7a0+Word(Thing(id),2)*120);}static Point Pos(int id){return*(Point*)(Thing(id)+4);}static int Abs(int x){return x<0?-x:x;}static int Distance(Point a,Point b){return(a.x-b.x)*(a.x-b.x)+(a.y-b.y)*(a.y-b.y);}static bool Inside(Point p){return(unsigned)p.x<192&&(unsigned)p.y<192;}
static bool active=true,offline=true;static bool reserved[2048],managed[2048];static int queries,orders;
static bool GoalUnit(int id){return id>0&&id<2048&&Thing(id)[1]==2&&Word(Thing(id),2)>0&&Word(Thing(id),2)<255&&Word(Unit(id),0)==id&&Word(Unit(id),16)>0;}
static bool GoalLeader(int id){return GoalUnit(id)&&Thing(id)[0]>=12&&Thing(id)[0]<=42&&(Thing(id)[0]-12)%10==0;}
static bool AiPlayer(int p){return active&&p>=1&&p<=8&&p!=*(U8*)0x4b342c&&(*(U8*)(0x544194+(p-1)*257)&8)&&!(*(U8*)(0x544194+(p-1)*257)&0x14);}
static int AiRole(int id){if(!GoalUnit(id)||!(Flags(Thing(id))&0x80)||Flags(Thing(id))&0x200024||Thing(id)[0]<12||Thing(id)[0]>51)return 0;return(Thing(id)[0]-12)%10+1;}
static bool AiCombat(int id){int role=AiRole(id);return role==4||role>=7;}
static bool TacticsManaged(int id){return managed[id];}static bool AllyRequestedUnit(int id,U32){return reserved[id];}
static int Native(U32,int=0,int=0,int=0,int=0){++queries;return 0;}static void AiOrder(int,int,Point,int,U32,int){++orders;}
#define AI_REPLAY_DIAGNOSTICS
#include "ReplayAiCausal-Protocol.h"
#include "AiProduction-Source.h"
struct ReplayEvent{U32 kind,frame,actor,action,target,tile,context,extra;};
struct ReplayFixture{U32 mode,count,capacity;ReplayEvent events[256];};static ReplayFixture ReplayControl;
static U32 replayCallbacks,groups,ordinal,failure;
static bool ReplayOffline(){return offline;}
static void ReplayFail(U32 code,U32){failure=code;ReplayControl.mode=code;}
static void ReplayAppend(ReplayEvent e){if(ReplayControl.count>=ReplayControl.capacity||ReplayControl.count>=256){ReplayFail(7,e.frame);return;}ReplayControl.events[ReplayControl.count++]=e;}
static U32 ReplayCausalBegin(U32 family,int subject,int operation){if(ReplayControl.mode!=2||!ReplayOffline())return 0;U32 group=++groups;ReplayEvent e={25,*(U32*)0x542530,group,replayCallbacks,ReplayControl.count,family|(*(U8*)0x650000?0x10000u:0u),(U32)subject,(U32)operation};ReplayAppend(e);return group;}
#include "ReplayAiGate-Source.h"
static int checks;static void Check(bool yes,const char*name){++checks;if(!yes){printf("FAIL %s\n",name);ExitProcess(1);}}
static void Obj(int id,int owner,int type){U8*t=Thing(id);t[0]=type;t[1]=2;t[24]=(U8)owner;Word(t,2)=(U16)id;Flags(t)=0x80;Word(Unit(id),0)=(U16)id;Word(Unit(id),16)=100;*(Point*)(t+4)={(short)(20+id),20};}
static void World(int basic=3){memset((void*)0x4ea7a0,0,255*120);memset((void*)0x5044a0,0,2048*124);memset((void*)0x5440f8,0,8*257);memset((void*)0x5425b8,0,751*9);*(int*)0x4b3ae4=0;memset(aiTraining,0,sizeof(aiTraining));memset(reserved,0,sizeof(reserved));memset(managed,0,sizeof(managed));memset(&ReplayControl,0,sizeof(ReplayControl));ReplayControl.mode=2;ReplayControl.capacity=256;groups=ordinal=replayCallbacks=failure=0;queries=orders=0;active=offline=true;*(U8*)0x4b342c=1;*(U8*)0x650000=0;*(U32*)0x542530=100;*(U8*)(0x544194+257)=8;*(U8*)(0x544122+257)=2;*(U32*)(0x544124+257)=7500;ReplayAiGateReset();Obj(100,2,32);for(int id=1;id<=basic;++id)Obj(id,2,33);}
static U32 WorldHash(){U32 h=2166136261u;for(int id=1;id<2048;++id){U8*t=Thing(id);for(int n=0;n<124;++n)h=(h^t[n])*16777619u;}for(int n=0;n<8*257;++n)h=(h^((U8*)0x5440f8)[n])*16777619u;for(int n=0;n<255*120;++n)h=(h^((U8*)0x4ea7a0)[n])*16777619u;return h;}
static ReplayEvent Last(int kind){for(int n=(int)ReplayControl.count-1;n>=0;--n)if(ReplayControl.events[n].kind==(U32)kind)return ReplayControl.events[n];ReplayEvent e={};return e;}
int main(){if(VirtualAlloc((void*)0x400000,0x270000,0x3000,PAGE_EXECUTE_READWRITE)!=(void*)0x400000)return 77;
 World();U32 before=WorldHash();Check(!AiQueueAllowed(2,14),"three-worker reserve still refuses normal military training");Check(ReplayControl.count==3&&groups==1,"one changed guard observation emits one three-row group");Check(WorldHash()==before&&queries==0&&orders==0,"gate observation does not modify game state or call native routines");ReplayEvent c=Last(25),g=Last(26),s=Last(27);Check(c.actor==g.actor&&g.actor==s.actor&&c.tile==1&&c.context==2&&c.extra==14,"context family player operation join the exact gate rows");Check((g.action&255)==2&&((g.action>>8)&255)==14&&(g.action>>16)==1,"reserve reason operation and player packed correctly");Check(g.tile==7500&&s.action==3&&s.target==0xffffffffu&&s.tile==0xffffffffu&&s.context==0xffffffffu&&s.extra==1,"bank and computed counts captured; unknown counts retain sentinel");
 bool unchanged=true;for(int n=0;n<100;++n){++replayCallbacks;*(U32*)0x542530+=64;if(AiQueueAllowed(2,14))unchanged=false;}Check(unchanged,"all repeated reserve decisions preserved");Check(ReplayControl.count==3&&groups==1,"unchanged refusals are transition-compressed instead of per-call logging");
 Obj(4,2,33);AiQueueAllowed(2,14);Check(ReplayControl.count==6&&Last(27).action==4,"changed reserve count creates new evidence");Obj(5,2,33);Check(AiQueueAllowed(2,14),"fifth free worker permits military queue");Check((Last(26).action>>16)==0&&Last(27).action==5,"allowed transition closes previous refusal");
 World(5);Obj(10,2,36);Obj(11,2,36);Check(!AiQueueAllowed(2,12),"native scout cap decision unchanged");s=Last(27);Check((Last(26).action>>16)==2&&s.action==5&&s.target==2&&s.tile==0&&s.extra==1,"scout cap reports its actual basic scout army and leader inputs");Obj(12,2,38);Obj(13,2,38);Check(!AiQueueAllowed(2,12)&&(Last(26).action>>16)==2,"two combat troops do not lift the continuing scout quota");
 World(5);*(U8*)(0x544122+257)=0;Obj(10,2,16);Obj(11,2,16);Check(AiQueueAllowed(2,12),"ThaRoon combat scout policy is unchanged");
 World(5);aiTraining[2]={100,1,1,33,14};Check(!AiQueueAllowed(2,0),"pending assignment lease still protects selected worker");g=Last(26);s=Last(27);Check((g.action>>16)==3&&g.target==1&&s.context==14&&s.action==0xffffffffu&&s.extra==0xffffffffu,"lease actor and operation recorded without inventing unchecked counts");Check(AiQueueAllowed(2,5),"recruitment still allowed under training lease");*(U32*)(Thing(1)+20)=1u<<12;Check(AiQueueAllowed(2,0)&&(Last(26).action>>16)==0,"paid or completed-pending training does not block unrelated queues");
 World(5);aiTraining[2]={100,1,1,33,14};AiQueueAllowed(2,0);*(U32*)0x542530=600;Check(AiQueueAllowed(2,0)&&!aiTraining[2].actor&&(Last(26).action>>16)==0,"lease expiry changes evidence while preserving original release behaviour");
 World();Thing(100)[1]=0;Check(AiQueueAllowed(2,14)&&(Last(26).action>>16)==0,"leader-loss conversion remains exempt from reserve");
 World();ReplayControl.mode=0;before=WorldHash();Check(!AiQueueAllowed(2,14)&&ReplayControl.count==0&&WorldHash()==before,"recording off neither logs nor changes refusal result");ReplayControl.mode=2;AiQueueAllowed(2,14);Check(ReplayControl.count==3,"inactive calls do not poison first recorded transition");
 World();offline=false;Check(!AiQueueAllowed(2,14)&&ReplayControl.count==0,"online or unsupported session receives no recorder rows");
 World();*(U8*)(0x544194+257)=4;Check(AiQueueAllowed(2,14)&&ReplayControl.count==0,"human clan receives no queue-gate telemetry or restriction");
 World();replayCallbacks=73;*(U8*)0x650000=1;AiQueueAllowed(2,14);c=Last(25);Check(c.action==73&&c.tile==(1u|0x10000u),"frozen-frame observation records real callback index and pause state");Check(c.target==0,"ordinal distinguishes observation ordering inside a frozen frame");
 World();AiQueueAllowed(2,14);ReplayAiGateReset();replayCallbacks=9;AiQueueAllowed(2,14);Check(groups==2&&Last(25).action==9&&Last(25).target==3,"reset permits a fresh context at the same game frame");
 World();AiTraceQueueGate(0,14,1,3,-1,-1,0,-1,1);AiTraceQueueGate(2,48,1,3,-1,-1,0,-1,1);AiTraceQueueGate(2,14,9,3,-1,-1,0,-1,1);Check(ReplayControl.count==0,"invalid probe inputs are ignored safely");
 World(5);before=WorldHash();AiMilitaryProduction(2,100,5,2,999);Check((Last(26).action>>16)==4&&((Last(26).action>>8)&255)==255&&Last(27).tile==2,"supplemental low-bank skip recorded before operation selection");Check(WorldHash()==before&&queries==0&&orders==0,"supplemental skip probe does not issue work or touch game state");
 AiMilitaryProduction(2,100,5,24,2000);Check((Last(26).action>>16)==5&&Last(27).tile==24,"supplemental army bound has an explicit refusal reason");
 aiTraining[2]={100,1,1,33,14};AiMilitaryProduction(2,100,5,2,2000);Check((Last(26).action>>16)==6&&Last(26).target==1&&Last(27).context==14,"supplemental pending lease records its actual actor and operation");
 World(4);AiMilitaryProduction(2,100,4,0,2000);Check((Last(26).action>>16)==7&&Last(27).action==4&&((Last(26).action>>8)&255)==14,"supplemental source reserve is recorded for the selected warrior operation");
 World(5);reserved[2]=true;Check(!AiStartTraining(2,14,100)&&(Last(26).action>>16)==8&&Last(26).target==2,"explicit ally reservation reports the actual blocking owned unit");
 World(5);aiTraining[2]={100,1,1,33,14};Check(!AiStartTraining(2,16,100)&&(Last(26).action>>16)==6&&((Last(26).action>>8)&255)==16,"direct supplemental start lease refusal names its requested operation");
 World(5);AiMilitaryProduction(2,100,5,0,999);AiMilitaryProduction(2,100,5,0,2000);bool closed=false;for(U32 n=0;n<ReplayControl.count;++n)if(ReplayControl.events[n].kind==26&&((ReplayControl.events[n].action>>8)&255)==255&&(ReplayControl.events[n].action>>16)==0)closed=true;Check(closed,"supplemental initial precondition pass closes a prior skip state");
 World();ReplayControl.capacity=2;before=WorldHash();AiQueueAllowed(2,14);Check(ReplayControl.count==0&&failure==7&&WorldHash()==before,"insufficient buffer stops recorder before emitting a partial gate group");
 printf("PASS %d queue-gate observation and behaviour-preservation checks\n",checks);return 0;
}
