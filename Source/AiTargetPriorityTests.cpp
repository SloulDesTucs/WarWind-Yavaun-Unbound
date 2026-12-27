// Integration regressions use the same policy source and native substitutes.
#define main ExistingAiFixtureMain
#include "SkirmishAiTests.cpp"
#undef main
static void PriorityWorld(){World();for(int type=0;type<24;++type)*(U8*)(0x4b5e4c+type*24)=type%6;Thing(200)[1]=0;Obj(1,2,2,16,20,20);Obj(2,2,2,16,21,20);Obj(3,2,2,16,22,20);}
static bool Attacks(int target){if(count!=3)return false;for(int k=0;k<count;++k)if(seen[k].target!=target)return false;return true;}
int main(){
 if(VirtualAlloc((void*)0x400000,0x260000,0x3000,PAGE_EXECUTE_READWRITE)!=(void*)0x400000)return 77;
 for(int race=0;race<4;++race){
  PriorityWorld();Obj(200,3,1,race*6,50,20);Obj(201,3,1,race*6+1,51,20);Obj(202,3,1,race*6+2,40,20);
  Check(AiProductionTargetRole(200)==0&&AiProductionTargetRole(201)==1&&AiProductionTargetRole(202)==-1,"all racial Courthouses/Inns classified and ordinary Homes excluded");
  SkirmishAiTick(256,2);Check(Attacks(200),"nearer production target outranks ordinary building for each race");
 }
 PriorityWorld();Obj(200,3,1,2,40,20);Obj(201,3,1,1,50,20);SkirmishAiTick(256,2);Check(Attacks(201),"moderately farther Inn outranks nearby ordinary building");
 PriorityWorld();Obj(200,3,1,2,40,20);Obj(201,3,1,1,180,180);SkirmishAiTick(256,2);Check(Attacks(200),"bounded production bonus does not force cross-map chase");
 PriorityWorld();Obj(200,3,1,2,40,20);Obj(201,3,1,1,50,20);visible[201]=false;SkirmishAiTick(256,2);Check(Attacks(200),"hidden Inn does not enter objective selection");
 PriorityWorld();Obj(200,3,1,1,50,20);Obj(201,3,2,12,60,20);SkirmishAiTick(256,2);Check(Attacks(201),"exposed nearby leader is valuable during Annihilation");
 PriorityWorld();goalMode=1;Obj(200,3,1,1,50,20);Obj(201,3,2,12,180,180);SkirmishAiTick(256,2);Check(Attacks(201),"Assassinate prioritizes an exposed leader over production targets");
 PriorityWorld();goalMode=1;Obj(200,3,1,1,50,20);Obj(201,3,2,12,180,180);visible[201]=false;SkirmishAiTick(256,2);Check(Attacks(200),"Assassinate falls back to visible Inn when leader is hidden");
 PriorityWorld();Obj(200,3,1,1,50,20);Obj(201,1,1,0,40,20);SkirmishAiTick(256,2);Check(Attacks(200),"allied Courthouse never becomes an offensive objective");
 PriorityWorld();Obj(200,3,1,2,40,20);SkirmishAiTick(256,2);count=0;Obj(201,3,1,1,45,20);SkirmishAiTick(448,2);Check(count==0&&Word(Unit(1),2)==200,"new priority does not churn committed assault orders");
 PriorityWorld();Obj(200,3,1,1,50,20);Obj(201,3,2,16,25,20);SkirmishAiTick(256,2);Check(Attacks(201),"immediate hostile military still takes precedence over economic assault");
 PriorityWorld();Obj(200,3,1,1,50,20);reserved[1]=reserved[2]=reserved[3]=true;SkirmishAiTick(256,2);Check(count==0,"explicit allied control retains units");
 PriorityWorld();Obj(200,3,1,1,50,20);managedTactics[1]=managedTactics[2]=managedTactics[3]=true;SkirmishAiTick(256,2);Check(count==0,"Guard/Patrol retains units");
 PriorityWorld();Thing(100)[1]=Thing(249)[1]=0;Obj(200,3,1,1,50,20);Check(AiObjectiveDistance(2,200)<2*192*192,"buildingless clan scores from surviving units without integer overflow");
 for(int convoy=0;convoy<2;++convoy){PriorityWorld();waveMode=true;lastStandMode=convoy?1:2;Obj(200,0,2,7,50,20);Word(Unit(200),0)=200;lastStandOwned[200]=1;Obj(201,3,1,1,45,20);SkirmishAiTick(256,2);Check(Attacks(200),"Last Stand/Convoy preserve tracked hostile wave targeting");}
 PriorityWorld();Thing(200)[1]=0;for(int id=300;id<555;++id)Obj(id,3,1,2,180,180);Obj(700,3,1,1,50,20);SkirmishAiTick(256,2);Check(Attacks(700),"production target beyond 255 earlier object candidates remains eligible");
 PriorityWorld();Obj(200,3,1,1,26,20);Obj(201,3,2,13,24,20);for(int id=1;id<=3;++id){Word(Unit(id),2)=200;Unit(id)[21]=1;AiAssaultRemember(id,200,1);}SkirmishAiTick(256,2);Check(count==0&&Word(Unit(1),2)==200,"nearby worker does not pull a committed production raid off its Inn");
 Obj(202,3,2,16,24,21);count=0;SkirmishAiTick(448,2);Check(Attacks(202),"hostile military still interrupts a committed production raid");
 PriorityWorld();Thing(100)[1]=Thing(249)[1]=Thing(250)[1]=Thing(1)[1]=Thing(2)[1]=Thing(3)[1]=0;Obj(200,3,1,1,50,20);Check(AiObjectiveDistance(2,200)==2*192*192,"no surviving own positions returns bounded maximum");
 printf("PASS %d production-target priority checks. Live match effectiveness requires gameplay observation.\n",checks);return 0;
}
