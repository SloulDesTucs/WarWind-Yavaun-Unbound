#include "ReplayAiCausal-Protocol.h"
// Resume a known gathering job after the native worker drops to genuine idle.
// Human jobs remain explicit. Idle basic AI workers may find nearby visible resources.
struct WorkerRecoveryIntent {int id,ext,owner,type,kind,cancelled,attempts,hp;Point anchor,tried;U32 idleSince,retryAt,hurtUntil;};
static WorkerRecoveryIntent workerRecovery[255];static U32 workerRecoveryFrame;
static U8 workerDepleted[8][2][192*192];
static void ResetWorkerRecovery(){memset(workerRecovery,0,sizeof(workerRecovery));memset(workerDepleted,0,sizeof(workerDepleted));workerRecoveryFrame=0;}
static bool WorkerResourceVisible(int owner,Point p){return owner>=1&&owner<=8&&Inside(p)&&Native(0x42aa9c,owner-1,1,p.x/2,p.y/2)!=0;}
static bool WorkerKnownDepleted(int owner,Point p,int kind){
 if(owner<1||owner>8||kind<1||kind>2||!Inside(p))return false;
 U8& remembered=workerDepleted[owner-1][kind-1][p.y*192+p.x];
 if(WorkerResourceVisible(owner,p))remembered=Tree(p,kind)?0:1;
 return remembered!=0;
}
static bool WorkerRecoveryControlled(int owner){
#ifdef AI_LEADER_LOSS_POLICY
 if(owner>=1&&owner<=8&&owner!=*(U8*)0x4b342c&&aiOrphan[owner].phase)return false;
#endif
 return owner>=1&&owner<=8&&(owner==*(U8*)0x4b342c||((GoalRunning()||LastStandRunning())&&AiPlayer(owner)));}
