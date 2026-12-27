// Stable short-lived assault intent. State is local to the common offline AI;
// native costs, paths, targeting, visibility and productive tasks remain authoritative.
struct AiAssaultIntent{U32 at,left;U16 ext,target,targetExt;U8 owner,type,targetType,targetCategory,targetOwner;};
struct AiRetreatIntent{U32 at,left;U16 ext;U8 owner,type;};
static AiAssaultIntent aiAssault[2048];static AiRetreatIntent aiRetreat[2048];
static void AiStrategyElapsed(U32 frame,U32&at,U32&left){if(frame<at){left=0;at=frame;return;}if(frame==at)return;U32 elapsed=frame-at;if(elapsed>64)elapsed=64;left=elapsed>=left?0:left-elapsed;at=frame;}
static bool AiRetreating(int id,U32 frame){
 if(id<1||id>=2048)return false;AiRetreatIntent&m=aiRetreat[id];if(!m.left)return false;
 if(!GoalUnit(id)||Thing(id)[24]!=m.owner||Thing(id)[0]!=m.type||Word(Thing(id),2)!=m.ext||!AiPlayer(m.owner)||AllyRequestedUnit(id,frame)||TacticsManaged(id)){m=AiRetreatIntent{};return false;}
 AiStrategyElapsed(frame,m.at,m.left);return m.left!=0;
}
static bool AiAssaultCommitted(int id,U32 frame){
 if(id<1||id>=2048)return false;AiAssaultIntent&m=aiAssault[id];if(!m.left)return false;
 int target=m.target;if(!AiCombat(id)||Thing(id)[24]!=m.owner||Thing(id)[0]!=m.type||Word(Thing(id),2)!=m.ext||!AiPlayer(m.owner)||AllyRequestedUnit(id,frame)||TacticsManaged(id)||AiRetreating(id,frame)||!AiEnemy(m.owner,target)||Thing(target)[0]!=m.targetType||Thing(target)[1]!=m.targetCategory||Thing(target)[24]!=m.targetOwner||Word(Thing(target),2)!=m.targetExt||!GoalSpotted(m.owner,target)||AiLeaderlessBuilding(target)){m=AiAssaultIntent{};return false;}
 // A paid/special task owns the actor until finished. Keep intent for a later
 // return, but neither the assault service nor study selection may replace it.
 AiStrategyElapsed(frame,m.at,m.left);return m.left!=0;
}
static void AiAssaultRemember(int id,int target,U32 frame){
 if(id<1||id>=2048||!AiEnemy(Thing(id)[24],target))return;
 AiAssaultIntent&m=aiAssault[id];m={frame,16*60,Word(Thing(id),2),(U16)target,Word(Thing(target),2),Thing(id)[24],Thing(id)[0],Thing(target)[0],Thing(target)[1],Thing(target)[24]};
}
static void AiAssaultTick(int p,U32 frame){
 for(int id=1;id<2048;++id)if(Thing(id)[24]==p&&AiAssaultCommitted(id,frame)&&Unit(id)[21]<=1&&AiReady(id,frame)){
  int current=Word(Unit(id),2);if(current==aiAssault[id].target&&Unit(id)[21])continue;
  // Finish an immediate engagement before returning to the squad's objective.
  if(AiEnemy(p,current)&&GoalSpotted(p,current)&&Distance(Pos(id),Pos(current))<=10*10)continue;
  AiOrder(id,1,Pos(aiAssault[id].target),aiAssault[id].target,frame,3);
 }
}
static bool AiAssaultDefenceAllowed(int id,int p,int threat,U32 frame){
 if(!AiAssaultCommitted(id,frame))return true;
 // A nearby worker is not a reason to abandon a committed production raid.
 // Actual military threats still interrupt; explicit ally requests own the unit.
 if(threat>0&&Worker(threat)&&AiProductionTargetRole(aiAssault[id].target)>=0)return false;
 // A raider may intercept an immediate danger on its own route. Distant
 // allied-area alarms do not continually pull the same assault force home.
 return threat>0&&Distance(Pos(id),Pos(threat))<=10*10;
}
static bool AiScoutOutmatched(int id,int p,int target){
 if(target<=0)return false;int enemies=0,friends=0;Point at=Pos(id);int sight=Unit(id)[28];if(sight<6)sight=6;if(sight>12)sight=12;
 for(int other=1;other<2048;++other){if(Thing(other)[1]!=2||Distance(at,Pos(other))>sight*sight)continue;
  // AiEnemy validates tracked neutral-owner waves separately: GoalUnit only
  // accepts participating clans and would exclude Last Stand/Convoy enemies.
  if(AiEnemy(p,other)){if(GoalSpotted(p,other)&&!Worker(other))++enemies;}
  else if(GoalUnit(other)&&GoalAllied(p,Thing(other)[24])&&AiCombat(other))++friends;
 }
 int maximum=Word((U8*)(0x4b3c38+Thing(id)[0]*32),1),hp=Word(Unit(id),16);
 return enemies>friends||(maximum>0&&hp*2<maximum);
}
static void AiStrategyReset(){memset(aiAssault,0,sizeof(aiAssault));memset(aiRetreat,0,sizeof(aiRetreat));}
