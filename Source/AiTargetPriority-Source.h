// Strategic objectives use only the enemy identities accepted by the caller's
// visibility/detection gate. Bonuses are bounded in squared map-tile distance;
// an impractical remote building must not beat every nearer objective forever.
static int AiProductionTargetRole(int id){
 if(!AiBuilding(id)||Thing(id)[0]>=24)return -1;
 int role=*(U8*)(0x4b5e4c+Thing(id)[0]*24);return role==0||role==1?role:-1;
}
static bool AiClanLeaderAlive(int owner){for(int id=1;id<2048;++id)if(Thing(id)[24]==owner&&GoalLeader(id))return true;return false;}
static bool AiLeaderlessBuilding(int id){return AiBuilding(id)&&!AiClanLeaderAlive(Thing(id)[24]);}
static int AiObjectiveDistance(int p,int target){
 int distance=AiHomeDistance(p,Pos(target));
 if(distance==0x7fffffff){
  // A clan without buildings can still use its surviving army's position.
  for(int id=1;id<2048;++id)if(Thing(id)[24]==p&&GoalUnit(id)){
   int d=Distance(Pos(id),Pos(target));if(d<distance)distance=d;
  }
 }
 const int maximum=2*192*192;
 if(distance<0||distance>maximum)return maximum;return distance;
}
static int AiObjectiveScore(int p,int target){
 int score=AiObjectiveDistance(p,target);
 if(AiLeaderlessBuilding(target))return score+0x1000000;
 if(GoalUnit(target)&&!AiBuilding(target)&&!AiClanLeaderAlive(Thing(target)[24]))score-=0x100000;
 if(GoalLeader(target)){
  // Assassinate retains its explicit win condition. Annihilation instead gets
  // a bounded bonus: killing a leader cripples recruitment but does not win it.
  score-=GoalRunning()&&goalMode==1?0x10000000:64*64;
 }else if(AiProductionTargetRole(target)>=0)score-=48*48;
 return score;
}
