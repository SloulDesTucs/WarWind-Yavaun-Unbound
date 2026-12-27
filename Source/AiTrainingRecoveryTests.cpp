#include <windows.h>
#include <stdio.h>
#include <string.h>
#include <stdlib.h>
typedef unsigned char U8;typedef unsigned short U16;typedef unsigned U32;struct Point{short x,y;};
static U8*Thing(int id){return(U8*)(0x5044a0+id*124);}static U16&Word(U8*p,int n){return*(U16*)(p+n);}static U32&Flags(U8*p){return*(U32*)(p+16);}static U8*Unit(int id){return(U8*)(0x4ea7a0+Word(Thing(id),2)*120);}static Point Pos(int id){return*(Point*)(Thing(id)+4);}static int Abs(int x){return x<0?-x:x;}static int Distance(Point a,Point b){int x=a.x-b.x,y=a.y-b.y;return x*x+y*y;}static bool Inside(Point p){return(unsigned)p.x<192&&(unsigned)p.y<192;}
static bool active=true,reserved[2048],managed[2048],freeGround=true,reachable=true,nativeCanTrain=true;
static bool GoalUnit(int id){return id>0&&id<2048&&Thing(id)[1]==2&&Word(Thing(id),2)>0&&Word(Thing(id),2)<255&&Word(Unit(id),0)==id&&Word(Unit(id),16)>0;}
static bool GoalLeader(int id){return GoalUnit(id)&&Thing(id)[0]>=12&&Thing(id)[0]<=42&&(Thing(id)[0]-12)%10==0;}
static bool AiPlayer(int p){return active&&p>=1&&p<=8&&p!=*(U8*)0x4b342c&&(*(U8*)(0x544194+(p-1)*257)&8)&&!(*(U8*)(0x544194+(p-1)*257)&0x14);}
static int AiRole(int id){return GoalUnit(id)&&(Flags(Thing(id))&0x80)&&!(Flags(Thing(id))&0x200024)&&Thing(id)[0]>=12&&Thing(id)[0]<=51?(Thing(id)[0]-12)%10+1:0;}
static bool AiCombat(int id){int r=AiRole(id);return r==4||r>=7;}
static bool AllyRequestedUnit(int id,U32){return reserved[id];}static bool TacticsManaged(int id){return managed[id];}
struct Seen{int id,code,target;Point dest;};static Seen seen[512];static int calls,checks,queueCalls,eligibilityCalls,queuedActor=20;
static void AiOrder(int id,int code,Point to,int target,U32,int){seen[calls++]={id,code,target,to};if(code==0x59){Unit(id)[21]=0;Word(Unit(id),2)=0;*(U32*)(Unit(id)+4)=0;*(U32*)(Unit(id)+8)=0;}else Unit(id)[21]=1;}
static int Native(U32 fn,int a,int d=0,int b=0,int c=0){if(fn==0x425568)return freeGround;if(fn==0x48198c)return reachable;if(fn==0x47a32c){++eligibilityCalls;return nativeCanTrain;}if(fn==0x474cb4){++queueCalls;*(U16*)(0x587b54+a*0x7628+d*11)=(U16)queuedActor;return 1;}return 0;}
#include "AiProduction-Source.h"
static void Check(bool ok,const char*name){++checks;if(!ok){printf("FAIL %s\n",name);ExitProcess(1);}}
static void Obj(int id,int owner,int type,int x,int y,int ext=0){if(!ext)ext=id;U8*t=Thing(id);t[0]=(U8)type;t[1]=2;t[24]=(U8)owner;Word(t,2)=(U16)ext;*(Point*)(t+4)={(short)x,(short)y};Flags(t)=0x80;Word(Unit(id),0)=(U16)id;Word(Unit(id),16)=100;}
static void Reset(){memset((void*)0x4ea7a0,0,255*120);memset((void*)0x5044a0,0,2048*124);memset((void*)0x5440f8,0,12*257);memset((void*)0x580a80,0,8*0x7628);memset((void*)0x5425b8,0,751*9);*(int*)0x4b3ae4=0;memset(aiTraining,0,sizeof(aiTraining));AiTrainingRecoveryReset();memset(reserved,0,sizeof(reserved));memset(managed,0,sizeof(managed));calls=queueCalls=eligibilityCalls=0;active=freeGround=reachable=nativeCanTrain=true;queuedActor=20;*(U8*)0x4b342c=1;*(U8*)(0x544194+257)=8;*(U8*)(0x544122+257)=2;Obj(100,2,32,20,20);}
static void Trip(){Obj(20,2,33,144,26);Unit(20)[21]=27;Obj(21,2,34,145,26);}
static void Samples(int p,int count,U32 base=1000){for(int n=0;n<=count;++n)AiTrainingRecoveryTick(p,base+n*64);}
static void Timer(int id,int kind=12){*(int*)0x4b3ae4=1;U8*t=(U8*)(0x5425b8+9);Word(t,0)=(U16)id;Word(t,3)=100;t[7]=(U8)kind;}
static void LoadSave(const char*path){FILE*f=fopen(path,"rb");Check(f!=0,"ending save available");fseek(f,0,SEEK_END);long size=ftell(f);rewind(f);U8*b=(U8*)malloc(size);Check(fread(b,1,size,f)==(unsigned)size,"ending save read");fclose(f);int off=10;for(int i=0;i<=13;++i){U32 width=*(U32*)(b+off),n=*(U32*)(b+off+4);off+=8;U32 bytes=width*n;Check(off+bytes<=(U32)size,"ending save block bounds");void*dest=i==4?(void*)0x5044a0:i==5?(void*)0x4ea7a0:i==13?(void*)0x5440f8:0;if(dest)memcpy(dest,b+off,bytes);off+=bytes;}free(b);}
int main(int argc,char**argv){if(VirtualAlloc((void*)0x400000,0x260000,0x3000,PAGE_EXECUTE_READWRITE)!=(void*)0x400000)return 77;
 Reset();Trip();Samples(2,7);Check(calls==0,"short stationary approaches preserved");AiTrainingRecoveryTick(2,1512);Check(calls==1&&seen[0].id==21&&seen[0].code==1&&seen[0].target==0,"idle specialist blocker yields through ground movement without friendly attack target");Check(Unit(20)[21]==27&&Word(Unit(20),16)==100,"first relief preserves trainee and health");for(int n=9;n<=16;++n)AiTrainingRecoveryTick(2,1000+n*64);Check(calls==2&&seen[1].id==20&&seen[1].code==0x59,"second bounded no-progress interval releases unstarted training for native retry");
 Reset();Trip();Timer(20);Samples(2,40);Check(calls==0&&Unit(20)[21]==27,"real training timer protects stationary paid trainee");Check(AiTrainingTimer(20),"training timer detected independently of approach task");
 Reset();Trip();*(U32*)(Thing(20)+20)=1u<<12;Samples(2,40);Check(calls==0,"completed-pending training flag protects deferred native conversion");
 Reset();Trip();AiTrainingRecoveryTick(2,1000);AiTrainingRecoveryTick(2,1000000);Check(calls==0&&aiTrainingTrips[20].samples==1&&aiTrainingTrips[20].still==64,"large frame jump contributes one bounded observation");
 Reset();Trip();for(int n=0;n<40;++n){*(Point*)(Thing(20)+4)={(short)(140+n%2),26};AiTrainingRecoveryTick(2,1000+n*64);}Check(calls==0,"moving trainee is never called stationary");
 Reset();Trip();managed[21]=true;Samples(2,8);Check(calls==1&&seen[0].id==20&&seen[0].code==0x59,"Guard or Patrol blocker is preserved while stuck trainee is released");
 Reset();Trip();reserved[21]=true;Samples(2,8);Check(calls==1&&seen[0].id==20,"explicit allied-request blocker is not moved");
 Reset();Trip();Timer(21,11);Samples(2,8);Check(calls==1&&seen[0].id==20,"research work timer protects apparently idle blocker");
 Reset();Trip();Word(Unit(21),22)=1;Samples(2,8);Check(calls==1&&seen[0].id==20,"carried resources protect idle delivery unit");
 Reset();Trip();*(U32*)(Unit(21)+4)=1234;Samples(2,8);Check(calls==1&&seen[0].id==20,"queued path protects blocker");
 Reset();Trip();freeGround=false;Samples(2,8);Check(calls==1&&seen[0].id==20,"no walkable nearby vacancy never teleports or moves blocker");
 Reset();Trip();reserved[20]=true;Samples(2,40);Check(calls==0,"requested trainee untouched");
 Reset();Trip();Flags(Thing(20))=0;Samples(2,40);Check(calls==0,"unhired visitors never recovered as trainees");
 Reset();Trip();*(U8*)0x4b342c=2;Samples(2,40);Check(calls==0,"local human units never commandeered");
 Reset();Trip();active=false;Samples(2,40);Check(calls==0,"campaign or inactive shared policy excluded");
 Reset();Trip();Samples(2,7);Thing(20)[0]=36;AiTrainingRecoveryTick(2,1512);Check(calls==0&&aiTrainingTrips[20].samples==0,"class change invalidates old stationary watch");
 Reset();Trip();aiTraining[2]={1000,20,20,33,14};Check(AiTrainingHeld(2,1100),"unstarted training lease initially protects assignment");Check(!AiTrainingHeld(2,1480),"approach task without timer no longer holds lease for120 seconds");Timer(20);aiTraining[2]={1000,20,20,33,14};Check(AiTrainingHeld(2,5000),"actual training outlives lease timeout safely");
 Reset();for(int i=20;i<25;++i)Obj(i,2,33,20+i,20);Obj(1,2,36,20,20);Obj(2,2,37,21,20);Check(!AiQueueAllowed(2,12)&&AiQueueAllowed(2,13),"two scouts without army block further non-Tha scout training but permit promotion");Obj(3,2,38,22,20);Obj(4,2,40,23,20);Check(!AiQueueAllowed(2,12),"two combat troops no longer disable the continuing scout quota");for(int i=5;i<9;++i)Obj(i,2,38,22+i,20);Check(AiQueueAllowed(2,12),"a larger six-troop army permits a third reconnaissance scout");
 Reset();for(int i=20;i<25;++i)Obj(i,2,13,20+i,20);Obj(1,2,16,20,20);Obj(2,2,16,21,20);*(U8*)(0x544122+257)=0;Check(AiQueueAllowed(2,12),"Tha'Roon combat scout composition preserved");
 Reset();Obj(1,2,36,20,20);Obj(2,2,36,21,20);Word(Unit(100),16)=0;Check(AiQueueAllowed(2,12),"leader-loss fallback keeps legal scout conversion option");
 Reset();for(int i=20;i<24;++i)Obj(i,2,33,20+i,20);Check(!AiQueueAllowed(2,12)&&!AiQueueAllowed(2,14)&&!AiQueueAllowed(2,16)&&AiQueueAllowed(2,11)&&AiQueueAllowed(2,17),"native queues retain four gatherers while construction specialist and promotions stay legal");AiMilitaryProduction(2,1000,8,0,10000);Check(queueCalls==0,"four basic gatherers are preserved even if total workers includes specialists");Obj(24,2,33,44,20);AiMilitaryProduction(2,1000,8,0,10000);Check(queueCalls==1,"fifth basic gatherer can enter paid native training");Unit(24)[21]=27;Check(!AiQueueAllowed(2,16),"an already committed trainee cannot fund a second conversion from the same five workers");
 Reset();Obj(10,2,38,20,20);Obj(11,2,38,21,20);for(int i=20;i<24;++i)Obj(i,2,40,22+i,20);AiMilitaryProduction(2,1000,0,6,10000);Check(queueCalls==1,"elite caster promotion can proceed without consuming gathering workforce");
 if(argc==2){Reset();LoadSave(argv[1]);*(U8*)0x4b342c=1;Check(Unit(221)[21]==27&&Unit(217)[21]==27&&Pos(103).x==145&&Pos(103).y==26,"real P4 end state reproduces queued warriors and entrance specialist");Samples(4,8,24269);Check(calls==1&&seen[0].id==103&&seen[0].target==0,"real ending-save entrance specialist receives safe ground relief");}
 printf("PASS %d training approach, composition and reserve checks\n",checks);return 0;
}
