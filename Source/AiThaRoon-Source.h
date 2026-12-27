// A single transport strike team per clan. Remember positions only when spotted.
struct AiThaMission{U16 vehicle,ve,crew[3],ext[3],leader,leaderExt;Point target;U32 at,clock;U8 phase,scan;Point bases[8];bool known[8];};
static AiThaMission aiTha[9];
static void AiThaReset(){memset(aiTha,0,sizeof(aiTha));}
static bool AiThaLiving(int id,int p,int type=-1){return id>0&&id<2048&&GoalUnit(id)&&Thing(id)[1]==2&&Thing(id)[24]==p&&Word(Thing(id),2)<255&&Word(Unit(id),16)>0&&(type<0||Thing(id)[0]==type);}
static bool AiThaReserved(int id){
 if(id<=0||id>=2048)return false;int p=Thing(id)[24];if(p<1||p>8||!AiPlayer(p)||*(U8*)(0x544122+(p-1)*257)!=0)return false;
 if(Thing(id)[0]==12)return true;
 if(Thing(id)[0]==21){for(int t=1;t<id;++t)if(AiThaLiving(t,p,21))return false;return true;}
 for(int i=0;i<3;++i)if(aiTha[p].crew[i]==id&&aiTha[p].ext[i]==Word(Thing(id),2))return true;return false;
}
static bool AiThaVehicle(int id,int p){return id>0&&id<2048&&Thing(id)[1]==3&&Thing(id)[0]==2&&Thing(id)[24]==p&&Word(Thing(id),2)<100&&Word(Truck(id),0)==id;}
static void AiThaTick(int p,U32 frame){
 if(*(U8*)(0x544122+(p-1)*257)!=0)return;AiThaMission&m=aiTha[p];
 if(frame<m.clock)m=AiThaMission{};m.clock=frame;
 int home=0;for(int t=1;t<2048;++t)if(AiBuilding(t)&&Thing(t)[24]==p){home=t;if(AiProductionTargetRole(t)==0)break;}if(!home)return;
 for(int t=1;t<2048;++t)if(AiEnemy(p,t)&&GoalSpotted(p,t)&&AiProductionTargetRole(t)>=0){int owner=Thing(t)[24];m.bases[owner-1]=Pos(t);m.known[owner-1]=true;}
 // Learn through the shared paid study service; hold the leader and one Psionic at home.
 for(int id=1;id<2048;++id)if(AiThaLiving(id,p)&&(Thing(id)[0]==12||Thing(id)[0]==21)&&AiThaReserved(id)&&!AiStudying(id,frame)&&!AllyRequestedUnit(id,frame)&&!TacticsManaged(id)&&Unit(id)[21]<=1){
  if(!Near(Pos(id),Pos(home),8)){if(AiReady(id,frame))AiOrder(id,0,Pos(home),0,frame,4);continue;}
  if(AiSpellAffordable(id,0)&&(!aiSpellFrame[id]||frame<aiSpellFrame[id]||frame-aiSpellFrame[id]>=16*30)){
   Point target={(short)(9+(m.scan%10)*18),(short)(9+((m.scan/10)%10)*18)};
   if(m.scan<9)target={(short)(9+(m.scan%3)*87),(short)(9+(m.scan/3)*87)};bool found=false;
   for(int n=0;m.scan%3&&n<8;++n){int index=(m.scan+n)%8;if(m.known[index]&&!GoalAllied(p,index+1)){target=m.bases[index];found=true;break;}}
   (void)found;++m.scan;AiOrder(id,50,target,0,frame,1);aiSpellFrame[id]=frame;
  }
 }
 bool valid=AiThaVehicle(m.vehicle,p)&&Word(Thing(m.vehicle),2)==m.ve;
 if(!valid){m.vehicle=0;m.phase=0;for(int i=0;i<3;++i)m.crew[i]=0;
  for(int v=1;v<2048;++v)if(AiThaVehicle(v,p)&&UndrivenTruck(v)){m.vehicle=(U16)v;m.ve=Word(Thing(v),2);break;}}
 if(!m.vehicle)return;int v=m.vehicle;bool loss=false;int count=0;
 for(int i=0;i<3;++i){int id=m.crew[i];if(id&&(!AiThaLiving(id,p,20)||Word(Thing(id),2)!=m.ext[i])){m.crew[i]=0;loss=true;}if(m.crew[i])++count;}
 if(loss&&m.phase){m.phase=3;m.at=frame;}
 if(m.phase==0){
  if(!Near(Pos(v),Pos(home),8)){if(frame%64<16)Order(v,1,Pos(home));return;}
  for(int i=0;i<3;++i)if(!m.crew[i])for(int id=1;id<2048;++id)if(AiThaLiving(id,p,20)&&AiRole(id)&&!AiThaReserved(id)&&!AllyRequestedUnit(id,frame)&&!TacticsManaged(id)&&!AiStudying(id,frame)&&Unit(id)[21]<=1&&Near(Pos(id),Pos(home),14)){m.crew[i]=(U16)id;m.ext[i]=Word(Thing(id),2);aiAssault[id]=AiAssaultIntent{};break;}
  bool ready=true;for(int i=0;i<3;++i){int id=m.crew[i];if(!id){ready=false;continue;}if(Unit(id)[18]<*(U8*)(0x4b3c38+Thing(id)[0]*32+18)){ready=false;continue;}Job j={};j.vehicle=v;j.worker=id;j.owner=p;if(!Board(j)){ready=false;if(AiReady(id,frame))AiOrder(id,0,Pos(v),0,frame,4);}}
  if(!ready){if(count<3&&AiReady(v,frame))AiStartTraining(p,16,frame);return;}
  for(int t=1;t<2048;++t)if(AiEnemy(p,t)&&GoalLeader(t)&&GoalSpotted(p,t)){m.leader=(U16)t;m.leaderExt=Word(Thing(t),2);m.target=Pos(t);m.phase=1;m.at=frame;Order(v,1,m.target);break;}
  return;
 }
 if(m.phase==1){
  if(frame-m.at>16*90){m.phase=3;m.at=frame;return;}
  if(GoalUnit(m.leader)&&Word(Thing(m.leader),2)==m.leaderExt&&GoalSpotted(p,m.leader))m.target=Pos(m.leader);
  if(!Near(Pos(v),m.target,3)){if(frame%64<16)Order(v,1,m.target);return;}
  bool unloaded=true;for(int i=0;i<3;++i)if(m.crew[i]){Job j={};j.vehicle=v;j.worker=m.crew[i];j.owner=p;if(!Exit(j))unloaded=false;}if(unloaded){m.phase=2;m.at=frame;}return;
 }
 if(m.phase==2){
  bool retreat=!AiEnemy(p,m.leader)||!GoalSpotted(p,m.leader)||Word(Thing(m.leader),2)!=m.leaderExt||frame-m.at>16*25;
  for(int i=0;i<3;++i){int id=m.crew[i];if(!id){retreat=true;continue;}if(Unit(id)[18]<10||Word(Unit(id),16)<25)retreat=true;
   if(!retreat&&Unit(id)[21]<=1&&AiSpellAffordable(id,1))AiCastChoice(id,m.leader,1,frame);}
  if(!retreat)return;m.phase=3;m.at=frame;
 }
 if(m.phase==3){
  bool aboard=true;for(int i=0;i<3;++i)if(m.crew[i]){int id=m.crew[i];Job j={};j.vehicle=v;j.worker=id;j.owner=p;if(PassengerSlot(v,id)<0){aboard=false;if(Unit(id)[21]>1)Stop(id);if(!Board(j)&&AiReady(id,frame))AiOrder(id,0,Pos(v),0,frame,4);}}
  if(!aboard&&frame-m.at<16*30)return;Order(v,1,Pos(home));m.phase=4;return;
 }
 if(m.phase==4&&Near(Pos(v),Pos(home),8)){for(int i=0;i<3;++i)if(m.crew[i]){Job j={};j.vehicle=v;j.worker=m.crew[i];j.owner=p;Exit(j);}m.phase=0;}
}
