#include "AllyRequests-Protocol.h"
extern "C" {AllyRequestControl AllyRequests={0x41525757,1};}
static U32 allyUntil[2048];static U8 allyOwners[2048];
struct AllyLatestUnit{U16 id,ext,target;U8 owner,type,task;};
static AllyLatestUnit allyLatest[6];static U32 allyLatestSerial;
static void AllyForgetOrder(int id){for(int i=0;i<6;++i)if(allyLatest[i].id==id)allyLatest[i].id=0;}
static bool AllyRequestedUnit(int id,U32 frame);
static void AllyCancelUnits(U32 frame){
 for(int i=0;i<6;++i){AllyLatestUnit a=allyLatest[i];if(!a.id)continue;U8*t=Thing(a.id);
  if(t[1]==2&&t[0]==a.type&&t[24]==a.owner&&Word(t,2)==a.ext&&a.ext>0&&a.ext<255&&Word(Unit(a.id),0)==a.id&&Word(Unit(a.id),16)>0&&AllyRequestedUnit(a.id,frame)){
   if(Unit(a.id)[21]==a.task&&Word(Unit(a.id),2)==a.target)Stop(a.id);
   allyUntil[a.id]=0;
  }allyLatest[i].id=0;
 }allyLatestSerial=0;
}
static bool AllyRequestedUnit(int id,U32 frame){return id>0&&id<2048&&allyUntil[id]>frame&&Thing(id)[24]==allyOwners[id];}
static void AllyRequestsReset(){memset(allyLatest,0,sizeof(allyLatest));allyLatestSerial=0;memset(allyUntil,0,sizeof(allyUntil));memset(allyOwners,0,sizeof(allyOwners));AllyRequests.enabled=AllyRequests.allies=AllyRequests.serial=AllyRequests.consumed=AllyRequests.status=AllyRequests.assigned=0;}
static bool AllyAvailableFighter(int id,int player,U32 frame){
 U8*t=Thing(id);if(t[1]!=2||t[24]!=player||t[0]>70||Worker(id)||t[0]==12||t[0]==22||t[0]==32||t[0]==42||Flags(t)&0x200024||AllyRequestedUnit(id,frame))return false;
 unsigned ext=Word(t,2);if(ext==0||ext>=255||Word(Unit(id),0)!=id||!Word(Unit(id),16)||Unit(id)[21]!=0)return false;
 int role=*(U8*)(0x4b3c38+t[0]*32);return role>=5&&role<=13;
}
static void AllyRequestsTick(U32 frame){
 bool enabled=(GoalRunning()||lastStandEnabled)&&*(U32*)0x4b66ec==1&&*(U32*)0x612550==1;
 int local=*(U8*)0x4b342c;AllyRequests.enabled=enabled&&local>=1&&local<=8;AllyRequests.local=local;AllyRequests.frame=frame;
 U32 mask=0;if(AllyRequests.enabled)for(int p=1;p<=8;++p)if(p!=local&&GoalAllied(local,p)){
  for(int id=1;id<2048;++id)if(Thing(id)[24]==p&&(Thing(id)[1]==1||(Thing(id)[1]==2&&Word(Thing(id),2)>0&&Word(Thing(id),2)<255&&Word(Unit(id),0)==id&&Word(Unit(id),16)>0))){mask|=1u<<(p-1);break;}}
 AllyRequests.allies=mask;U32 serial=AllyRequests.serial;if(serial==AllyRequests.consumed)return;
 // Copy the request once; UI publishes serial last on the same game thread.
 int player=AllyRequests.ally,kind=AllyRequests.kind;Point destination={(short)AllyRequests.x,(short)AllyRequests.y};
 AllyRequests.consumed=serial;AllyRequests.assigned=0;
 if(!AllyRequests.enabled){AllyRequests.status=7;return;}
 if(kind==4){if(AllyRequests.x==allyLatestSerial)AllyCancelUnits(frame);AllyRequests.status=8;return;}
 if(player<1||player>8||!(mask&(1u<<(player-1)))){AllyRequests.status=3;return;}
 if((kind!=0&&kind!=2)||AllyRequests.x>=192||AllyRequests.y>=192){AllyRequests.status=6;return;}
 U8 flags=*(U8*)(0x544194+(player-1)*257);if(!(flags&8)||(flags&0x14)){AllyRequests.status=4;return;}
 int candidates[255],count=0;for(int id=1;id<2048&&count<255;++id)if(AllyAvailableFighter(id,player,frame))candidates[count++]=id;
 int needed=kind==0?1:3;
 int target=0,threats=0,best=0x7fffffff;
 for(int id=1;id<2048;++id){U8*t=Thing(id);if(t[1]!=2||t[24]<1||t[24]>8||GoalAllied(player,t[24])||!GoalSpotted(player,id))continue;
  unsigned ext=Word(t,2);if(ext==0||ext>=255||Word(Unit(id),0)!=id||!Word(Unit(id),16))continue;
  int distance=Distance(destination,Pos(id));if(distance<=144)++threats;if(distance<best){target=id;best=distance;}}
 if(kind!=0&&threats>=needed)needed=threats+1;
 if(count<needed||needed>6||(kind==2&&count<=needed)){AllyRequests.status=5;return;}
 int send=kind==0?1:count/2;if(send<needed)send=needed;if(send>6)send=6;if(send<needed){AllyRequests.status=5;return;}
 memset(allyLatest,0,sizeof(allyLatest));allyLatestSerial=serial;
 for(int n=0;n<send;++n){int pick=-1,closestDistance=0x7fffffff;for(int i=0;i<count;++i)if(candidates[i]){int distance=Distance(Pos(candidates[i]),destination);if(distance<closestDistance){closestDistance=distance;pick=i;}}
  if(pick<0)break;int id=candidates[pick];candidates[pick]=0;allyOwners[id]=(U8)player;allyUntil[id]=frame+16*30;
  if(kind==2&&target&&best<=144)Order(id,1,Pos(target),target);else Order(id,7,destination);
  allyLatest[n]={(U16)id,Word(Thing(id),2),Word(Unit(id),2),(U8)player,Thing(id)[0],Unit(id)[21]};
  ++AllyRequests.assigned;
 }AllyRequests.status=AllyRequests.assigned?2:5;
}
