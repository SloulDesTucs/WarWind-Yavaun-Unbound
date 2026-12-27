#include "SkirmishAi-Diagnostics.h"
// Shared offline Annihilation, Assassinate, Last Stand and Convoy AI. Native production validates costs, housing and tech.
struct AiOrderMemory{U32 frame;U16 ext;U8 owner,type;};
static AiOrderMemory aiOrders[2048];
static U32 aiEconomyFrame[9];
static U16 aiWoodKeeper[9];
struct AiRaidMemory{U16 target,hp;U32 frame;};
static AiRaidMemory aiRaids[2048];
static bool AiPlayer(int p){if(!GoalRunning()&&!LastStandRunning())return false;if(!GoalParticipant(p)||p==*(U8*)0x4b342c)return false;U8 f=*(U8*)(0x544194+(p-1)*257);return (f&8)&&!(f&0x14);}
static bool AiBuilding(int id){return id>0&&id<2048&&Thing(id)[1]==1&&Thing(id)[24]>=1&&Thing(id)[24]<=8&&Word(Thing(id),2)>0&&Word(Thing(id),2)<200&&Word((U8*)(0x503f28+Word(Thing(id),2)*7),2)>0;}
static int AiBuildingHp(int id){return AiBuilding(id)?Word((U8*)(0x503f28+Word(Thing(id),2)*7),2):0;}
static bool AiEnemy(int p,int id){if(id<=0||id>=2048)return false;
 if(LastStandRunning())return lastStandOwned[id]&&Thing(id)[24]==0&&Thing(id)[1]==2&&Thing(id)[0]<12&&Word(Thing(id),2)>0&&Word(Thing(id),2)<255&&Word(Unit(id),0)==id&&Word(Unit(id),16)>0;
 return (GoalUnit(id)||AiBuilding(id))&&GoalParticipant(Thing(id)[24])&&!GoalAllied(p,Thing(id)[24]);}
static bool AiReady(int id,U32 frame){AiOrderMemory&m=aiOrders[id];return m.owner!=Thing(id)[24]||m.type!=Thing(id)[0]||m.ext!=Word(Thing(id),2)||frame<m.frame||frame-m.frame>=16*12;}
static void AiOrder(int id,int code,Point p,int target,U32 frame,int reason=1){AiTraceDecision(Thing(id)[24],id,reason,target);Order(id,code,p,target);++AiDiagnostics.orders;++AiDiagnostics.player[Thing(id)[24]-1].orders;aiOrders[id]={frame,Word(Thing(id),2),Thing(id)[24],Thing(id)[0]};}
static int AiHomeDistance(int p,Point pos){int best=0x7fffffff;for(int id=1;id<2048;++id)if(Thing(id)[24]==p&&AiBuilding(id)){int d=Distance(pos,Pos(id));if(d<best)best=d;}return best;}
static int AiFriendlyDistance(int p,Point pos){int best=0x7fffffff;for(int id=1;id<2048;++id)if((GoalAllied(p,Thing(id)[24])&&(AiBuilding(id)||Worker(id)))||(LastStandRunning()&&lastStandMode==1&&ConvoyAlive(id,Word(Thing(id),2)))){int d=Distance(pos,Pos(id));if(d<best)best=d;}return best;}
static int AiRole(int id){return GoalUnit(id)&&Thing(id)[1]==2&&Thing(id)[0]<=70&&(*(U32*)(Thing(id)+16)&0x80)&&!(*(U32*)(Thing(id)+16)&0x200024)?*(U8*)(0x4b3c38+Thing(id)[0]*32):0;}
static bool AiRangedScout(int id){int role=AiRole(id);if((role==5||role==6)&&Thing(id)[0]>=36&&Thing(id)[0]<=37)return true;if((role!=5&&role!=6)||Thing(id)[0]<12||Thing(id)[0]>=22)return false;
 // Keep the first living scout for reconnaissance; subsequent Tha'Roon scouts fight.
 for(int other=1;other<id;++other)if(Thing(other)[24]==Thing(id)[24]&&(AiRole(other)==5||AiRole(other)==6))return true;return false;}
