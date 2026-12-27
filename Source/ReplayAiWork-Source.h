// Passive causal work probes. Never call pathfinding, resource lookup or AI orders.
// Unit+4/+8 are only reported as presence bits; arbitrary path pointers are not read.
struct ReplayWorkCache {U32 generation,signature;U8 seen;};
struct ReplayWorkAnchor {U32 generation,tile;U8 kind,known;};
struct ReplayWorkTrainingAnchor {U32 generation,tile,identity;U16 ext;U8 action,known;};
static ReplayWorkCache replayWorkCache[2048];
static ReplayWorkAnchor replayWorkAnchor[2048];
static ReplayWorkTrainingAnchor replayWorkTrainingAnchor[2048];
static U32 replayWorkBank[9],replayWorkAt,replayWorkCursor;
static U8 replayWorkBankKnown[9],replayWorkRecoveryReason[2048];
static U32 replayWorkRecoverySignature[2048];
static bool ReplayAiWorkEnabled(){return (ReplayControl.mode==2||ReplayControl.mode==9)&&ReplayOffline();}
static bool ReplayAiWorkUnit(int id){
 if(id<=0||id>=2048)return false;U8*t=Thing(id);int ext=Word(t,2);
 return t[1]==2&&t[24]>=1&&t[24]<=8&&ext>0&&ext<255&&Word(Unit(id),0)==id&&Word(Unit(id),16)>0&&(Flags(t)&0x80)&&!(Flags(t)&0x200024);
}
static U32 ReplayAiWorkPoint(Point p){return (U32)(U16)p.x|((U32)(U16)p.y<<16);}
static U32 ReplayAiWorkAction(int sub,int owner,int task,int flags){return (U32)sub|((U32)owner<<8)|((U32)task<<16)|((U32)flags<<24);}
static void ReplayAiWorkReset(){
 memset(replayWorkCache,0,sizeof(replayWorkCache));memset(replayWorkAnchor,0,sizeof(replayWorkAnchor));memset(replayWorkTrainingAnchor,0,sizeof(replayWorkTrainingAnchor));
 memset(replayWorkBank,0,sizeof(replayWorkBank));memset(replayWorkBankKnown,0,sizeof(replayWorkBankKnown));memset(replayWorkRecoveryReason,0,sizeof(replayWorkRecoveryReason));memset(replayWorkRecoverySignature,0,sizeof(replayWorkRecoverySignature));replayWorkAt=replayWorkCursor=0;
}
static U8* ReplayAiWorkTimer(int id,int first,int last){
 int count=*(int*)0x4b3ae4;if(count<0||count>750)return 0;
 for(int n=1;n<=count;++n){U8*q=(U8*)(0x5425b8+n*9);if((Word(q,0)&0x7ff)==id&&q[7]>=first&&q[7]<=last)return q;}return 0;
}
static void ReplayAiWorkBanks(U32 frame){
 if(!ReplayAiWorkEnabled())return;
 for(int p=1;p<=8;++p){U32 current=*(U32*)(0x544124+(p-1)*257);if(replayWorkBankKnown[p]&&current==replayWorkBank[p])continue;
  U32 old=replayWorkBankKnown[p]?replayWorkBank[p]:current,sign=!replayWorkBankKnown[p]?0:current>old?1:2;
  U32 group=ReplayCausalBegin(4,p,0);if(!group)return;
  ReplayEvent e={31,frame,(U32)p,sign,old,current,current>old?current-old:old-current,group};ReplayAppend(e);
  replayWorkBank[p]=current;replayWorkBankKnown[p]=1;
 }
}
// Call after the canonical context-1 order observation. This remembers only
// an explicit 7/8 gather tile; Unit+12/+14 alone do not identify a resource node.
static void ReplayAiWorkOrder(int id,int action,int tile){
 if(!ReplayAiWorkEnabled()||!ReplayAiWorkUnit(id))return;
 ReplayWorkAnchor&a=replayWorkAnchor[id];
 if((action==7||action==8)&&tile>=0&&tile<192*192){a.generation=replayEntityGeneration[id];a.kind=action==7?1:2;a.tile=(U32)tile;a.known=1;}
 else a.known=0;
 ReplayWorkTrainingAnchor&t=replayWorkTrainingAnchor[id];
 if(action>=129&&action<=132&&tile>=0&&tile<192*192){t.generation=replayEntityGeneration[id];t.tile=(U32)tile;t.identity=ReplayIdentity(id);t.ext=Word(Thing(id),2);t.action=(U8)action;t.known=1;}
 else t.known=0;
}
static bool ReplayAiWorkTrainingKnown(int id){ReplayWorkTrainingAnchor&a=replayWorkTrainingAnchor[id];return a.known&&a.generation==replayEntityGeneration[id]&&a.identity==ReplayIdentity(id)&&a.ext==Word(Thing(id),2)&&Unit(id)[21]==a.action-104;}
// Optional observer at already-evaluated WorkerRecovery branches. Reason is a
// recorded helper branch, not an inferred native rejection: 3 busy,4 harvesting,
// 5 known-depleted,6 retarget found,7 no retarget,8 delivery,10 idle job found,
// 11 idle job not found. It never performs the lookup a second time.
static void ReplayAiWorkerRecovery(int id,int reason,int kind,Point at){
 if(!ReplayAiWorkEnabled()||!ReplayAiWorkUnit(id)||reason<1||reason>255)return;
 ReplayEntity(id,*(U32*)0x542530);if(!ReplayAiWorkEnabled())return;
 U32 point=Inside(at)?ReplayAiWorkPoint(at):0xffffffffu,sig=ReplayMix(ReplayMix(ReplayIdentity(id),Word(Thing(id),2)),point);sig=ReplayMix(ReplayMix(sig,(U32)kind),replayEntityGeneration[id]);
 if(replayWorkRecoveryReason[id]==reason&&replayWorkRecoverySignature[id]==sig)return;U32 group=ReplayCausalBegin(3,id,reason);if(!group)return;
 ReplayEvent e={30,*(U32*)0x542530,(U32)id,ReplayAiWorkAction(3,Thing(id)[24],kind,16),(U32)reason,point,0,group};ReplayAppend(e);replayWorkRecoveryReason[id]=(U8)reason;replayWorkRecoverySignature[id]=sig;
}
static void ReplayAiWorkOccupants(int id,U32 frame,U32 group){
 int picked[4]={0,0,0,0};Point from=Pos(id);
 for(int n=0;n<4;++n){int best=0,bestDistance=0x7fffffff;
  for(int other=1;other<2048;++other){if(other==id||!ReplayAiWorkUnit(other))continue;bool used=false;for(int k=0;k<n;++k)if(picked[k]==other)used=true;if(used)continue;
   int d=Distance(from,Pos(other));if(d<=8&&d<bestDistance){best=other;bestDistance=d;}}
  if(!best)break;picked[n]=best;ReplayEntity(best,frame);U8*u=Unit(best);int flags=1|(u[21]==0?2:0)|(Thing(best)[24]==Thing(id)[24]?4:0)|((*(U32*)(u+4)||*(U32*)(u+8))?8:0);
  ReplayEvent e={28,frame,(U32)id,ReplayAiWorkAction(1,Thing(best)[24],u[21],flags),(U32)best,*(U32*)(Thing(best)+4),ReplayIdentity(best),group};ReplayAppend(e);
 }
}
static U32 ReplayAiWorkSignature(int id,bool worker,bool training,U8*train,U8*harvest){
 U8*u=Unit(id);U32 h=ReplayMix(2166136261u,ReplayIdentity(id));h=ReplayMix(h,*(U32*)(Thing(id)+4));h=ReplayMix(h,u[21]);h=ReplayMix(h,Word(u,2));h=ReplayMix(h,*(U32*)(u+12));
 h=ReplayMix(h,Word(u,22)|((U32)Word(u,24)<<16));h=ReplayMix(h,(*(U32*)(u+4)?1u:0u)|(*(U32*)(u+8)?2u:0u));h=ReplayMix(h,*(U32*)(Thing(id)+20));
 h=ReplayMix(h,ReplayAiWorkTrainingKnown(id)?replayWorkTrainingAnchor[id].tile:0xffffffffu);
 if(train)h=ReplayMix(h,Word(train,3)|((U32)Word(train,5)<<16));if(harvest)h=ReplayMix(h,Word(harvest,3)|((U32)Word(harvest,5)<<16));
 if(worker){ReplayWorkAnchor&a=replayWorkAnchor[id];bool known=a.known&&a.generation==replayEntityGeneration[id];Point at=known?Point{(short)(a.tile%192),(short)(a.tile/192)}:Point{(short)Word(u,12),(short)Word(u,14)};h=ReplayMix(h,known?a.tile:0xffffffffu);if(Inside(at))h=ReplayMix(h,*(U16*)(0x4f1f28+(at.y*192+at.x)*2));}
 return h;
}
// Bank deltas are cheap transition observations at every invocation. Work groups
// are bounded to 24 changed actors per 16 actual callbacks, round-robin. Force
// captures all eligible actors (load/full snapshot/stop); no duration is inferred.
static void ReplayAiWorkSnapshot(U32 frame,bool force=false){
 if(!ReplayAiWorkEnabled())return;ReplayAiWorkBanks(frame);
 if(!force&&replayCallbacks>=replayWorkAt&&replayCallbacks-replayWorkAt<16)return;replayWorkAt=replayCallbacks;
 int emitted=0,start=force?1:(int)replayWorkCursor+1;if(start<1||start>=2048)start=1;
 for(int n=0;n<2047;++n){int id=1+(start-1+n)%2047;replayWorkCursor=(U32)id;
  if(!ReplayAiWorkUnit(id))continue;U8*u=Unit(id);int task=u[21];bool training=task>=25&&task<=28,worker=Worker(id);if(!worker&&!training)continue;
  if(replayWorkTrainingAnchor[id].known&&!ReplayAiWorkTrainingKnown(id))replayWorkTrainingAnchor[id].known=0;
  U8*train=training?ReplayAiWorkTimer(id,12,12):0,*harvest=worker?ReplayAiWorkTimer(id,2,3):0;
  U32 signature=ReplayAiWorkSignature(id,worker,training,train,harvest);ReplayWorkCache&cache=replayWorkCache[id];
  if(!force&&cache.seen&&cache.generation==replayEntityGeneration[id]&&cache.signature==signature)continue;
  U32 group=ReplayCausalBegin(training?2:3,id,task);if(!group)return;
  cache.generation=replayEntityGeneration[id];cache.signature=signature;cache.seen=1;
  int owner=Thing(id)[24];Point destination={(short)Word(u,12),(short)Word(u,14)};int path=(*(U32*)(u+4)?1:0)|(*(U32*)(u+8)?2:0);
  if(training){bool explicitTile=ReplayAiWorkTrainingKnown(id);U32 requested=explicitTile?replayWorkTrainingAnchor[id].tile:0;Point approach=explicitTile?Point{(short)(requested%192),(short)(requested/192)}:destination;
   int flags=path|(train?4:0)|((*(U32*)(Thing(id)+20)&(1u<<12))?8:0)|(Inside(approach)?16:0)|32|(explicitTile?64:0);
   ReplayEvent base={28,frame,(U32)id,ReplayAiWorkAction(0,owner,task,flags),Word(u,2),*(U32*)(Thing(id)+4),Inside(approach)?ReplayAiWorkPoint(approach):0xffffffffu,group};ReplayAppend(base);
   if(train){ReplayEvent timer={28,frame,(U32)id,ReplayAiWorkAction(2,owner,task,flags),Word(u,2),(U32)Word(train,3)|((U32)Word(train,5)<<16),12,group};ReplayAppend(timer);}
   ReplayAiWorkOccupants(id,frame,group);
  }
  if(worker){
   // A worker undergoing training has two distinct observation families.
   if(training){group=ReplayCausalBegin(3,id,task);if(!group)return;}
   int flags=path|(harvest?4:0)|((Flags(Thing(id))&2)?8:0)|((*(U32*)(Thing(id)+20)&((1u<<2)|(1u<<3)))?16:0);
   ReplayEvent state={29,frame,(U32)id,(U32)owner|((U32)task<<8)|((U32)flags<<16),Word(u,2),*(U32*)(Thing(id)+4),(U32)Word(u,22)|((U32)Word(u,24)<<16),group};ReplayAppend(state);
   ReplayWorkAnchor&a=replayWorkAnchor[id];bool known=a.known&&a.generation==replayEntityGeneration[id];int kind=known?a.kind:task==7?1:task==8?2:harvest?harvest[7]-1:0;Point at=known?Point{(short)(a.tile%192),(short)(a.tile/192)}:destination;
   int resourceFlags=(known?1:8)|16;U32 raw=0xffffffffu;if(Inside(at)){resourceFlags|=4;raw=*(U16*)(0x4f1f28+(at.y*192+at.x)*2);int terrain=(raw>>11)&31;if((kind==1&&(terrain==0||terrain==1))||(kind==2&&(terrain==6||terrain==7)))resourceFlags|=2;}
   U32 point=Inside(at)?ReplayAiWorkPoint(at):0xffffffffu;
   if(kind){ReplayEvent resource={30,frame,(U32)id,ReplayAiWorkAction(0,owner,kind,resourceFlags),Word(u,2),point,raw,group};ReplayAppend(resource);
    if(known){ReplayEvent anchor={30,frame,(U32)id,ReplayAiWorkAction(2,owner,kind,resourceFlags),0,point,0,group};ReplayAppend(anchor);}}
   if(harvest){ReplayEvent timer={30,frame,(U32)id,ReplayAiWorkAction(1,owner,harvest[7]-1,resourceFlags),Word(u,2),point,(U32)Word(harvest,3)|((U32)Word(harvest,5)<<16),group};ReplayAppend(timer);}
  }
  if(!force&&++emitted>=24)break;
 }
}