static bool WorkerRecoveryValid(int id){return Worker(id)&&Word(Thing(id),2)>0&&WorkerRecoveryControlled(Thing(id)[24])&&(Flags(Thing(id))&0x80)&&!(Flags(Thing(id))&0x200024);}
static WorkerRecoveryIntent& WorkerRecoveryWatch(int id){
 WorkerRecoveryIntent&w=workerRecovery[Word(Thing(id),2)];U8*t=Thing(id);
 if(w.id!=id||w.ext!=Word(t,2)||w.owner!=t[24]||w.type!=t[0]){w=WorkerRecoveryIntent{};w.id=id;w.ext=Word(t,2);w.owner=t[24];w.type=t[0];w.hp=Word(Unit(id),16);}
 return w;
}
static void WorkerRecoveryNewOrder(int id,int action,int tile){
 if(!WorkerRecoveryValid(id))return;WorkerRecoveryIntent&w=WorkerRecoveryWatch(id);
 w.kind=0;w.cancelled=1;w.idleSince=w.retryAt=0;w.attempts=0;
 if((action==7||action==8)&&tile>=0&&tile<192*192){w.kind=action==7?1:2;w.anchor={(short)(tile%192),(short)(tile/192)};w.cancelled=0;}
 else ++VehicleGatherStats[226];
}
static bool WorkerRecoveryBusy(int id){
 if(TacticsManaged(id)||YieldSlot(id)>=0)return true;
 for(int i=0;i<100;++i)if(jobs[i].stage&&(jobs[i].worker==id||jobs[i].vehicle==id))return true;
 return false;
}
struct WorkerResourceDistrict{Point home,allies[8];int count;bool own;};
static WorkerResourceDistrict WorkerRecoveryDistrict(int owner,Point from){
 WorkerResourceDistrict d={};int best=0x7fffffff,allyBest[9];for(int p=0;p<9;++p)allyBest[p]=0x7fffffff;Point ally[9]={};
 for(int id=1;id<2048;++id){U8*t=Thing(id);int p=t[24],ext=Word(t,2);
  if(t[1]!=1||t[0]>=24||p<1||p>8||ext<1||ext>=200||*(U8*)(0x4b5e4c+t[0]*24)!=0||!Word((U8*)(0x503f28+ext*7),2))continue;
  int value=Distance(from,Pos(id));if(p==owner&&value<best){best=value;d.home=Pos(id);d.own=true;}
  else if(p!=owner&&GoalAllied(owner,p)&&value<allyBest[p]){allyBest[p]=value;ally[p]=Pos(id);}
 }
 // Before Courthouses exist, use living leaders as home anchors.
 if(!d.own)for(int id=1;id<2048;++id)if(GoalLeader(id)&&Thing(id)[24]==owner){d.home=Pos(id);d.own=true;break;}
 for(int id=1;id<2048;++id)if(GoalLeader(id)){int p=Thing(id)[24];if(p>=1&&p<=8&&p!=owner&&GoalAllied(owner,p)&&allyBest[p]==0x7fffffff){allyBest[p]=Distance(from,Pos(id));ally[p]=Pos(id);}}
 for(int p=1;p<=8;++p)if(allyBest[p]!=0x7fffffff)d.allies[d.count++]=ally[p];return d;
}
static bool WorkerRecoveryOwnArea(const WorkerResourceDistrict&d,Point p){
 if(!d.own)return true;int own=Distance(d.home,p);for(int n=0;n<d.count;++n){int other=Distance(d.allies[n],p);if(other<=32*32&&other<own)return false;}return true;
}
// Keep AI workers from selecting the same explicit resource node. Earlier
// worker slots retain the claim; later workers are redirected to another
// visible, reachable node of the same kind.
static bool WorkerHarvestInProgress(int,int);
// Resource deposits can occupy adjacent harvest tiles. Treat immediately
// touching tiles of the same resource kind as one claim so neighboring workers
// spread to another deposit tile instead of stacking on the same patch.
static bool WorkerRecoverySameNode(Point a,Point b){
 int dx=Abs((int)a.x-(int)b.x),dy=Abs((int)a.y-(int)b.y);return dx<=1&&dy<=1;
}
static bool WorkerRecoveryNodeClaimed(int owner,int kind,Point p,int exceptExt,bool newOrder=false){
 for(int ext=1;ext<255;++ext){if(ext==exceptExt)continue;WorkerRecoveryIntent&w=workerRecovery[ext];
   int id=Word((U8*)(0x4ea7a0+ext*120),0);if(id<=0||id>=2048||!WorkerRecoveryValid(id)||Word(Thing(id),2)!=ext||!GoalAllied(owner,Thing(id)[24]))continue;
   // Keep the explicit resource claim while the worker carries a load back to
   // its drop-off. Otherwise another worker can be assigned the same patch
   // during that delivery trip. Task 9 is native resource delivery.
   int task=Unit(id)[21];if(task!=(kind==1?7:8)&&task!=9&&task!=0&&task!=1)continue;
  bool same=w.id==id&&!w.cancelled&&w.kind==kind&&WorkerRecoverySameNode(w.anchor,p);
  ReplayWorkAnchor&a=replayWorkAnchor[id];if(!same&&a.known&&a.generation==replayEntityGeneration[id]&&a.kind==kind)same=WorkerRecoverySameNode(Point{(short)(a.tile%192),(short)(a.tile/192)},p);
  if(same&&(newOrder||Thing(id)[24]!=owner||ext<exceptExt))return true;
 }
 return false;
}
static bool WorkerRecoveryResource(int id,WorkerRecoveryIntent&w,Point&out){
 Point from=Pos(id);int best=0x7fffffff;bool found=false,ai=AiPlayer(w.owner);WorkerResourceDistrict district={};if(ai)district=WorkerRecoveryDistrict(w.owner,from);
 // First preserve the requested patch; then search a wider local route.
 for(int pass=0;pass<(AiPlayer(w.owner)?3:2)&&!found;++pass){Point center=ai&&district.own?(pass==1?from:district.home):(pass?from:w.anchor);int radius=ai&&district.own?(pass==2?64:32):(pass==2?64:pass?32:8);
  for(int dy=-radius;dy<=radius;++dy)for(int dx=-radius;dx<=radius;++dx){Point p={(short)(center.x+dx),(short)(center.y+dy)};
   if(!Inside(p)||(w.attempts&&p.x==w.tried.x&&p.y==w.tried.y)||!Tree(p,w.kind)||!WorkerResourceVisible(w.owner,p))continue;
   if(ai&&WorkerRecoveryNodeClaimed(w.owner,w.kind,p,Word(Thing(id),2)))continue;
   if(ai&&!WorkerRecoveryOwnArea(district,p))continue;
   workerDepleted[w.owner-1][w.kind-1][p.y*192+p.x]=0;
   int score=Distance(from,p)+(ai&&district.own?Distance(district.home,p)*2:pass?0:Distance(w.anchor,p)*4);
   if(score>=best||!Native(0x48198c,from.x,from.y,p.x,p.y))continue;
   best=score;out=p;found=true;
  }
 }return found;
}
static bool WorkerRecoveryReplacement(int id,WorkerRecoveryIntent&w,Point&out){
 if(WorkerRecoveryResource(id,w,out))return true;if(!AiPlayer(w.owner))return false;
 int prior=w.kind;w.kind=prior==1?2:1;
 if(WorkerRecoveryResource(id,w,out))return true;w.kind=prior;return false;
}
// Native harvest timers are kinds 2 (wood) and 3 (crystal). Their completion
// bits live in Thing+20, separately from the object flags at Thing+16.
static bool WorkerHarvestInProgress(int id,int kind){
 int timerKind=kind==1?2:3;if(*(U32*)(Thing(id)+20)&(1u<<timerKind))return true;
 int count=*(int*)0x4b3ae4;if(count<0||count>750)return false;
 for(int n=1;n<=count;++n){U8*q=(U8*)(0x5425b8+n*9);if((Word(q,0)&0x7ff)==id&&q[7]==timerKind&&Word(q,3))return true;}
 return false;
}
static void WorkerRecoveryTick(U32 frame){
 if(*(U8*)0x650000)return;
 if(frame<workerRecoveryFrame)ResetWorkerRecovery();
 if(frame-workerRecoveryFrame<16)return;workerRecoveryFrame=frame;
 for(int ext=1;ext<255;++ext){int id=Word((U8*)(0x4ea7a0+ext*120),0);
  if(!WorkerRecoveryValid(id)||Word(Thing(id),2)!=ext){workerRecovery[ext]=WorkerRecoveryIntent{};continue;}
  WorkerRecoveryIntent&w=WorkerRecoveryWatch(id);U8*u=Unit(id);int task=u[21],hp=Word(u,16);
  if(hp<w.hp)w.hurtUntil=frame+16*8;w.hp=hp;
  if(w.cancelled){if(task!=7&&task!=8&&task!=9)w.cancelled=0;continue;}
  if(WorkerRecoveryBusy(id)){ReplayAiWorkerRecovery(id,3,w.kind,w.anchor);w.idleSince=0;continue;}
  if(task==7||task==8){
   int kind=task==7?1:2;
   // +12/+14 can be the standing/approach tile, not the harvested node.
   // Keep a known explicit node; never infer depletion from bare ground under a worker.
   Point resource=w.kind==kind?w.anchor:Point{(short)Word(u,12),(short)Word(u,14)};
   if(AiPlayer(w.owner)&&w.kind==kind&&WorkerRecoveryNodeClaimed(w.owner,kind,w.anchor,ext)&&!Word(u,22)&&!Word(u,24)&&frame>=w.hurtUntil&&frame>=w.retryAt){
    ReplayAiWorkerRecovery(id,15,kind,w.anchor);Point candidate;w.retryAt=frame+16*5;
    if(WorkerRecoveryReplacement(id,w,candidate)){ReplayAiWorkerRecovery(id,6,w.kind,candidate);w.anchor=w.tried=candidate;w.attempts=0;Order(id,w.kind==1?7:8,candidate);++VehicleGatherStats[227];}
    else {ReplayAiWorkerRecovery(id,7,kind,w.anchor);++VehicleGatherStats[225];}
    w.idleSince=0;continue;
   }
   if(WorkerHarvestInProgress(id,kind)){ReplayAiWorkerRecovery(id,4,kind,resource);w.idleSince=0;continue;}
   if(w.kind!=kind&&!Tree(resource,kind)){w.idleSince=0;continue;}
   bool carrying=Word(u,22)||Word(u,24);
   if(Inside(resource)&&(w.attempts<3||carrying)){w.kind=kind;w.anchor=resource;}
   // A carried load still belongs to native delivery. Otherwise avoid a site
   // the clan has seen exhausted, even if the worker is still walking there.
   bool foreign=AiPlayer(w.owner)&&!WorkerRecoveryOwnArea(WorkerRecoveryDistrict(w.owner,Pos(id)),resource);
   if(!carrying&&Inside(resource)&&(WorkerKnownDepleted(w.owner,resource,kind)||foreign)&&frame>=w.retryAt&&frame>=w.hurtUntil){
    ReplayAiWorkerRecovery(id,foreign?14:5,kind,resource);Point candidate;w.retryAt=frame+16*5;
    if(WorkerRecoveryReplacement(id,w,candidate)){ReplayAiWorkerRecovery(id,6,w.kind,candidate);w.anchor=w.tried=candidate;w.attempts=0;Order(id,w.kind==1?7:8,candidate);++VehicleGatherStats[227];}
    else {ReplayAiWorkerRecovery(id,7,kind,resource);++VehicleGatherStats[225];}
   }
   w.idleSince=0;if(carrying)w.attempts=0;continue;
  }
  if(task==9){ReplayAiWorkerRecovery(id,8,w.kind,w.anchor);w.idleSince=0;w.attempts=0;continue;} // Native delivery owns carried resources.
  if(task){w.kind=0;w.idleSince=0;continue;}
  if(!w.kind&&AiPlayer(w.owner)&&Thing(id)[0]%10==3&&!Word(u,2)&&!*(U32*)(u+4)&&!*(U32*)(u+8)&&!Word(u,22)&&!Word(u,24)&&!(Flags(Thing(id))&2)&&frame>=w.hurtUntil){
   if(!w.idleSince){w.idleSince=frame;continue;}
   if(frame-w.idleSince<16*4||frame<w.retryAt)continue;
   Point selected;int kind=0,best=0x7fffffff;w.anchor=Pos(id);w.attempts=0;
   for(int k=1;k<=2;++k){w.kind=k;Point candidate;if(WorkerRecoveryResource(id,w,candidate)){int d=Distance(Pos(id),candidate);if(d<best){best=d;selected=candidate;kind=k;}}}
   w.kind=kind;w.retryAt=frame+16*5;w.idleSince=0;
   if(kind){ReplayAiWorkerRecovery(id,10,kind,selected);w.anchor=w.tried=selected;Order(id,kind==1?7:8,selected);++VehicleGatherStats[224];}else ReplayAiWorkerRecovery(id,11,0,w.anchor);
   continue;
  }
  if(!w.kind||*(U32*)(u+4)||*(U32*)(u+8)||Word(u,2)||Word(u,22)||Word(u,24)||(Flags(Thing(id))&2)||frame<w.hurtUntil){w.idleSince=0;continue;}
  if(!w.idleSince){w.idleSince=frame;continue;}
  if(frame-w.idleSince<64||frame<w.retryAt)continue;
  Point candidate;bool found=WorkerRecoveryReplacement(id,w,candidate);w.retryAt=frame+16*5;w.idleSince=0;
  if(found){ReplayAiWorkerRecovery(id,12,w.kind,candidate);if(AiPlayer(w.owner))w.anchor=candidate;w.tried=candidate;Order(id,w.kind==1?7:8,candidate);++VehicleGatherStats[224];}
  else {ReplayAiWorkerRecovery(id,13,w.kind,w.anchor);++VehicleGatherStats[225];}
  if(++w.attempts>=3)w.kind=0;
 }
}
