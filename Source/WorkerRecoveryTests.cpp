#include <windows.h>
#include <stdio.h>
#include <string.h>
typedef unsigned char U8;typedef unsigned short U16;typedef unsigned U32;
struct Point{short x,y;};static U8*Thing(int i){return(U8*)(0x5044a0+i*124);}static U8*Unit(int i){return(U8*)(0x4ea7a0+i*120);}static U16&Word(U8*p,int n){return*(U16*)(p+n);}static U32&Flags(U8*p){return*(U32*)(p+16);}static Point Pos(int i){return*(Point*)(Thing(i)+4);}static int Distance(Point a,Point b){return(a.x-b.x)*(a.x-b.x)+(a.y-b.y)*(a.y-b.y);}static bool Inside(Point p){return(unsigned)p.x<192&&(unsigned)p.y<192;}
static bool Worker(int i){return i>0&&i<255&&Thing(i)[1]==2&&(Thing(i)[0]==43||Thing(i)[0]==44)&&Word(Unit(i),0)==i&&Word(Unit(i),16)>0;}
struct Job{int stage,worker,vehicle;};static Job jobs[100];static U32 VehicleGatherStats[256];static int mode=1,yieldId,orders,lastAction;static Point destination;static bool fog,disconnected;static U8 resources[192*192];
static bool GoalRunning(){return mode==1||mode==2;}static bool LastStandRunning(){return mode==3||mode==4;}static bool AiPlayer(int p){return p==2;}static int YieldSlot(int i){return yieldId==i?0:-1;}static bool Tree(Point p,int kind){return Inside(p)&&resources[p.y*192+p.x]==kind;}
static int Native(U32 fn,int=0,int=0,int=0,int=0){return fn==0x42aa9c?!fog:fn==0x48198c?!disconnected:0;}
static void Order(int id,int action,Point p,int=0){++orders;lastAction=action;destination=p;Unit(id)[21]=(U8)action;Word(Unit(id),12)=p.x;Word(Unit(id),14)=p.y;}
static bool tacticsBusy;static bool TacticsManaged(int){return tacticsBusy;}
#define AI_LEADER_LOSS_POLICY
static struct RecoveryOrphanFixture{U8 phase;}aiOrphan[9];
static bool GoalAllied(int a,int b){return a==b||((a==1||a==2)&&(b==1||b==2));}
#include "WorkerRecovery-Source.h"
static int checks;static void Check(bool ok,const char*m){++checks;if(!ok){printf("FAIL %s\n",m);ExitProcess(1);}}
static void World(int owner=1){memset(aiOrphan,0,sizeof(aiOrphan));tacticsBusy=false;memset((void*)0x5044a0,0,2048*124);memset((void*)0x4ea7a0,0,255*120);memset(jobs,0,sizeof(jobs));memset(resources,0,sizeof(resources));memset(VehicleGatherStats,0,sizeof(VehicleGatherStats));ResetWorkerRecovery();*(U8*)0x4b342c=1;*(U8*)0x650000=0;mode=1;yieldId=orders=0;*(int*)0x4b3ae4=0;memset((void*)0x5425b8,0,751*9);fog=disconnected=false;Thing(1)[0]=43;Thing(1)[1]=2;Thing(1)[24]=(U8)owner;Flags(Thing(1))=0x80;Word(Thing(1),2)=1;Word(Unit(1),0)=1;Word(Unit(1),16)=40;*(Point*)(Thing(1)+4)={9,10};resources[10*192+10]=1;}
static void IdleUntil(int last){for(int t=16;t<=last;t+=16)WorkerRecoveryTick(t);}
int main(){if(VirtualAlloc((void*)0x400000,0x260000,0x3000,PAGE_EXECUTE_READWRITE)!=(void*)0x400000)return 77;
 World();WorkerRecoveryNewOrder(1,7,10*192+10);IdleUntil(64);Check(orders==0,"waits four idle seconds");WorkerRecoveryTick(80);Check(orders==1&&lastAction==7&&destination.x==10,"interrupted wood gathering resumes same job through native order");
 World();WorkerRecoveryNewOrder(1,7,10*192+10);tacticsBusy=true;IdleUntil(160);Check(!orders,"Guard/Patrol prevents old gathering intent from replacing explicit order");
 World();resources[10*192+10]=2;WorkerRecoveryNewOrder(1,8,10*192+10);IdleUntil(80);Check(orders==1&&lastAction==8,"crystal intent remains crystal");
 World();WorkerRecoveryNewOrder(1,7,10*192+10);resources[10*192+10]=0;resources[10*192+11]=1;IdleUntil(80);Check(orders==1&&destination.x==11,"depleted target switches only to adjacent same-kind resource");
 World();WorkerRecoveryNewOrder(1,7,10*192+10);resources[10*192+10]=2;IdleUntil(400);Check(orders==0&&workerRecovery[1].kind==0,"wrong resource type is not substituted and retries are bounded");
 World();WorkerRecoveryNewOrder(1,7,10*192+10);WorkerRecoveryNewOrder(1,0x59,0);IdleUntil(160);Check(orders==0,"explicit Stop remains stopped");
 World();WorkerRecoveryNewOrder(1,7,10*192+10);Unit(1)[21]=7;WorkerRecoveryNewOrder(1,0,10);WorkerRecoveryTick(16);Unit(1)[21]=0;IdleUntil(160);Check(orders==0,"queued movement while old gather state remains cannot rearm stale intent");
 World();IdleUntil(160);Check(orders==0,"new unassigned worker never receives invented job");
 World();WorkerRecoveryNewOrder(1,7,10*192+10);Unit(1)[21]=13;WorkerRecoveryTick(16);Unit(1)[21]=0;IdleUntil(160);Check(orders==0,"construction is not interrupted or followed by arbitrary gathering");
 World();WorkerRecoveryNewOrder(1,7,10*192+10);*(U8*)0x650000=1;IdleUntil(160);Check(orders==0,"tactical pause blocks recovery");
 World();WorkerRecoveryNewOrder(1,7,10*192+10);Word(Unit(1),22)=200;IdleUntil(160);Check(orders==0,"carried resources and delivery are protected");
 World();WorkerRecoveryNewOrder(1,7,10*192+10);*(U32*)(Unit(1)+4)=1;IdleUntil(160);Check(orders==0,"queued path is not mistaken for idle");
 World();WorkerRecoveryNewOrder(1,7,10*192+10);Unit(1)[21]=19;IdleUntil(160);Check(orders==0,"training is not interrupted");
 World();WorkerRecoveryNewOrder(1,7,10*192+10);jobs[0]={1,1,4};IdleUntil(160);Check(orders==0,"truck gathering automation retains control");
 World();WorkerRecoveryNewOrder(1,7,10*192+10);yieldId=1;IdleUntil(160);Check(orders==0,"traffic yield movement retains control");
 World();WorkerRecoveryNewOrder(1,7,10*192+10);fog=true;IdleUntil(400);Check(orders==0,"hidden resource patches are not discovered automatically");
 World();WorkerRecoveryNewOrder(1,7,10*192+10);disconnected=true;IdleUntil(400);Check(orders==0,"disconnected resources are rejected");
 World();WorkerRecoveryNewOrder(1,7,10*192+10);Thing(1)[0]=44;IdleUntil(160);Check(orders==0,"changed unit identity clears previous intent");
 World();WorkerRecoveryNewOrder(1,7,10*192+10);Word(Unit(1),16)=30;IdleUntil(128);Check(orders==0,"recent damage suppresses forced return to work");
 World();Unit(1)[21]=7;Word(Unit(1),12)=10;Word(Unit(1),14)=10;WorkerRecoveryTick(16);Unit(1)[21]=0;for(int t=32;t<=96;t+=16)WorkerRecoveryTick(t);Check(orders==1,"saved active gathering can be observed without a new player order");
 for(int m=1;m<=4;++m){World(2);mode=m;WorkerRecoveryNewOrder(1,7,10*192+10);IdleUntil(80);Check(orders==1,"AI worker recovery shared by all four community modes");}
 World(2);mode=0;WorkerRecoveryNewOrder(1,7,10*192+10);IdleUntil(160);Check(orders==0,"campaign AI remains untouched");
 World();resources[10*192+11]=1;WorkerRecoveryNewOrder(1,7,10*192+10);
 for(int t=16;t<=480;t+=16){if(t==112||t==208||t==304)Unit(1)[21]=0;WorkerRecoveryTick(t);}
 Check(orders==3&&workerRecovery[1].kind==0,"brief entry into gather state without cargo does not reset failed retry limit");

 World();WorkerRecoveryNewOrder(1,7,10*192+10);Unit(1)[21]=7;Word(Unit(1),12)=10;Word(Unit(1),14)=10;resources[10*192+10]=0;resources[10*192+30]=1;WorkerRecoveryTick(16);Check(orders==1&&destination.x==30,"walking worker avoids visible depleted patch and selects a wider route");
 World();WorkerRecoveryNewOrder(1,7,10*192+10);Unit(1)[21]=7;Word(Unit(1),12)=10;Word(Unit(1),14)=10;resources[10*192+10]=0;resources[10*192+11]=1;Word(Unit(1),22)=99;WorkerRecoveryTick(16);Check(orders==0,"depleted-site reroute never interrupts cargo delivery");
 World();resources[10*192+10]=0;Check(WorkerKnownDepleted(1,{10,10},1),"clan observes exhausted site while visible");fog=true;resources[10*192+10]=1;Check(WorkerKnownDepleted(1,{10,10},1),"hidden changes do not erase known depletion");Check(!WorkerKnownDepleted(2,{10,10},1),"depletion memory is not shared with another clan");fog=false;Check(!WorkerKnownDepleted(1,{10,10},1),"visible replenishment clears depletion knowledge");
 World();resources[10*192+10]=0;Check(WorkerKnownDepleted(1,{10,10},1),"depletion recorded before reset");fog=true;ResetWorkerRecovery();Check(!WorkerKnownDepleted(1,{10,10},1),"load reset removes previous map depletion knowledge");
 World(2);IdleUntil(160);Check(orders==1,"unassigned basic AI worker finds nearby visible work");
 World(2);Thing(1)[0]=44;IdleUntil(320);Check(!orders,"idle specialist remains available for native construction planning");
 World(2);Unit(1)[21]=19;IdleUntil(320);Check(!orders,"new AI work does not interrupt training");
 World(2);fog=true;IdleUntil(320);Check(!orders,"new AI work cannot discover fog-covered resources");
 World();IdleUntil(320);Check(!orders,"human unassigned worker remains under player control");
 World(2);Flags(Thing(1))=0;IdleUntil(320);Check(!orders,"unhired Inn workers cannot be sent gathering before recruitment");Flags(Thing(1))=0x80;IdleUntil(512);Check(orders==1,"worker becomes available only after native hiring");
 World();WorkerRecoveryNewOrder(1,7,10*192+10);Unit(1)[21]=7;Word(Unit(1),12)=9;Word(Unit(1),14)=10;*(int*)0x4b3ae4=1;U8*q=(U8*)(0x5425b8+9);Word(q,0)=1;Word(q,3)=74;Word(q,5)=80;q[7]=2;IdleUntil(640);Check(!orders&&Word(q,3)==74,"active harvest timer is not restarted even when standing on bare ground");
 Word(q,3)=0;*(U32*)(Thing(1)+20)=4;IdleUntil(800);Check(!orders,"pending native harvest completion is left to the worker simulation");
 World();Unit(1)[21]=8;Word(Unit(1),12)=9;Word(Unit(1),14)=10;IdleUntil(320);Check(!orders,"loaded gather approach tile does not become a false depleted resource target");
 World(2);aiOrphan[2].phase=1;IdleUntil(512);Check(orders==0,"leaderless AI training/reinforcement policy cannot be overridden by gathering recovery");
 World(1);aiOrphan[1].phase=2;WorkerRecoveryNewOrder(1,7,10*192+10);IdleUntil(80);Check(orders==1,"human worker recovery stays available after leader death");
 World(2);resources[10*192+10]=0;resources[10*192+60]=1;IdleUntil(160);Check(orders==1&&destination.x==60,"idle AI worker searches beyond the exhausted local radius for visible reachable resources");
 World(2);resources[10*192+10]=0;resources[10*192+60]=1;fog=true;IdleUntil(320);Check(!orders,"wider AI search still respects resource visibility");
 World(2);resources[10*192+10]=0;resources[10*192+11]=2;WorkerRecoveryNewOrder(1,7,10*192+10);IdleUntil(80);Check(orders==1&&lastAction==8,"AI exhausted wood job may switch to visible crystal");
 World(2);Thing(200)[1]=1;Thing(200)[0]=0;Thing(200)[24]=2;Word(Thing(200),2)=1;*(Point*)(Thing(200)+4)={90,20};Word((U8*)(0x503f28+7),2)=100;Thing(201)[1]=1;Thing(201)[0]=0;Thing(201)[24]=1;Word(Thing(201),2)=2;*(Point*)(Thing(201)+4)={36,20};Word((U8*)(0x503f28+14),2)=100;*(U8*)0x4b5e4c=0;
 *(Point*)(Thing(1)+4)={57,21};memset(resources,0,sizeof(resources));resources[22*192+58]=1;resources[20*192+95]=1;WorkerRecoveryIntent&w=WorkerRecoveryWatch(1);w.kind=1;w.anchor={58,22};Point pick;
 Check(WorkerRecoveryResource(1,w,pick)&&pick.x==95,"AI returns to own resource district instead of taking human starting resources");
 resources[20*192+95]=0;Check(!WorkerRecoveryResource(1,w,pick),"AI does not fall back to allied starting patch when own wood exhausted");resources[20*192+96]=2;
 Check(WorkerRecoveryReplacement(1,w,pick)&&w.kind==2&&pick.x==96,"AI switches material in own district after old kind depleted");
 printf("PASS %d worker recovery checks. Native movement/harvesting acceptance requires gameplay validation.\n",checks);return 0;
}