static bool AiCombat(int id){int role=AiRole(id);return Thing(id)[0]!=45&&(role==4||(role>=7&&role<=13)||AiRangedScout(id));}
static bool AiScout(int id){int role=AiRole(id);return role==5||role==6;}
static bool AiFrontline(int id){int role=AiRole(id);return role==4||role==7||role==8||role==12||role==13;}
static bool TacticsManaged(int);
#include "AiTargetPriority-Source.h"
#include "AiStrategy-Source.h"
static bool AiLocalFight(int id,int p){int target=Word(Unit(id),2);return AiEnemy(p,target)&&GoalSpotted(p,target)&&Distance(Pos(id),Pos(target))<=12*12;}
static bool AiStudying(int,U32);
static bool AiThaReserved(int);
static bool AiAvailable(int id,int p,U32 frame){return !AiThaReserved(id)&&AiCombat(id)&&Thing(id)[24]==p&&(Unit(id)[21]==0||Unit(id)[21]==1)&&!AllyRequestedUnit(id,frame)&&!AiStudying(id,frame)&&!TacticsManaged(id)&&!AiRetreating(id,frame);}
static bool AiThaReserved(int);
static void AiThaTick(int,U32);
static bool AiRaidAvailable(int id,int p,U32 frame){return !AiThaReserved(id)&&AiAvailable(id,p,frame)&&aiWoodKeeper[p]!=id&&Thing(id)[0]!=56&&Thing(id)[0]!=45&&((Thing(id)[0]!=50&&Thing(id)[0]!=51)||(Unit(id)[39]&11)==11);}
#include "AiProduction-Source.h"
static U32 AiProductionRequests(int workers,int fighters,U32 credits){
 int workerGoal=8+fighters/3;if(workerGoal>16)workerGoal=16;
 U32 bits=0;if(credits>=600&&workers<workerGoal)bits|=0x10; // Native operation 5: role-2 worker. Operation 6 hires role-4 mercenaries.
 if(credits>=1500&&workers>=5&&fighters<24)bits|=0x100; // The protected basic-worker reserve, native eligibility and 24-fighter cap govern expansion.
 return bits;
}
static U32 AiFacilityRequests(int workers,int fighters,U32 credits,int inns,int homes,int colleges,int casterSites){
 // A clan cannot replace its workforce without its Inn. Let the native
 // eligibility and placement routines validate affordability and building rules.
 if(!inns)return workers>0&&credits>=1000?2u:0u;
 U32 bits=0;
 if(credits>=5000&&workers>=4&&inns<2)bits|=2;
 if(credits>=3000&&homes<(workers+fighters+7)/4)bits|=0x40000000u;
 if(credits>=1500&&workers>=3&&!colleges)bits|=1;
 if(credits>=2000&&workers>=4&&colleges&&!casterSites)bits|=8;
 return bits;
}
static int AiHome(int p,Point from){int best=0x7fffffff,home=0;for(int id=1;id<2048;++id)if(Thing(id)[24]==p&&AiBuilding(id)){int d=Distance(from,Pos(id));if(d<best){best=d;home=id;}}return home;}
static bool AiRallyPoint(int p,int id,int enemy,Point&out){
 int home=AiHome(p,Pos(id));Point center=home?Pos(home):Pos(id);int best=0x7fffffff;bool found=false;
 for(int y=-6;y<=6;y+=3)for(int x=-6;x<=6;x+=3){if(!x&&!y)continue;Point to={(short)(center.x+x),(short)(center.y+y)};if(!Inside(to)||!Native(0x48198c,Pos(id).x,Pos(id).y,to.x,to.y))continue;
  int score=Distance(Pos(id),to);if(enemy){if(Distance(to,Pos(enemy))<=Distance(Pos(id),Pos(enemy)))continue;score-=Distance(to,Pos(enemy))*2;}if(score<best){best=score;out=to;found=true;}}
 return found;
}
static void AiScouts(int p,U32 frame){
 for(int id=1;id<2048;++id)if(AiScout(id)&&Thing(id)[24]==p&&Unit(id)[21]<=1&&!AllyRequestedUnit(id,frame)&&!TacticsManaged(id)){
  int enemy=0,best=0x7fffffff,sight=Unit(id)[28];if(sight<4)sight=4;
  for(int other=1;other<2048;++other)if(AiEnemy(p,other)&&GoalSpotted(p,other)){int d=Distance(Pos(id),Pos(other));if(d<=sight*sight&&d<best){enemy=other;best=d;}}
  int current=Word(Unit(id),2),home=AiHome(p,Pos(id));bool combat=AiRangedScout(id),retreating=AiRetreating(id,frame);
  int maximum=Word((U8*)(0x4b3c38+Thing(id)[0]*32),1);
  bool emergency=enemy&&GoalUnit(enemy)&&home&&Distance(Pos(home),Pos(enemy))<=8*8&&(!maximum||Word(Unit(id),16)*4>=maximum*3);
  bool danger=enemy&&AiScoutOutmatched(id,p,enemy);
  if(danger||(!combat&&(enemy||AiEnemy(p,current))&&!emergency)){
   // Combat scouts receive the same danger protection as reconnaissance units.
   // A new danger can override a recent autonomous order once; an active retreat
   // is then protected from raid selection and repetitive order replacement.
   if(!retreating||AiReady(id,frame)){Point away;if(AiRallyPoint(p,id,enemy?enemy:current,away)){
    AiOrder(id,0,away,0,frame,5);aiRetreat[id]={frame,16*12,Word(Thing(id),2),Thing(id)[24],Thing(id)[0]};aiAssault[id]=AiAssaultIntent{};
   }}continue;
  }
  if(retreating||combat||!AiReady(id,frame)||Unit(id)[21]||current)continue;
  static const short dx[8]={1,1,0,-1,-1,-1,0,1},dy[8]={0,1,1,1,0,-1,-1,-1};
  // Search beyond an already explored local ring. Destination visibility is
  // the clan's own explored mask; native pathfinding still owns the route.
  bool sent=false;
  for(int radius=sight+6;radius<=64&&!sent;radius+=10)for(int k=0;k<8;++k){int dir=(k+id+frame/192)%8;Point to={(short)(Pos(id).x+dx[dir]*radius),(short)(Pos(id).y+dy[dir]*radius)};
   if(Inside(to)&&!Native(0x42aa9c,p-1,1,to.x/2,to.y/2)&&Native(0x48198c,Pos(id).x,Pos(id).y,to.x,to.y)){AiOrder(id,0,to,0,frame,6);sent=true;break;}
  }
 }
}
static void AiEconomy(int p,U32 frame){
 if(frame>=aiEconomyFrame[p]&&frame-aiEconomyFrame[p]<16*15)return;aiEconomyFrame[p]=frame;
 int workers=0,basic=0,fighters=0;for(int id=1;id<2048;++id)if(Thing(id)[24]==p){if(Worker(id)&&(*(U32*)(Thing(id)+16)&0x80)&&!(*(U32*)(Thing(id)+16)&4)){++workers;if(AiRole(id)==2)++basic;}else if(AiCombat(id))++fighters;}
 U32 credits=*(U32*)(0x544124+(p-1)*257),bits=AiProductionRequests(basic,fighters,credits);
 int headquarters=0,inns=0,homes=0,colleges=0,casterSites=0,technicalSites=0;for(int id=1;id<2048;++id)if(Thing(id)[24]==p&&AiBuilding(id)&&Thing(id)[0]<24){int role=*(U8*)(0x4b5e4c+Thing(id)[0]*24);if(role==0)++headquarters;else if(role==1)++inns;else if(role==2)++homes;else if(role==3)++colleges;else if(role==5)++casterSites;else if(role==4)++technicalSites;}
 int race=*(U8*)(0x544122+(p-1)*257);
 U32 recoveryBudget=credits;if(!headquarters&&race<=3){U32 reserve=Word((U8*)(0x4b5e4c+race*6*24),14);recoveryBudget=credits>reserve?credits-reserve:0;bits&=0x10;}
 U32 facilities=AiFacilityRequests(workers,fighters,recoveryBudget,inns,homes,colleges,casterSites);
 // Shama'Li establish housing for a second worker, then make their Temple
 // available to the first Shaman as early as native prerequisites allow.
 if(race==3&&inns&&workers>=2&&homes<2&&recoveryBudget>=2000)facilities|=0x40000000u;
 // Tha'Roon need a University to prepare Clairvoyance and their caster-based
 // leader-hunting plan. Request it earlier than the generic caster site so
 // the AI does not spend its opening bank on extra housing before research
 // becomes available. The native queue still enforces the real price and
 // construction prerequisites.
 if(race==0&&inns&&workers>=3&&!casterSites&&recoveryBudget>=1500)facilities|=8u;
 else if((race<=3)&&inns&&workers>=3&&!casterSites&&recoveryBudget>=2000)facilities|=8u;
 // A caster request cannot replace its prerequisite infrastructure and builder.
 if(race<3&&inns&&workers>=4&&!technicalSites&&recoveryBudget>=Word((U8*)(0x4b5e4c+(race*6+4)*24),14))facilities|=4u;
 if(technicalSites&&!casterSites&&basic>AiBasicReserve(p)){
  bool specialist=false;for(int t=1;t<2048;++t)if(Thing(t)[24]==p&&AiRole(t)==3)specialist=true;
  if(!specialist&&credits>=250)bits|=*(U32*)(0x4b7acc+11*16+12);
 }

 if(!headquarters)facilities&=2;
 if((facilities&2)&&race<=3&&recoveryBudget<Word((U8*)(0x4b5e4c+(race*6+1)*24),14))facilities&=~2u;
 if(!inns)bits=facilities;else bits|=facilities;
 if(headquarters&&inns&&workers>=5&&credits>=1500&&fighters<24){int operation=AiClanTraining(p);bits=(bits&~0x100u)|*(U32*)(0x4b7acc+operation*16+12);}
 AiPlayerDiagnostic& debug=AiDiagnostics.player[p-1];debug.credits=credits;debug.workers=workers;debug.fighters=fighters;debug.requests=bits;
 // Request work through the existing AI planner; do not mint credits or bypass rules.
 AiTraceProduction(p,1,bits,credits,workers,fighters);
 if(bits){
  *(U32*)(0x587b0a+p*0x7628)|=bits;
  // The native planner makes these same two calls immediately after setting
  // request bits. Merely leaving bits for a later frame can be overwritten.
  Native(0x490b44,p);Native(0x490554,p);++debug.dispatches;AiTraceProduction(p,2,bits,*(U32*)(0x544124+(p-1)*257),workers,fighters);
  if(!inns){
   // Explicit recovery still uses the original AI eligibility and dispatcher;
   // it cannot place a free Inn, bypass prerequisites or commandeer pinged units.
   bool reserved=false;for(int unit=1;unit<2048;++unit)if(Thing(unit)[24]==p&&AllyRequestedUnit(unit,frame)){reserved=true;break;}
   if(!reserved&&AiQueueAllowed(p,0)&&Native(0x47a32c,p,0)>0)Native(0x474cb4,p,0);
  }else if(headquarters){
   // A missing college must reach the same eligibility/dispatch boundary as
   // recruitment recovery. Native operation 2 constructs the War College.
   bool reserved=false;for(int unit=1;unit<2048;++unit)if(Thing(unit)[24]==p&&AllyRequestedUnit(unit,frame)){reserved=true;break;}
   if(!colleges&&(facilities&1)&&!reserved&&AiQueueAllowed(p,2)&&Native(0x47a32c,p,2)>0)Native(0x474cb4,p,2);
   // An eligible missing spell facility must reach the dispatcher, rather than
   // leaving its request bit behind other repeatedly reconsidered operations.
   if(!casterSites&&(facilities&8)&&!reserved&&AiQueueAllowed(p,4)&&Native(0x47a32c,p,4)>0)Native(0x474cb4,p,4);
   AiMilitaryProduction(p,frame,workers,fighters,*(U32*)(0x544124+(p-1)*257));
  }
 }
}
// A local assault must be able to reach an attack position. Building origins
// are occupied tiles: test their perimeter rather than rejecting the footprint.
static bool AiLocalTargetReachable(int actor,int target){
 Point from=Pos(actor),to=Pos(target);
 if(!AiBuilding(target))return Inside(to)&&Native(0x48198c,from.x,from.y,to.x,to.y);
 U8*d=(U8*)(0x4b5e4c+Thing(target)[0]*24);int width=d[7],height=d[8];
 if(width<1||width>16||height<1||height>16)return false;
 for(int y=-1;y<=height;++y)for(int x=-1;x<=width;++x){
  if(x!=-1&&x!=width&&y!=-1&&y!=height)continue;
  Point edge={(short)(to.x+x),(short)(to.y+y)};
  if(Inside(edge)&&Native(0x48198c,from.x,from.y,edge.x,edge.y))return true;
 }return false;
}
// Bounded read-only base observations, including targets outside local fog.
static U32 aiBaseProbeFrame[2048];
static void AiBaseProbe(int p,U32 frame){
 if(!ReplayDiagnostic(32,0,0,0,0,0,0))return; // recording-only pass marker
 for(int actor=1;actor<2048;++actor)if(Thing(actor)[24]==p&&AiCombat(actor)&&Inside(Pos(actor))){
  U32&last=aiBaseProbeFrame[actor];if(last&&frame>=last&&frame-last<16*8)continue;last=frame;
  int base=0,best=20*20+1;
  for(int id=1;id<2048;++id)if(AiBuilding(id)&&AiEnemy(p,id)){int d=Distance(Pos(actor),Pos(id));if(d<best){base=id;best=d;}}
  if(!base)continue;int visible=0,reachable=0,emitted=0;
  for(int target=1;target<2048;++target)if(AiEnemy(p,target)&&Inside(Pos(target))&&Distance(Pos(actor),Pos(target))<=14*14){
   int reason=GoalVisibilityReason(p,target);if(!reason){++visible;if(AiLocalTargetReachable(actor,target))++reachable;else reason=5;}
   if(emitted++<16)ReplayDiagnostic(33,actor,p|(reason<<8)|(Word(Thing(target),2)<<16),target,*(U32*)(Thing(target)+4),*(U32*)(Thing(actor)+4),Word(Thing(actor),2));
  }
  ReplayDiagnostic(32,actor,p|(Unit(actor)[21]<<8)|(Word(Thing(actor),2)<<16),Word(Unit(actor),2),*(U32*)(Thing(actor)+4),base,(U32)visible|((U32)reachable<<16));
 }
}
static void AiStalledRaids(int p,U32 frame){
 for(int id=1;id<2048;++id)if(AiAvailable(id,p,frame)&&AiReady(id,frame)){
  int target=Word(Unit(id),2);if(!AiBuilding(target)||!AiEnemy(p,target)||!GoalSpotted(p,target)||AiAssaultCommitted(id,frame)||Distance(Pos(id),Pos(target))>12*12)continue;
  AiRaidMemory&m=aiRaids[id];int hp=AiBuildingHp(target);if(m.target!=target||frame<m.frame){m={(U16)target,(U16)hp,frame};continue;}
  if(frame-m.frame<16*20)continue;bool stalled=hp>=m.hp;m.hp=(U16)hp;m.frame=frame;if(!stalled)continue;
  int nearby=0,rally=0,best=0x7fffffff;for(int other=1;other<2048;++other)if(other!=id&&AiAvailable(other,p,frame)){int d=Distance(Pos(id),Pos(other));if(d<=18*18)++nearby;if(d<best&&!AiBuilding(Word(Unit(other),2))){best=d;rally=other;}}
  if(nearby<2&&rally&&best>12*12)AiOrder(id,1,Pos(rally),0,frame,4);
 }
}
#include "AiSpell-Source.h"
#include "AiLeaderLoss-Source.h"
static void SkirmishAiTick(U32 frame,U32 living){
 ++AiDiagnostics.passes;
 for(int p=1;p<=8;++p){if(!AiPlayer(p)||!(living&(1u<<(p-1))))continue;if(AiOrphanTick(p,frame))continue;AiInsightRecoveryTick(p,frame);AiTrainingRecoveryTick(p,frame);if(!aiOrphan[p].phase)AiEconomy(p,frame);AiThaTick(p,frame);AiScouts(p,frame);AiAssaultTick(p,frame);AiPrepareSpells(p,frame);AiTacticalSpells(p,frame);AiHerdmasterCare(p,frame);AiWoodlandCare(p,frame);
  AiTargetDiagnostic& targetDebug=AiDiagnostics.target[p-1];targetDebug=AiTargetDiagnostic{};
  int targets[255],n=0,threat=0,threatScore=0x7fffffff,objective=0,objectiveScore=0x7fffffff;
  for(int id=1;id<2048;++id)if(AiEnemy(p,id)){
   ++targetDebug.candidates;int rejection=GoalVisibilityReason(p,id);AiTraceVisibility(p,id,rejection);
   if(rejection){if(rejection==1)++targetDebug.rejected_flags;else if(rejection==2)++targetDebug.rejected_level;else if(rejection==3)++targetDebug.rejected_fog;else ++targetDebug.rejected_detection;continue;}++targetDebug.accepted;
   // Keep the local-engagement buffer bounded, but score every accepted
   // enemy so a late object ID cannot hide a production building or leader.
   if(n<255)targets[n++]=id;int home=AiObjectiveScore(p,id);
   if(!objective||home<objectiveScore){objectiveScore=home;objective=id;}
   if(GoalUnit(id)||(LastStandRunning()&&lastStandOwned[id])){int d=AiFriendlyDistance(p,Pos(id));if(d<=144&&d<threatScore){threatScore=d;threat=id;}}
  }
  AiPlayerDiagnostic& debug=AiDiagnostics.player[p-1];debug.targets=n;debug.threat=threat;debug.available=0;
  for(int id=1;id<2048;++id)if(AiAvailable(id,p,frame))++debug.available;
  AiBaseProbe(p,frame);AiTraceDecision(p,0,n?10:7);if(!n)continue;
  // Already within fighting distance: do not demand a three-unit army before
  // engaging. This prevents a pair of warriors walking through a visible base.
  for(int id=1;id<2048;++id)if(AiAvailable(id,p,frame)&&(AiReady(id,frame)||(Unit(id)[21]==0&&frame>=aiOrders[id].frame&&frame-aiOrders[id].frame>=32))){
   int current=Word(Unit(id),2);
   bool currentEnemy=AiEnemy(p,current)&&GoalSpotted(p,current);
   // Preserve nearby combat, including attacks on production buildings. A
   // stationary, non-damaging building attack gets a bounded retry window.
   if(Unit(id)[21]==1&&currentEnemy&&!AiLeaderlessBuilding(current)&&Distance(Pos(id),Pos(current))<=14*14){
    if(!AiBuilding(current)){
     if(Thing(current)[1]!=2)continue;
     AiRaidMemory&m=aiRaids[id];int hp=Word(Unit(current),16);
     if(m.target!=current||frame<m.frame||hp!=m.hp){m={(U16)current,(U16)hp,frame};continue;}
     if(frame-m.frame<16*20)continue;
     // A nearby enemy-unit task with unchanged sampled HP no longer wins
     // forever over target re-evaluation. Reissue only at this bounded rate.
     m.frame=frame;
    }
    else {
    AiRaidMemory&m=aiRaids[id];int hp=AiBuildingHp(current);
    if(m.target!=current||frame<m.frame||hp<m.hp){m={(U16)current,(U16)hp,frame};continue;}
    if(frame-m.frame<16*20)continue;
    }
   }
   int local=0,score=0x7fffffff;
   for(int j=0;j<n;++j){int target=targets[j],d=Distance(Pos(id),Pos(target));
    if(d>14*14||!AiLocalTargetReachable(id,target))continue;
    if(AiLeaderlessBuilding(target)&&objective&&!AiLeaderlessBuilding(objective))continue;
    // Fight immediate military threats; otherwise prefer production over
    // distant workers so a raid does not turn into a tour of the base.
    int value=d;
    if(AiBuilding(target))value+=AiLeaderlessBuilding(target)?0x100000:AiProductionTargetRole(target)>=0?16:64;
    else if(Worker(target))value+=100;
    if(target==current)value+=256; // stale target: try another reachable enemy
    if(value<score){score=value;local=target;}
   }
   if(local){AiOrder(id,1,Pos(local),local,frame);if(AiBuilding(local))aiRaids[id]={(U16)local,(U16)AiBuildingHp(local),frame};}

  }
  // Intercept nearby threats to either allied economy. Busy orders and explicit pings win.
  if(threat){int defenders=0;for(int id=1;id<2048&&defenders<6;++id)if(AiAvailable(id,p,frame)&&Distance(Pos(id),Pos(threat))<=28*28){int current=Word(Unit(id),2);if(current==threat){++defenders;continue;}if(!AiLocalFight(id,p)&&AiReady(id,frame)&&AiAssaultDefenceAllowed(id,p,threat,frame)){AiOrder(id,1,Pos(threat),threat,frame,2);++defenders;}}}
  // Shama'Li can field six Shamans and two Defenders together. Herdmasters
  // remain available for local defence but do not join proactive base raids.
  bool tharoon=*(U8*)(0x544122+(p-1)*257)==0;
  bool obblinox=*(U8*)(0x544122+(p-1)*257)==1;
  bool eaggra=*(U8*)(0x544122+(p-1)*257)==2;int eDruids=0;for(int t=1;t<2048;++t)if(Thing(t)[24]==p&&(Thing(t)[0]==40||Thing(t)[0]==41)&&AiRole(t))++eDruids;
  int eWarriors=0,eScouts=0;for(int t=1;t<2048;++t)if(AiRaidAvailable(t,p,frame)){int role=AiRole(t);if(role==7||role==8)++eWarriors;if(role==5||role==6)++eScouts;}
  int scale=eaggra&&eDruids>=8&&eWarriors>=6&&eScouts>=6&&*(U32*)(0x544124+(p-1)*257)>=6000?2:1;
  int squadLimit=eaggra?9*scale:*(U8*)(0x544122+(p-1)*257)==3?8:6;
  int anchor=0,best=0x7fffffff;for(int id=1;id<2048;++id)if(AiRaidAvailable(id,p,frame)&&AiReady(id,frame)&&!AiLocalFight(id,p)&&!AiAssaultCommitted(id,frame)){int d=Distance(Pos(id),Pos(objective));if(d<best){best=d;anchor=id;}}
  if(!anchor)continue;int squad[18],count=0;int eRoles[3]={};
  for(int k=0;k<squadLimit;++k){int pick=0,closest=0x7fffffff;for(int id=1;id<2048;++id)if(AiRaidAvailable(id,p,frame)&&AiReady(id,frame)&&!AiLocalFight(id,p)&&!AiAssaultCommitted(id,frame)&&Distance(Pos(id),Pos(anchor))<=18*18){bool used=false;for(int j=0;j<count;++j)if(squad[j]==id)used=true;int group=AiRole(id)==9||AiRole(id)==10?0:AiRole(id)==5||AiRole(id)==6?1:AiRole(id)==7||AiRole(id)==8?2:-1;
    if(eaggra&&(group<0||eRoles[group]>=3*scale))continue;
    if(tharoon&&((group!=0&&group!=1)||eRoles[group]>=3))continue;
    if(obblinox&&((group!=0&&group!=2)||(group==0&&!AiSpellKnown(id,6))||eRoles[group]>=3))continue;
    if(!used){int d=Distance(Pos(id),Pos(anchor));if(d<closest){closest=d;pick=id;}}}if(!pick)break;squad[count++]=pick;if(eaggra||obblinox||tharoon){int role=AiRole(pick);++eRoles[role==9||role==10?0:role==5||role==6?1:2];}}
  bool frontline=false;int casters=0,ranged=0;for(int k=0;k<count;++k){if(AiFrontline(squad[k]))frontline=true;int role=AiRole(squad[k]);if(role==9||role==10)++casters;if(AiRangedScout(squad[k]))++ranged;}frontline=frontline||casters>=2||ranged>=2;
  bool shama=*(U8*)(0x544122+(p-1)*257)==3;
  if(count>=(eaggra?9*scale:shama?5:3)&&frontline&&(!tharoon||(eRoles[0]>=2&&eRoles[0]==eRoles[1]))&&(!obblinox||(eRoles[0]>=2&&eRoles[0]==eRoles[2]))&&(!shama||casters>=4)&&(!eaggra||(eDruids>=5&&eRoles[0]>=3*scale&&eRoles[1]>=3*scale&&eRoles[2]>=3*scale))){for(int k=0;k<count;++k){int id=squad[k];int current=Word(Unit(id),2);if(current!=objective||!Unit(id)[21])AiOrder(id,1,Pos(objective),objective,frame,3);AiAssaultRemember(id,objective,frame);}}
  else { AiTraceDecision(p,anchor,8); // A stalled isolated building raid should regroup with its own troops.
   bool rallyIdle=!Unit(anchor)[21]||!Word(Unit(anchor),2);
   for(int k=0;k<count;++k){int id=squad[k],target=Word(Unit(id),2);if(!AiBuilding(target)||!AiEnemy(p,target)||AiAssaultCommitted(id,frame)||Distance(Pos(id),Pos(target))>12*12)continue;
    AiRaidMemory&m=aiRaids[id];int hp=AiBuildingHp(target);if(m.target!=target||frame<m.frame){m={(U16)target,(U16)hp,frame};continue;}if(frame-m.frame<16*20)continue;bool stalled=hp>=m.hp;m.hp=(U16)hp;m.frame=frame;if(!stalled)continue;
    int rally=0,distance=0x7fffffff;for(int other=1;other<2048;++other)if(other!=id&&AiAvailable(other,p,frame)&&!AiBuilding(Word(Unit(other),2))){int d=Distance(Pos(id),Pos(other));if(d<distance){rally=other;distance=d;}}
    if(rally&&distance>12*12)AiOrder(id,1,Pos(rally),0,frame,4);
   }
   // Bring idle reinforcements together instead of waiting forever for a cluster.
   int sent=0;for(int id=1;rallyIdle&&id<2048&&sent<3-count;++id)if(id!=anchor&&AiAvailable(id,p,frame)&&AiReady(id,frame)&&!AiAssaultCommitted(id,frame)&&(!Unit(id)[21]||!Word(Unit(id),2))&&Distance(Pos(id),Pos(anchor))>18*18){AiOrder(id,1,Pos(anchor),0,frame,4);++sent;}
  }
 }
}

static void SkirmishAiReset(){memset(aiBaseProbeFrame,0,sizeof(aiBaseProbeFrame));AiStrategyReset();AiTrainingRecoveryReset();memset(aiTraining,0,sizeof(aiTraining));memset(aiStudy,0,sizeof(aiStudy));memset(aiSpellFrame,0,sizeof(aiSpellFrame));memset(aiSeerFrame,0,sizeof(aiSeerFrame));memset(aiInsightAttempts,0,sizeof(aiInsightAttempts));memset(aiBoncaMission,0,sizeof(aiBoncaMission));memset(aiBoncaSightings,0,sizeof(aiBoncaSightings));memset(aiOrphan,0,sizeof(aiOrphan));AiTraceReset();memset(AiDiagnostics.player,0,sizeof(AiDiagnostics.player));memset(AiDiagnostics.target,0,sizeof(AiDiagnostics.target));AiDiagnostics.passes=AiDiagnostics.orders=AiDiagnostics.loadStatus=0;memset(aiOrders,0,sizeof(aiOrders));memset(aiEconomyFrame,0,sizeof(aiEconomyFrame));memset(aiWoodKeeper,0,sizeof(aiWoodKeeper));memset(aiRaids,0,sizeof(aiRaids));}
