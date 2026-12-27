// Race-aware spell preparation and tactical casts. Native actions retain costs,
// prerequisites, timers, mana expenditure, hit/conversion rolls and target rules.
struct AiStudyState{U32 at;U16 actor,site,ext;U8 type;U16 siteExt;U8 siteType;U32 progress;Point last;U8 retries;};
static AiStudyState aiStudy[9];static U32 aiSpellFrame[2048];
static U32 aiSeerFrame[9];
struct AiInsightAttempt{U32 frame;U16 ext;U8 owner,type,upgrades,mana;};
static AiInsightAttempt aiInsightAttempts[2048];
static int AiSpellDistance(Point a,Point b){int dx=a.x-b.x,dy=a.y-b.y;return dx*dx+dy*dy;}
static bool AiSpellCombat(int id){int role=AiRole(id);return role==4||(role>=7&&role<=13);}
static bool AiAssaultCommitted(int,U32);
static int AiSpellFirst(int race){return race==0?0:race==1?5:race==2?9:race==3?15:-1;}
static bool AiSpellKnown(int id,int spell){int race=Native(0x42b3c0,id),bit=spell-AiSpellFirst(race);return bit>=0&&bit<(race==2?6:5)&&(Unit(id)[39]&(1u<<bit));}
static bool AiSpellRange(int id,int target,int spell){int range=*(U8*)(0x4b63ef+spell*18);if(range==255)range=Unit(id)[28];if(range>Unit(id)[28])range=Unit(id)[28];return Near(Pos(id),Pos(target),range);}
static bool AiSpellAffordable(int id,int spell){return AiSpellKnown(id,spell)&&Unit(id)[18]>=*(U8*)(0x4b63ee+spell*18);}
// Validate native Insight requests as well as helper casts. Clan research gates
// learning only; an already-known self spell needs mana and a missing body part.
static bool AiInsightOrderAllowed(int id,int action,U32 frame){
 if(action!=67||id<1||id>=2048||!GoalUnit(id)||!AiPlayer(Thing(id)[24]))return true;
 if(!AiSpellKnown(id,17)||Unit(id)[18]<20||(Unit(id)[35]&31)==31)return false;
 U32 previous=aiSpellFrame[id];if(previous&&frame>=previous&&frame-previous<16*4)return false;
 AiInsightAttempt&m=aiInsightAttempts[id];
 if(!m.frame||frame<m.frame||m.ext!=Word(Thing(id),2)||m.owner!=Thing(id)[24]||m.type!=Thing(id)[0]||m.upgrades!=(Unit(id)[35]&31)||m.mana!=Unit(id)[18])
  m={frame,Word(Thing(id),2),Thing(id)[24],Thing(id)[0],(U8)(Unit(id)[35]&31),Unit(id)[18]};
 aiSpellFrame[id]=frame?frame:1;return true;
}
static void AiInsightRecoveryTick(int p,U32 frame){
 for(int id=1;id<2048;++id){AiInsightAttempt&m=aiInsightAttempts[id];if(!m.frame||m.owner!=p)continue;
  if(frame<m.frame||!GoalUnit(id)||Thing(id)[24]!=p||Word(Thing(id),2)!=m.ext||Thing(id)[0]!=m.type||
     (Unit(id)[35]&31)!=m.upgrades||Unit(id)[18]!=m.mana){m=AiInsightAttempt{};continue;}
  if(frame-m.frame<16*8)continue;
  if((Unit(id)[21]==0||Unit(id)[21]==67)&&AiSpellKnown(id,17)&&Unit(id)[18]>=20&&(Unit(id)[35]&31)!=31)
   Native(0x45486c,id); // Patched native effect: exactly one paid missing upgrade.
  m=AiInsightAttempt{};
 }
}
static bool AiFriendlyArea(int p,Point center,int radius,int except=0){
 for(int id=1;id<2048;++id)if(id!=except&&(GoalUnit(id)||AiBuilding(id))&&GoalAllied(p,Thing(id)[24])){
  int rx=radius,ry=radius;if(AiBuilding(id)&&Thing(id)[0]<24){U8*d=(U8*)(0x4b5e4c+Thing(id)[0]*24);rx+=d[7]/2;ry+=d[8]/2;}
  if(Abs(Pos(id).x-center.x)<=rx&&Abs(Pos(id).y-center.y)<=ry)return true;
 }return false;
}
// Study movement must never carry a friendly building as an attack target.
// Native action 0 is plain movement; action 1 with a nonzero target attacks it.
static bool AiStudySite(int site,int p){return AiBuilding(site)&&Thing(site)[24]==p&&Thing(site)[0]<24&&*(U8*)(0x4b5e4c+Thing(site)[0]*24)==5;}
static bool AiStudyInside(int id,int site){
 if(!AiStudySite(site,Thing(id)[24]))return false;
 Point pos=Pos(id),origin=Pos(site);U8*d=(U8*)(0x4b5e4c+Thing(site)[0]*24);int width=d[7],height=d[8];
 return width>0&&width<=16&&height>0&&height<=16&&pos.x>=origin.x&&pos.y>=origin.y&&pos.x<origin.x+width&&pos.y<origin.y+height&&(U16)Native(0x44ae44,pos.x,pos.y)==Thing(site)[0]+1;
}
static bool AiStudying(int id,U32 frame){
 if(id<1||id>=2048)return false;int p=Thing(id)[24];if(p<1||p>8)return false;AiStudyState&m=aiStudy[p];if(m.actor!=id)return false;
 if(!AiPlayer(p)||!GoalUnit(id)||Word(Thing(id),2)!=m.ext||Thing(id)[0]!=m.type||!AiStudySite(m.site,p)||Word(Thing(m.site),2)!=m.siteExt||Thing(m.site)[0]!=m.siteType||AllyRequestedUnit(id,frame)||TacticsManaged(id)||frame<m.at||frame-m.at>16*90){m=AiStudyState{};return false;}return true;
}
static Point AiSiteCenter(int site){Point p=Pos(site);U8*d=(U8*)(0x4b5e4c+Thing(site)[0]*24);p.x+=d[7]/2;p.y+=d[8]/2;return p;}
static bool AiStudyMove(int id,int site,U32 frame){Point to=AiSiteCenter(site);if(!Inside(to)||!Native(0x48198c,Pos(id).x,Pos(id).y,to.x,to.y))return false;AiOrder(id,0,to,0,frame,4);return true;}
static U32 AiStudySpellBit(int race,int spell){int first=AiSpellFirst(race),slot=spell-first;return first>=0&&slot>=0&&slot<(race==2?6:5)?*(U32*)(0x4b6310+race*54+slot*9):0;}
static bool AiStudyCanLearn(int id,int race,int spell,U8*clan){U32 bit=AiStudySpellBit(race,spell);return bit&&((U32)Native(0x455674,AiRole(id),id,(int)clan)&bit);}
static int AiStudyWanted(int id,int race){
 if(race==2){if(AiRole(id)==10&&!AiSpellKnown(id,13))return 13;if(!AiSpellKnown(id,11))return 11;if(!AiSpellKnown(id,12))return 12;}
 if(race==0){if((Thing(id)[0]==12||Thing(id)[0]==21)&&!AiSpellKnown(id,0))return 0;if(AiRole(id)==10&&!AiSpellKnown(id,4))return 4;if(!AiSpellKnown(id,2))return 2;}
 if(race==1){if(!AiSpellKnown(id,6))return 6;if(!AiSpellKnown(id,5))return 5;}
 if(race==3&&(AiRole(id)==9||AiRole(id)==10)){
  U8*clan=(U8*)(0x5440f8+(Thing(id)[24]-1)*257);
  if(!AiSpellKnown(id,16))return 16;
  if(!AiSpellKnown(id,15))return 15;
  if(!AiSpellKnown(id,18))return 18;
 }
 return -1;
}
// Keep racial priority, but skip spells whose current native learning mask or
// price prevents study. Research remains handled separately by the native path.
static int AiStudyAvailable(int id,int race,U8*clan){
 int priorities[4]={-1,-1,-1,-1},count=0;
 if(race==0){if(Thing(id)[0]==12||Thing(id)[0]==21)priorities[count++]=0;if(AiRole(id)==10)priorities[count++]=4;priorities[count++]=2;}
 if(race==1){priorities[count++]=6;priorities[count++]=5;}
 if(race==2){if(AiRole(id)==10)priorities[count++]=13;priorities[count++]=11;priorities[count++]=12;}
 if(race==3&&(AiRole(id)==9||AiRole(id)==10)){priorities[count++]=16;priorities[count++]=15;priorities[count++]=18;}
 for(int i=0;i<count;++i){int spell=priorities[i];if(!AiSpellKnown(id,spell)&&AiStudyCanLearn(id,race,spell,clan)&&(U32)Native(0x4516e4,spell,id)<=*(U32*)(clan+44))return spell;}
 return -1;
}
static void AiPrepareSpells(int p,U32 frame){
 if(!AiPlayer(p))return;
 // Repair only the diagnosed stale self-facility attack in owned AI casters.
 // Human commands, allied pings and productive/special native tasks are excluded.
 for(int unit=1;unit<2048;++unit)if(Thing(unit)[24]==p&&(AiRole(unit)==9||AiRole(unit)==10)&&Unit(unit)[21]==1&&!AllyRequestedUnit(unit,frame)&&!TacticsManaged(unit)&&AiReady(unit,frame)&&AiStudySite(Word(Unit(unit),2),p))AiOrder(unit,0,Pos(unit),0,frame,4);
 int race=*(U8*)(0x544122+(p-1)*257);U8*clan=(U8*)(0x5440f8+(p-1)*257);if(*(U32*)(clan+44)<100)return;
 AiStudyState&m=aiStudy[p];int id=m.actor;
 if(id&&!AiStudying(id,frame))id=0;
 if(id){
  if(Unit(id)[21]>1){if(Unit(id)[21]>=19&&Unit(id)[21]<=48)m.at=m.progress=frame;return;}
  Point pos=Pos(id);if(pos.x!=m.last.x||pos.y!=m.last.y){m.progress=frame;m.last=pos;}
  if(!AiStudyInside(id,m.site)){
   if(frame<m.progress||frame-m.progress>=16*12){if(m.retries>=2||!AiStudyMove(id,m.site,frame)){m=AiStudyState{};return;}++m.retries;m.progress=frame;}
   return;
  }
  int definition=Thing(m.site)[0]+1;
  int spell=AiStudyAvailable(id,race,clan),role=AiRole(id);
  // Spell learning uses native action 125 with a spell index, not its task ID.
  if(spell>=0&&AiStudyCanLearn(id,race,spell,clan)&&(U32)Native(0x4516e4,spell,id)<=*(U32*)(clan+44)){AiOrder(id,125,pos,spell,frame,4);m=AiStudyState{};return;}
  U32 research=*(U32*)(clan+44)>=100?(U32)Native(0x4500b0,definition-1,role,(int)clan):0;
  if(research){AiOrder(id,99,pos,0,frame,4);m=AiStudyState{};return;}
  m=AiStudyState{};return;
 }
 // Only one study trip per clan; preserve pings, combat and productive work.
 int site=0;for(int t=1;t<2048;++t)if(AiStudySite(t,p)){site=t;break;}if(!site)return;
 for(int priority=0;priority<(race==0?2:1);++priority)
 for(int unit=1;unit<2048;++unit)if(Thing(unit)[24]==p&&(AiRole(unit)==9||AiRole(unit)==10||(race==0&&Thing(unit)[0]==12)||(race==2&&Thing(unit)[0]==56)||(race==3&&(AiRole(unit)==5||AiRole(unit)==7)))&&Unit(unit)[21]<=1&&!AllyRequestedUnit(unit,frame)&&!TacticsManaged(unit)&&!AiLocalFight(unit,p)&&!AiAssaultCommitted(unit,frame)&&AiReady(unit,frame)){
  if(race==0){bool revealStudent=(Thing(unit)[0]==12||Thing(unit)[0]==21)&&!AiSpellKnown(unit,0);if((priority==0)!=revealStudent)continue;}
  int spell=AiStudyAvailable(unit,race,clan);bool canLearn=spell>=0&&AiStudyCanLearn(unit,race,spell,clan)&&(U32)Native(0x4516e4,spell,unit)<=*(U32*)(clan+44);U32 research=*(U32*)(clan+44)>=100?(U32)Native(0x4500b0,Thing(site)[0],AiRole(unit),(int)clan):0;
  // Do not pull an army caster home for a spell its native learning mask rejects.
  if(!canLearn&&!research)continue;
  // Prefer the nearest reachable owned temple instead of repeatedly using
  // the first object-table temple, which may be remote or inaccessible.
  int nearest=0,bestDistance=0x7fffffff;
  for(int candidate=1;candidate<2048;++candidate)if(AiStudySite(candidate,p)){
   Point destination=AiSiteCenter(candidate);int distance=AiSpellDistance(Pos(unit),destination);
   if(distance<bestDistance&&Inside(destination)&&Native(0x48198c,Pos(unit).x,Pos(unit).y,destination.x,destination.y)){nearest=candidate;bestDistance=distance;}
  }
  if(!nearest)continue;site=nearest;
  if(!AiStudyMove(unit,site,frame))continue;
  m={frame,(U16)unit,(U16)site,Word(Thing(unit),2),Thing(unit)[0],Word(Thing(site),2),Thing(site)[0],frame,Pos(unit),0};break;
 }
}
static bool AiCastChoice(int id,int target,int spell,U32 frame){
 if(!AiSpellAffordable(id,spell)||!AiSpellRange(id,target,spell))return false;
 AiOrder(id,50+spell,Pos(target),target,frame,1);aiSpellFrame[id]=frame;return true;
}
struct AiBoncaMission{U32 at;U16 target,ext;};
static AiBoncaMission aiBoncaMission[9];
struct AiBoncaSighting{Point pos;U16 ext;bool known;};
static AiBoncaSighting aiBoncaSightings[9][2048];
static void AiHerdmasterCare(int p,U32 frame){
 if(*(U8*)(0x544122+(p-1)*257)!=3)return;
 // Only visible animals update memory. Hidden animals never disclose their movement.
 for(int t=1;t<2048;++t)if(GoalSpotted(p,t)){
  AiBoncaSighting&m=aiBoncaSightings[p][t];
  if(Thing(t)[1]==2&&Thing(t)[0]==0&&Thing(t)[24]==0&&Word(Thing(t),2)>0&&Word(Thing(t),2)<255&&Word(Unit(t),0)==t&&Word(Unit(t),16)>0)m={Pos(t),Word(Thing(t),2),true};
  else m.known=false;
 }
 int home=0;for(int t=1;t<2048;++t)if(AiBuilding(t)&&Thing(t)[24]==p){home=t;if(*(U8*)(0x4b5e4c+Thing(t)[0]*24)==0)break;}
 U8 claimed[2048]={};
 for(int id=1;id<2048;++id)if(AiRole(id)&&Thing(id)[24]==p&&Thing(id)[0]==45){
  Unit(id)[39]|=16u;
  if(Unit(id)[21]>1||!AiReady(id,frame)||AiLocalFight(id,p))continue;
  int choice=0,best=0x7fffffff;
  if(AiSpellAffordable(id,19))for(int t=1;t<2048;++t){AiBoncaSighting&m=aiBoncaSightings[p][t];if(!m.known||claimed[t])continue;
   if(Near(Pos(id),m.pos,2)&&!GoalSpotted(p,t)){m.known=false;continue;}
   int d=AiSpellDistance(Pos(id),m.pos);if(d<best){best=d;choice=t;}
  }
  if(choice){claimed[choice]=1;AiBoncaSighting&m=aiBoncaSightings[p][choice];
   if(GoalSpotted(p,choice)&&AiSpellRange(id,choice,19)){AiCastChoice(id,choice,19,frame);continue;}
   Point from=Pos(id),approach=m.pos;bool found=false;
   for(int dy=-2;dy<=2;++dy)for(int dx=-2;dx<=2;++dx){Point to={(short)(m.pos.x+dx),(short)(m.pos.y+dy)};
    if(!Inside(to)||!Native(0x48198c,from.x,from.y,to.x,to.y))continue;
    if(!found||AiSpellDistance(from,to)<AiSpellDistance(from,approach)){approach=to;found=true;}}
   if(found){AiOrder(id,0,approach,0,frame,4);continue;}
  }
  if(home&&!Near(Pos(id),Pos(home),6))AiOrder(id,0,Pos(home),0,frame,4);
 }
}
// Keep one woodland caster at home. Tree Growth is issued only on visible,
// eligible harvested ground; the native spell owns mana and occupancy checks.
static void AiWoodlandCare(int p,U32 frame){
 if(*(U8*)(0x544122+(p-1)*257)!=2)return;
 int keeper=0;for(int id=1;id<2048;++id)if(Thing(id)[24]==p&&AiRole(id)&&(Thing(id)[0]==40||Thing(id)[0]==56)&&AiSpellKnown(id,11)){keeper=id;break;}
 aiWoodKeeper[p]=(U16)keeper;if(!keeper)return;
 if(Unit(keeper)[21]>1||!AiReady(keeper,frame)||AiStudying(keeper,frame)||AiLocalFight(keeper,p)||AllyRequestedUnit(keeper,frame)||TacticsManaged(keeper))return;
 int home=0;for(int id=1;id<2048;++id)if(AiBuilding(id)&&Thing(id)[24]==p&&Thing(id)[0]==12){home=id;break;}if(!home)return;
 Point center=Pos(home),bestPoint={};int best=-1;
 for(int y=-28;y<=28;++y)for(int x=-28;x<=28;++x){Point to={(short)(center.x+x),(short)(center.y+y)};
  if(!Inside(to)||!Native(0x42aa9c,p-1,1,to.x/2,to.y/2))continue;
  int fertile=0,wood=0;
  for(int dy=-2;dy<=2;++dy)for(int dx=-2;dx<=2;++dx){Point q={(short)(to.x+dx),(short)(to.y+dy)};if(!Inside(q))continue;
   unsigned terrain=*(U16*)(0x4f1f28+(q.y*192+q.x)*2)&0xf800;
   if(terrain>=0x1000&&terrain<=0x2800)++fertile;if(Native(0x424e4c,q.x,q.y))++wood;
  }
  if(fertile<4)continue;
  int score=fertile*100+wood*5-Distance(center,to);if(score>best&&Native(0x48198c,Pos(keeper).x,Pos(keeper).y,to.x,to.y)){best=score;bestPoint=to;}
 }
 if(best<0)return;
 if(Near(Pos(keeper),bestPoint,3)){if(AiSpellAffordable(keeper,11)){AiOrder(keeper,61,bestPoint,0,frame,4);aiSpellFrame[keeper]=frame;}}
 else AiOrder(keeper,0,bestPoint,0,frame,4);
}
// Healing follows the native twelve-mana pulse and base-HP ceiling. Hidden or
// unhired Inn visitors and other non-unit categories must not become targets.
static int AiHealingTarget(int caster,int p,const U8*claimed,int spell=16){
 int choice=0,best=-1;
 for(int target=1;target<2048;++target)if(!claimed[target]&&GoalUnit(target)&&Thing(target)[1]==2&&Thing(target)[0]<=70&&GoalAllied(p,Thing(target)[24])&&(Flags(Thing(target))&0x80)&&!(Flags(Thing(target))&0x200026)&&GoalSpotted(p,target)&&AiSpellRange(caster,target,spell)&&(spell!=12||!Thing(target)[27])){
  int hp=Word(Unit(target),16),maximum=Word((U8*)(0x4b3c38+Thing(target)[0]*32),1),missing=maximum-hp;
  if(hp<=0||maximum<=0||missing<8)continue;
  int score=missing*100/maximum+(GoalLeader(target)?20:0)+(AiRole(target)>=7?10:0);
  if(score>best){best=score;choice=target;}
 }return choice;
}
static void AiTacticalSpells(int p,U32 frame){
 if(!AiPlayer(p))return;U8 healingClaimed[2048]={};
 for(int id=1;id<2048;++id)if(Thing(id)[24]==p&&!AiThaReserved(id)&&(AiRole(id)==9||AiRole(id)==10)&&Unit(id)[21]<=1&&!(Flags(Thing(id))&2)&&!AllyRequestedUnit(id,frame)&&!TacticsManaged(id)&&!AiStudying(id,frame)&&(!aiSpellFrame[id]||frame<aiSpellFrame[id]||frame-aiSpellFrame[id]>=16*4)){
  int race=*(U8*)(0x544122+(p-1)*257),choice=0,best=-1;
  if(race==2&&AiSpellAffordable(id,12)){int target=AiHealingTarget(id,p,healingClaimed,12);if(target&&AiCastChoice(id,target,12,frame)){healingClaimed[target]=1;continue;}}
  if(race==3){
   if(AiSpellAffordable(id,16)){int target=AiHealingTarget(id,p,healingClaimed);if(target&&AiCastChoice(id,target,16,frame)){healingClaimed[target]=1;continue;}}
   // A single prepared Shaman accelerates the economic workforce. The
   // native buff marker prevents replacing an already active PVQ effect.
   bool casted=false;
   if(AiSpellAffordable(id,18)){
    for(int pass=0;pass<2&&!casted;++pass)for(int target=1;target<2048;++target)
     if(Thing(target)[24]==p&&GoalUnit(target)&&Thing(target)[1]==2&&(Flags(Thing(target))&0x80)&&!(Flags(Thing(target))&0x200026)&&!Thing(target)[27]&&GoalSpotted(p,target)&&
        (pass==0?Worker(target):AiSpellCombat(target))&&AiCastChoice(id,target,18,frame)){casted=true;break;}
   }
   if(casted)continue;
   // Seer is a point spell, with native map-range rather than unit sight.
   // Reveal a spotted hostile base at most once per nominal minute per clan.
   if(AiSpellAffordable(id,15)&&(!aiSeerFrame[p]||frame<aiSeerFrame[p]||frame-aiSeerFrame[p]>=16*60)){
    for(int target=1;target<2048;++target)if(AiBuilding(target)&&AiEnemy(p,target)&&GoalSpotted(p,target)&&
      AiSpellDistance(Pos(id),Pos(target))<=192*192){
     AiOrder(id,65,Pos(target),0,frame,1);aiSpellFrame[id]=aiSeerFrame[p]=frame;break;
    }
   }
   continue;
  }
  for(int target=1;target<2048;++target)if(AiEnemy(p,target)&&GoalSpotted(p,target)){
   if(race==2&&AiBuilding(target)&&!AiLeaderlessBuilding(target)&&AiSpellAffordable(id,13)&&AiSpellRange(id,target,13)&&!AiFriendlyArea(p,Pos(target),4)){
    int value=AiBuildingHp(target)+(AiProductionTargetRole(target)>=0?10000:0);if(value>best){best=value;choice=target;}
   }
  }
  if(choice&&AiCastChoice(id,choice,13,frame))continue;
  if(race==1){
   int building=0,buildingScore=-1,enemy=0,enemyScore=-1;
   for(int t=1;t<2048;++t)if(AiEnemy(p,t)&&GoalSpotted(p,t)){
    if(AiBuilding(t)&&!AiLeaderlessBuilding(t)&&AiSpellAffordable(id,6)&&AiSpellRange(id,t,6)){
     int score=(AiProductionTargetRole(t)>=0?10000:0)-AiSpellDistance(Pos(id),Pos(t));
     if(score>buildingScore){buildingScore=score;building=t;}
    }
    if(GoalUnit(t)&&Thing(t)[1]==2&&AiSpellAffordable(id,5)&&AiSpellRange(id,t,5)&&!AiFriendlyArea(p,Pos(t),3,id)){
     int nearby=0;for(int n=1;n<2048;++n)if(AiEnemy(p,n)&&GoalUnit(n)&&GoalSpotted(p,n)&&Near(Pos(n),Pos(t),3))++nearby;
     bool shaman=Thing(t)[0]==50;
     int score=nearby*100+(shaman?500:0);
     if((nearby>=2||shaman)&&score>enemyScore){enemyScore=score;enemy=t;}
    }
   }
   if(building&&AiCastChoice(id,building,6,frame))continue;
   if(enemy&&AiCastChoice(id,enemy,5,frame))continue;
   continue;
  }
  for(int target=1;target<2048;++target)if(AiEnemy(p,target)&&GoalSpotted(p,target)){
   if(race==0&&Thing(target)[1]==2&&!Worker(target)&&!GoalLeader(target)){
    if((Thing(target)[0]>=12||(Thing(target)[0]!=2&&Thing(target)[0]!=4&&Thing(target)[0]!=6&&Thing(target)[0]!=8&&Thing(target)[0]!=9))&&Word(Unit(target),16)<180&&AiCastChoice(id,target,4,frame))break;
    if(AiSpellAffordable(id,2)&&AiSpellRange(id,target,2)&&!AiFriendlyArea(p,Pos(target),4,id)){
     int enemies=0;for(int t=1;t<2048;++t)if(AiEnemy(p,t)&&GoalSpotted(p,t)&&Thing(t)[1]==2&&!Worker(t)&&!GoalLeader(t)&&Near(Pos(t),Pos(target),4)&&Unit(t)[21]!=4)++enemies;
     if(enemies>=2&&AiCastChoice(id,target,2,frame))break;
    }
   }
   if(race==1&&AiBuilding(target)&&AiCastChoice(id,target,6,frame))break;
   if(race==1&&Thing(target)[1]==2&&AiCastChoice(id,target,5,frame))break;
  }
 }
}
