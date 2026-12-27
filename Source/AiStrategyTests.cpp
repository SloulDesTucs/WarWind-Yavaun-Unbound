// Exercise the same shared policy source used by the payload, with fixed native
// arrays and deterministic path/query substitutes. No live game is attached.
#define main ExistingAiPolicyFixtureMain
#include "SkirmishAiTests.cpp"
#undef main
int main(){
 if(VirtualAlloc((void*)0x400000,0x260000,0x3000,PAGE_EXECUTE_READWRITE)!=(void*)0x400000)return 77;
 World();Obj(1,2,2,16,23,20);Obj(2,2,2,16,24,20);Obj(3,2,2,16,25,20);SkirmishAiTick(256,2);
 Check(count==3&&AiAssaultCommitted(1,256)&&AiAssaultCommitted(2,256)&&AiAssaultCommitted(3,256),"a real assembled assault records the common objective for its members");
 count=0;Obj(201,3,1,0,160,170);SkirmishAiTick(448,2);Check(count==0&&Word(Unit(1),2)==200,"new distant objective does not repeatedly redirect a committed squad");
 Check(AiAssaultCommitted(1,1000000),"one game-clock jump does not instantly expire assault commitment");
 reserved[1]=true;Check(!AiAssaultCommitted(1,1000000),"an explicit allied request releases automatic assault intent");reserved[1]=false;
 World();Obj(1,2,2,16,90,100);Obj(2,2,2,16,95,100);Obj(101,1,1,0,100,100);Obj(201,3,2,16,103,100);Word(Unit(1),2)=200;Unit(1)[21]=1;AiAssaultRemember(1,200,256);SkirmishAiTick(512,2);
 Check(count==1&&seen[0].id==2&&seen[0].target==201&&Word(Unit(1),2)==200,"nearby free defender responds while distant defence alarm preserves assault");
 count=0;*(Point*)(Thing(201)+4)={97,100};SkirmishAiTick(704,2);Check(count>=1&&Word(Unit(1),2)==201&&AiAssaultCommitted(1,704),"committed troops still engage immediate enemies without losing their main objective");
 Thing(201)[1]=0;Unit(1)[21]=0;Word(Unit(1),2)=0;count=0;AiAssaultTick(2,896);Check(count==1&&seen[0].id==1&&seen[0].target==200,"after immediate combat the troop resumes its squad objective");
 World();Obj(1,2,2,16,23,20);AiAssaultRemember(1,200,256);Word(Unit(1),2)=200;Unit(1)[21]=19;count=0;AiAssaultTick(2,448);Check(count==0&&AiAssaultCommitted(1,448),"a native productive or spell task is not interrupted and keeps its return intent");
 Unit(1)[21]=0;Word(Unit(1),2)=0;AiAssaultTick(2,640);Check(count==1&&seen[0].target==200,"completed temporary work can return to the same assault");
 World();Obj(1,2,2,16,23,20);AiAssaultRemember(1,200,256);Word(Thing(1),2)++;Check(!AiAssaultCommitted(1,300),"changed actor extension cannot inherit an earlier assault");
 World();Obj(1,2,2,16,23,20);AiAssaultRemember(1,200,256);Thing(200)[0]++;Check(!AiAssaultCommitted(1,300),"changed target identity releases the old assault");
 World();Obj(1,2,2,16,23,20);AiAssaultRemember(1,200,256);visible[200]=false;Check(!AiAssaultCommitted(1,300),"lost target visibility releases intent without inventing hidden knowledge");
 World();Obj(1,2,2,16,23,20);AiAssaultRemember(1,200,256);for(int n=1;n<=16;++n)AiAssaultCommitted(1,256+n*64);Check(!AiAssaultCommitted(1,256+16*64),"commitment eventually expires across real distinct policy observations");
 World();Obj(1,2,2,16,90,100);Word(Unit(1),2)=200;Unit(1)[21]=1;Obj(200,3,1,0,170,100);Obj(2,2,2,16,20,20);count=0;AiStalledRaids(2,256);AiStalledRaids(2,1000);Check(count==0,"unchanged distant building HP during travel is not treated as an arrived stalled raid");
 World();*(U8*)(0x544122+257)=0;*(U8*)(0x4b3c38+16*32)=5;Obj(1,2,2,16,20,20);reserved[1]=true;Obj(2,2,2,16,100,100);Obj(200,3,2,16,103,100);Obj(201,3,2,16,103,101);Obj(202,3,2,16,104,101);
 Check(AiRangedScout(2),"fixture actor is a ThaRoon combat scout rather than the reserved explorer");
 AiOrder(2,1,Pos(200),200,256,3);count=0;AiScouts(2,257);Check(count==1&&seen[0].id==2&&seen[0].code==0&&seen[0].target==0,"new numerical danger retreats a combat scout even just after its assault order");Check(AiRetreating(2,257)&&!AiAvailable(2,2,257),"retreating scout is excluded from raid selection in the same policy pass");Check(Distance(seen[0].dest,Pos(200))>Distance(Point{100,100},Pos(200)),"chosen retreat endpoint is farther from the visible threat");
 count=0;AiScouts(2,258);Check(count==0,"ongoing retreat does not repeat an order every policy observation");
 reserved[2]=true;count=0;AiScouts(2,512);Check(count==0&&!AiRetreating(2,512),"scout danger handling preserves explicit allied control");
 World();*(U8*)(0x544122+257)=0;*(U8*)(0x4b3c38+16*32)=5;Obj(1,2,2,16,20,20);reserved[1]=true;Obj(2,2,2,16,100,100);Obj(3,2,2,18,100,101);*(U8*)(0x4b3c38+18*32)=7;Obj(200,3,2,16,103,100);Obj(201,3,2,16,104,100);count=0;AiScouts(2,257);Check(count==0&&!AiRetreating(2,257),"supported healthy combat scouts may fight rather than always retreat");
 World();*(U8*)(0x544122+257)=0;*(U8*)(0x4b3c38+16*32)=5;Word((U8*)(0x4b3c38+16*32),1)=100;Obj(1,2,2,16,20,20);reserved[1]=true;Obj(2,2,2,16,100,100);Word(Unit(2),16)=30;Obj(3,2,2,18,100,101);*(U8*)(0x4b3c38+18*32)=7;Obj(200,3,2,16,103,100);AiScouts(2,257);Check(AiRetreating(2,257),"severely wounded combat scout disengages despite numerical support");
 World();*(U8*)(0x544122+257)=0;*(U8*)(0x4b3c38+16*32)=5;Obj(1,2,2,16,20,20);reserved[1]=true;Obj(2,2,2,16,100,100);Obj(200,3,2,16,103,100);visible[200]=false;AiScouts(2,257);Check(!AiRetreating(2,257),"unseen enemy position does not trigger a new danger-based retreat");
 World();Obj(1,2,2,16,23,20);AiAssaultRemember(1,200,256);SkirmishAiReset();Check(!AiAssaultCommitted(1,256),"new-match/load reset clears old assault and retreat intents");
 World();Obj(1,2,2,16,23,20);AiAssaultRemember(1,200,256);managedTactics[1]=true;Check(!AiAssaultCommitted(1,300)&&!AiAvailable(1,2,300),"Guard/Patrol reservations invalidate assault intent and exclude new raid selection");count=0;SkirmishAiTick(512,2);Check(count==0,"autonomous military does not replace a protected Guard/Patrol order");
 World();*(U8*)(0x544122+257)=0;*(U8*)(0x4b3c38+16*32)=5;Obj(1,2,2,16,20,20);reserved[1]=true;Obj(2,2,2,16,100,100);Obj(200,3,2,16,103,100);Obj(201,3,2,16,103,101);managedTactics[2]=true;count=0;AiScouts(2,257);Check(count==0&&!AiRetreating(2,257),"scout danger helper preserves a protected Guard/Patrol assignment");
 for(int convoy=0;convoy<2;++convoy){
  World();waveMode=true;lastStandMode=convoy?1:2;*(U8*)(0x544122+257)=0;*(U8*)(0x4b3c38+16*32)=5;Obj(1,2,2,16,20,20);reserved[1]=true;Obj(2,2,2,16,100,100);Obj(200,0,2,7,103,100);Obj(201,0,2,7,103,101);Word(Unit(200),0)=200;Word(Unit(201),0)=201;lastStandOwned[200]=lastStandOwned[201]=1;
  Check(!GoalUnit(200)&&AiEnemy(2,200),"wave fixture distinguishes participant units from tracked neutral-owner enemies");AiScouts(2,257);Check(AiRetreating(2,257)&&count==1&&seen[0].id==2&&seen[0].code==0,"Last Stand and Convoy combat scouts retreat from outnumbering neutral-owner waves");
  World();waveMode=true;lastStandMode=convoy?1:2;*(U8*)(0x544122+257)=0;*(U8*)(0x4b3c38+16*32)=5;Obj(1,2,2,16,20,20);reserved[1]=true;Obj(2,2,2,16,100,100);Obj(200,0,2,7,103,100);Obj(201,0,2,7,103,101);Word(Unit(200),0)=200;Word(Unit(201),0)=201;lastStandOwned[200]=lastStandOwned[201]=1;visible[201]=false;AiScouts(2,257);Check(!AiRetreating(2,257),"wave danger count respects fog rather than counting an unseen second creature");
  visible[201]=true;reserved[2]=true;count=0;AiScouts(2,512);Check(count==0&&!AiRetreating(2,512),"explicit allied requests still own combat scouts during visible waves");
 }
 printf("PASS %d common AI assault commitment and scout-danger checks. Live battle effectiveness requires a new recording.\n",checks);return 0;
}
