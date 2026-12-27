#define AI_LEADER_LOSS_POLICY
// A surviving offline AI clan without its leader spends its remaining economy
// on legal native warrior training, then reinforces an allied force.
struct AiOrphanState{U32 progress,request,signature;U16 workers;U8 phase;};
static AiOrphanState aiOrphan[9];
static bool AiOrphanActor(int id,int p){return GoalUnit(id)&&Thing(id)[24]==p&&(Thing(id)[1]!=2||((*(U32*)(Thing(id)+16))&0x80))&&!((*(U32*)(Thing(id)+16))&0x200024)&&Inside(Pos(id));}
static bool AiOrphanWorker(int id,int p){return AiOrphanActor(id,p)&&Thing(id)[1]==2&&(AiRole(id)==2||AiRole(id)==3);}
static bool AiOrphanTraining(int id){int task=Unit(id)[21];return task>=25&&task<=28;}
static bool AiOrphanLeader(int p){for(int id=1;id<2048;++id)if(Thing(id)[24]==p&&GoalLeader(id))return true;return false;}
static int AiOrphanAlly(int p,Point from){
 int selected=0,best=0x7fffffff;
 for(int id=1;id<2048;++id){int owner=Thing(id)[24];if(owner==p||!GoalParticipant(owner)||!GoalAllied(p,owner)||!AiOrphanActor(id,owner))continue;
  int priority=AiCombat(id)?1:GoalLeader(id)?2:3,target=Thing(id)[1]==2?Word(Unit(id),2):0;
  if(AiCombat(id)&&AiEnemy(p,target))priority=0;
  int score=priority*1000000+Distance(from,Pos(id));if(score<best){best=score;selected=id;}}
 if(selected)return selected;
 for(int id=1;id<2048;++id)if(Thing(id)[24]!=p&&GoalAllied(p,Thing(id)[24])&&AiBuilding(id)&&Inside(Pos(id))){int score=Distance(from,Pos(id));if(score<best){best=score;selected=id;}}
 return selected;
}
static void AiOrphanEscort(int p,U32 frame,int anchor,bool training){
 for(int id=1;id<2048;++id)if(AiOrphanActor(id,p)&&!AllyRequestedUnit(id,frame)&&AiReady(id,frame)){
  if(Thing(id)[1]==2&&(AiOrphanTraining(id)||Unit(id)[21]==2||Unit(id)[21]==3))continue;
  if(training&&!AiCombat(id)&&!AiScout(id))continue;
  int local=0,best=0x7fffffff;
  // Scouts and untrainable workers follow; combat units respond to nearby enemies.
  if(AiCombat(id))for(int enemy=1;enemy<2048;++enemy)if(AiEnemy(p,enemy)&&GoalSpotted(p,enemy)){
   int d=Distance(Pos(id),Pos(enemy));if(d<=100&&(!training||Distance(Pos(anchor),Pos(enemy))<=144)&&d<best){best=d;local=enemy;}}
  if(local){if(Word(Unit(id),2)!=local||!Unit(id)[21])AiOrder(id,1,Pos(local),local,frame,training?2:1);continue;}
  int target=training?anchor:AiOrphanAlly(p,Pos(id));
  if(!target||target==id)continue;
  // Refresh a plain ground move toward the friendly anchor. A nonzero
  // friendly target on action 1 would attack it, including allied buildings.
  bool moving=Thing(target)[1]==2&&Unit(target)[21]!=0;
  if(Distance(Pos(id),Pos(target))>25||moving)AiOrder(id,0,Pos(target),0,frame,training?2:4);
 }
}
static bool AiOrphanTick(int p,U32 frame){
 AiOrphanState&s=aiOrphan[p];if(AiOrphanLeader(p)){s=AiOrphanState{};return false;}
 if(!s.phase||frame<s.progress){s=AiOrphanState{};s.phase=1;s.progress=frame;s.workers=0xffff;
  for(int id=1;id<2048;++id)if(AiOrphanWorker(id,p)&&AiRole(id)==2&&!AiOrphanTraining(id)&&Unit(id)[21]!=2&&Unit(id)[21]!=3&&!AllyRequestedUnit(id,frame)){AiOrder(id,0x59,Pos(id),0,frame,4);aiOrders[id]=AiOrderMemory{};}
 }
 int workers=0,basic=0,active=0,anchor=0,army=0;U32 signature=0;
 for(int id=1;id<2048;++id){if(AiOrphanActor(id,p)&&AiCombat(id))++army;if(!AiOrphanWorker(id,p))continue;
  ++workers;if(AiRole(id)==2)++basic;
  if(!anchor||AiOrphanTraining(id))anchor=id;
  if(AiOrphanTraining(id)){++active;signature=signature*33+id+*(U32*)(Thing(id)+4);}
 }
 AiPlayerDiagnostic&debug=AiDiagnostics.player[p-1];debug.credits=*(U32*)(0x544124+(p-1)*257);debug.workers=workers;debug.fighters=army;debug.requests=debug.targets=debug.threat=0;AiDiagnostics.target[p-1]=AiTargetDiagnostic{};
 // Work timers distinguish actual training progress from a permanently pending order.
 int timers=*(int*)0x4b3ae4;if(timers>=0&&timers<=750)for(int n=1;n<=timers;++n){U8*t=(U8*)(0x5425b8+n*9);int id=Word(t,0)&0x7ff;if(t[7]==12&&id&&AiOrphanWorker(id,p))signature=signature*33+Word(t,3)+1;}
 if(workers!=s.workers||signature!=s.signature){s.progress=frame;s.workers=(U16)workers;s.signature=signature;}
 if(s.phase==1){
  int operation=0;
  if(basic){if(Native(0x47a32c,p,14)>0)operation=14;else if(Native(0x47a32c,p,16)>0)operation=16;else if(Native(0x47a32c,p,12)>0)operation=12;}
  bool canTrain=operation!=0;bool stalled=frame-s.progress>=16*120;
  if((!canTrain&&!active)||(!workers)||stalled){s.phase=2;
   if(stalled)for(int id=1;id<2048;++id)if(AiOrphanWorker(id,p)&&AiOrphanTraining(id)&&!AllyRequestedUnit(id,frame)){AiOrder(id,0x59,Pos(id),0,frame,4);aiOrders[id]=AiOrderMemory{};}
  }
  else{
   if(canTrain&&(!s.request||frame<s.request||frame-s.request>=16*15)){
    s.request=frame;U32 bits=operation==14?0x100:operation==16?0x1000:0x400;U32 credits=*(U32*)(0x544124+(p-1)*257);
    debug.requests=bits;AiTraceProduction(p,1,bits,credits,workers,army);
    // Native military operation selects a legal basic worker and normal paid training.
    int pending=*(U16*)(0x587b54+p*0x7628+operation*11);
    if(!pending||!AiOrphanWorker(pending,p)){AiStartTraining(p,operation,frame);
     ++debug.dispatches;AiTraceProduction(p,2,bits,*(U32*)(0x544124+(p-1)*257),workers,army);
    }
   }
   if(anchor)AiOrphanEscort(p,frame,anchor,true);return true;
  }
 }
 int ally=AiOrphanAlly(p,anchor?Pos(anchor):Point{96,96});
 if(!ally)return false; // No allies: retain ordinary scouting/combat without recruitment requests.
 AiOrphanEscort(p,frame,0,false);return true;
}


