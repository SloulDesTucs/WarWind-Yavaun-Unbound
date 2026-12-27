#include "ReplayAiCausal-Protocol.h"
#include "AiPromotionNative-Source.h"
// Protect the native assignment until real training starts; a queued approach
// task alone is not proof that payment or the training timer has begun.
// A hired specialist already contributes to the protected economic workforce.
// Preserve at least four total workers, and at least three basic gatherers.
static int AiBasicReserve(int p){for(int id=1;id<2048;++id)if(Thing(id)[24]==p&&AiRole(id)==3&&Unit(id)[21]!=2&&Unit(id)[21]!=3)return 3;return 4;}
static int AiScoutQuota(int army){int quota=2+army/6;return quota>4?4:quota;}
struct AiTrainingLease{U32 at;U16 actor,ext;U8 type,operation;};
static AiTrainingLease aiTraining[9];
static bool TacticsManaged(int);
static bool AiTrainingTimer(int id){
 if(*(U32*)(Thing(id)+20)&(1u<<12))return true;
 int count=*(int*)0x4b3ae4;if(count<0||count>750)return true;
 for(int n=1;n<=count;++n){U8*q=(U8*)(0x5425b8+n*9);if((Word(q,0)&0x7ff)==id&&q[7]==12)return true;}
 return false;
}
static bool AiTrainingHeld(int p,U32 frame){
 if(p<1||p>8)return false;AiTrainingLease&m=aiTraining[p];int id=m.actor;
 if(!id||!GoalUnit(id)||Thing(id)[24]!=p||Thing(id)[0]!=m.type||Word(Thing(id),2)!=m.ext||frame<m.at){m=AiTrainingLease{};return false;}
 if(AiTrainingTimer(id))return true;
 int task=Unit(id)[21];if(task==2||task==3||frame-m.at>=16*30){m=AiTrainingLease{};return false;}
 return true;
}
static bool AiQueueAllowed(int p,int operation){
 if(!AiPlayer(p))return true;
 int basic=-1,scouts=-1,army=-1,leaderState=-1;
 if(operation==12||operation==14||operation==16){
  basic=0;bool leader=false;for(int id=1;id<2048;++id)if(Thing(id)[24]==p){if(GoalLeader(id))leader=true;if(AiRole(id)==2&&(Unit(id)[21]<25||Unit(id)[21]>28))++basic;}
  leaderState=leader?1:0;
  if(leader&&basic<=AiBasicReserve(p)){AiTraceQueueGate(p,operation,1,basic,scouts,army,0,-1,leaderState);return false;}
 }
 // Shama'Li field squads rely on roughly three Shamans per Defender.
 // Keep a bounded caster roster while allowing the first Shaman and the
 // opening four-to-one Shaman/Defender group.
 if(operation==16&&*(U8*)(0x544122+(p-1)*257)==3){
  int mages=0,warriors=0;bool leader=false;for(int id=1;id<2048;++id)if(Thing(id)[24]==p){int role=AiRole(id);if(GoalLeader(id))leader=true;if(role==9||role==10)++mages;if(role==7||role==8)++warriors;}
  int cap=warriors==0?4:warriors==1?6:warriors*3;
  if(leader&&mages>=4&&mages>=cap){AiTraceQueueGate(p,operation,9,-1,-1,warriors,0,-1,1);return false;}
 }
 // Eaggra scouting must not consume every replacement worker while the
 // five-Druid opening and mixed army remain incomplete. Keep one early scout.
 if(operation==12&&*(U8*)(0x544122+(p-1)*257)==2){
  int m=0,w=0,sc=0;for(int id=1;id<2048;++id)if(Thing(id)[24]==p){int role=AiRole(id);if(role==9||role==10)++m;if(role==7||role==8)++w;if(role==5||role==6)++sc;}
  if(sc>=(m<3?1:w<3?3:6)){AiTraceQueueGate(p,operation,2,-1,sc,w,0,-1,-1);return false;}
 }
 // Keep reconnaissance proportional to the fighting force. Tha'Roon combat
 // scouts and leader-loss conversion retain their racial/native options.
 if(operation==12&&*(U8*)(0x544122+(p-1)*257)!=0){
  scouts=0;army=0;bool leader=false;for(int id=1;id<2048;++id)if(Thing(id)[24]==p){if(GoalLeader(id))leader=true;int role=AiRole(id);if(role==5||role==6)++scouts;if(AiCombat(id))++army;}
  leaderState=leader?1:0;
  if(leader&&scouts>=(*(U8*)(0x544122+(p-1)*257)==2?6:AiScoutQuota(army))){AiTraceQueueGate(p,operation,2,basic,scouts,army,0,-1,leaderState);return false;}
 }
 if(!AiTrainingHeld(p,*(U32*)0x542530)){AiTraceQueueGate(p,operation,0,basic,scouts,army,0,-1,leaderState);return true;}
 AiTrainingLease&m=aiTraining[p];if(AiTrainingTimer(m.actor)){AiTraceQueueGate(p,operation,0,basic,scouts,army,m.actor,m.operation,leaderState);return true;}
 bool allowed=!((operation>=0&&operation<=4)||(operation>=11&&operation<=17)||operation==32||operation==34);
 AiTraceQueueGate(p,operation,allowed?0:3,basic,scouts,army,m.actor,m.operation,leaderState);return allowed;
}
// Stationary approach observations are accumulated across distinct AI passes.
// Large frame jumps contribute at most one normal pass, not minutes of delay.
struct AiTrainingTrip{U32 frame,still;U16 actor;Point pos;U8 owner,type,task,samples,nudged;};
static AiTrainingTrip aiTrainingTrips[255];
static void AiTrainingRecoveryReset(){memset(aiTrainingTrips,0,sizeof(aiTrainingTrips));}
static bool AiTrainingIdleBlocker(int id,int p,U32 frame){
 if(!GoalUnit(id)||Thing(id)[1]!=2||Thing(id)[24]!=p||!(Flags(Thing(id))&0x80)||(Flags(Thing(id))&0x200026)||AllyRequestedUnit(id,frame)||TacticsManaged(id))return false;
 int role=AiRole(id);if(role!=2&&role!=3)return false;U8*u=Unit(id);
 if(u[21]||Word(u,2)||*(U32*)(u+4)||*(U32*)(u+8)||Word(u,22)||Word(u,24))return false;
 int count=*(int*)0x4b3ae4;if(count<0||count>750)return false;
 for(int n=1;n<=count;++n)if((Word((U8*)(0x5425b8+n*9),0)&0x7ff)==id)return false;
 return true;
}
static bool AiTrainingOpenApproach(int actor,int p,U32 frame){
 Point origin=Pos(actor);int candidate=0,best=0x7fffffff;
 for(int id=1;id<2048;++id)if(id!=actor&&AiTrainingIdleBlocker(id,p,frame)){int d=Distance(origin,Pos(id));if(d<=8&&d<best){best=d;candidate=id;}}
 if(!candidate)return false;Point from=Pos(candidate),away=from;int score=-1;
 for(int dy=-3;dy<=3;++dy)for(int dx=-3;dx<=3;++dx){if(Abs(dx)+Abs(dy)<2)continue;Point to={(short)(from.x+dx),(short)(from.y+dy)};
  if(!Inside(to)||Distance(origin,to)<=8||!Native(0x425568,candidate,(int)&to,0)||!Native(0x48198c,from.x,from.y,to.x,to.y))continue;
  int value=Distance(origin,to)-Distance(from,to);if(value>score){score=value;away=to;}
 }
 if(score<0)return false;AiOrder(candidate,1,away,0,frame,4);return true;
}
static void AiTrainingRecoveryTick(int p,U32 frame){
 if(!AiPlayer(p))return;bool acted=false;
 for(int ext=1;ext<255;++ext){int id=Word((U8*)(0x4ea7a0+ext*120),0);AiTrainingTrip&w=aiTrainingTrips[ext];
  if(id<=0||id>=2048||!GoalUnit(id)||Thing(id)[1]!=2||Word(Thing(id),2)!=ext||Thing(id)[24]!=p)continue;
  int task=Unit(id)[21];if(!(Flags(Thing(id))&0x80)||(Flags(Thing(id))&0x200024)||task<25||task>28||AllyRequestedUnit(id,frame)||TacticsManaged(id)||!Inside(Pos(id))){if(w.owner==p)w=AiTrainingTrip{};continue;}
  Point pos=Pos(id);if(w.actor!=id||w.owner!=p||w.type!=Thing(id)[0]||w.task!=task||frame<w.frame){w=AiTrainingTrip{};w.actor=(U16)id;w.owner=(U8)p;w.type=Thing(id)[0];w.task=(U8)task;w.pos=pos;w.frame=frame;continue;}
  if(frame==w.frame)continue;U32 step=frame-w.frame;w.frame=frame;
  if(AiTrainingTimer(id)||pos.x!=w.pos.x||pos.y!=w.pos.y){w.still=0;w.samples=0;w.pos=pos;w.nudged=0;continue;}
  w.still+=step>64?64:step;if(w.samples<255)++w.samples;
  if(acted||w.samples<8||w.still<16*30)continue;
  acted=true;w.still=0;w.samples=0;
  if(!w.nudged&&AiTrainingOpenApproach(id,p,frame)){w.nudged=1;continue;}
  // No active or completed-pending native timer exists: release a trip which
  // never reached training. The normal planner can choose a legal retry and
  // the ordinary action retains all resource/payment rules.
  AiOrder(id,0x59,pos,0,frame,4);if(aiTraining[p].actor==id)aiTraining[p]=AiTrainingLease{};w=AiTrainingTrip{};
 }
}
static int AiPreferredTraining(int race,int warriors,int scouts,int mages,int advanced){
 if(race==1)return mages<=warriors?16:14; // Balance Sorcerors and Veterans.
 if(race==0){if(!advanced&&mages>=2)return 17;return mages<=scouts?16:12;}
 // First Shama'Li combat recruit is a Shaman. Form an opening group of
 // four Shamans and one Defender, then maintain an approximately 3:1 mix.
 if(race==3){if(mages<4)return 16;if(!warriors)return 14;if(warriors==1&&mages<6)return 16;if(mages<warriors*3)return 16;return 14;}
 if(race==2){if(mages>=3&&warriors>=3&&scouts<3)return 12;if(mages<5)return 16;if(scouts<3)return 12;if(warriors<3)return 14;if(!advanced)return 17;if(mages<8)return 16;if(scouts<6)return 12;if(warriors<6)return 14;return 16;}
 if(warriors<2)return 14;
 // One prepared advanced Eaggra caster is useful before expanding a large
 // unprepared caster roster. Shama'Li likewise obtain a Guru after two Shamans.
 if(race==2){if(mages<4)return 16;if(!advanced)return 17;return warriors<mages*2?14:16;}
 return mages<2?16:14;
}
static int AiClanTraining(int p){int warriors=0,scouts=0,mages=0,advanced=0;
 for(int id=1;id<2048;++id)if(Thing(id)[24]==p){int role=AiRole(id);if(role==7||role==8)++warriors;if(role==5||role==6)++scouts;if((role==9||role==10)&&!AiThaReserved(id))++mages;if(role==10)++advanced;}
 return AiPreferredTraining(*(U8*)(0x544122+(p-1)*257),warriors,scouts,mages,advanced);
}
static bool AiStartTraining(int p,int operation,U32 frame){
 if(AiTrainingHeld(p,frame)){AiTrainingLease&m=aiTraining[p];AiTraceQueueGate(p,operation,6,-1,-1,-1,m.actor,m.operation,-1);return false;}
 if(!AiQueueAllowed(p,operation))return false;
 for(int unit=1;unit<2048;++unit)if(Thing(unit)[24]==p&&AllyRequestedUnit(unit,frame)){AiTraceQueueGate(p,operation,8,-1,-1,-1,unit,-1,-1);return false;}
 if(Native(0x47a32c,p,operation)<=0)return false;
 Native(0x474cb4,p,operation);int id=*(U16*)(0x587b54+p*0x7628+operation*11);
 if(!id||!GoalUnit(id)||Thing(id)[24]!=p||!(Flags(Thing(id))&0x80)||AllyRequestedUnit(id,frame))return false;
 aiTraining[p]={frame,(U16)id,Word(Thing(id),2),Thing(id)[0],(U8)operation};return true;
}
static void AiMilitaryProduction(int p,U32 frame,int workers,int fighters,U32 credits){
 if(credits<1000){AiTraceQueueGate(p,255,4,-1,-1,fighters,0,-1,-1);return;}
 if(fighters>=24){AiTraceQueueGate(p,255,5,-1,-1,fighters,0,-1,-1);return;}
 if(AiTrainingHeld(p,frame)){AiTrainingLease&m=aiTraining[p];AiTraceQueueGate(p,255,6,-1,-1,fighters,m.actor,m.operation,-1);return;}
 AiTraceQueueGate(p,255,0,-1,-1,fighters,0,-1,-1);
 int basic=0,warriors=0,scouts=0,mages=0,advanced=0;for(int id=1;id<2048;++id)if(Thing(id)[24]==p){int role=AiRole(id);if(role==2&&(Unit(id)[21]<25||Unit(id)[21]>28))++basic;if(role==7||role==8)++warriors;if(role==5||role==6)++scouts;if((role==9||role==10)&&!AiThaReserved(id))++mages;if(role==10)++advanced;}
 int race=*(U8*)(0x544122+(p-1)*257),op=AiPreferredTraining(race,warriors,scouts,mages,advanced);
 bool promotion=op==13||op==15||op==17;if(!promotion&&basic<=AiBasicReserve(p)){AiTraceQueueGate(p,op,7,basic,scouts,fighters,0,-1,-1);return;}
 if(!AiStartTraining(p,op,frame)&&op!=14&&basic>AiBasicReserve(p))AiStartTraining(p,14,frame);
}
