#pragma clang diagnostic push
#pragma clang diagnostic ignored "-Wreturn-type"
#define main PreviousAiPolicyMain
#include "SkirmishAiTests.cpp"
#undef main
#pragma clang diagnostic pop
static U32 capturedPlayer,capturedSource,capturedFacility,capturedEsi,capturedEdi;
extern "C" __declspec(naked) void SelectorFixture(){__asm{
 mov capturedPlayer,eax
 mov capturedSource,edx
 mov capturedFacility,ebx
 mov capturedEsi,esi
 mov capturedEdi,edi
 mov eax,0x76543210
 ret
}}
static U32 PromotionCall(int p,int role,int facility){U32 answer;__asm{
 pushad
 mov eax,p
 mov edx,role
 mov ebx,facility
 mov esi,0x13579bdf
 mov edi,0x2468ace0
 call AiPromotionFacilityEntry
 mov answer,eax
 popad
 }return answer;}
int main(){if(VirtualAlloc((void*)0x400000,0x270000,0x3000,PAGE_EXECUTE_READWRITE)!=(void*)0x400000)return 77;
 World();*(U8*)0x474888=0xe9;*(U32*)0x474889=(U32)SelectorFixture-0x47488d;*(U32*)0x4b79a0=4;
 Check(AiPromotionFacility(2,9,4)==5,"computer Shama promotion routes to Temple");
 U32 answer=PromotionCall(2,9,4);Check(answer==0x76543210&&capturedPlayer==2&&capturedSource==9&&capturedFacility==5,"native wrapper preserves selector result and player/source arguments");Check(capturedEsi==0x13579bdf&&capturedEdi==0x2468ace0,"native wrapper preserves unrelated input registers");Check(*(U32*)0x4b79a0==4,"promotion routing does not rewrite global building metadata");
 Check(PromotionCall(1,9,4)==0x76543210&&capturedFacility==4,"local human retains original selector arguments");*(U8*)(0x544194+257)=4;PromotionCall(2,9,4);Check(capturedFacility==4,"other human clan retains original selector arguments");*(U8*)(0x544194+257)=8;
 *(U8*)(0x544122+257)=2;PromotionCall(2,9,4);Check(capturedFacility==4,"Eaggra selector remains native");*(U8*)(0x544122+257)=3;
 Check(AiPromotionFacility(2,7,4)==4&&AiPromotionFacility(2,9,5)==5,"non-caster and already-matching facility arguments preserved");
 Check(AiPromotionFacility(0,9,4)==4&&AiPromotionFacility(9,9,4)==4,"invalid clan IDs do not access clan memory");
 Check(AiScoutQuota(0)==2&&AiScoutQuota(2)==2&&AiScoutQuota(6)==3&&AiScoutQuota(100)==4,"continuing scout quota scales with actual combat army");
 Check(AiPreferredTraining(2,2,7,0,0)==16&&AiPreferredTraining(2,2,7,1,0)==16,"Eaggra seeks four Druids before attempting Arch Druid");
 Check(AiPreferredTraining(3,0,0,0,0)==16&&AiPreferredTraining(3,0,0,3,0)==16&&AiPreferredTraining(3,0,0,4,0)==14,"Shama opens with four Shamans before its first Defender");
 Check(AiFacilityRequests(2,0,6400,0,5,1,0)==2,"damaged two-worker clan prioritizes missing Inn");Check(AiFacilityRequests(1,0,3000,0,1,0,0)==2,"single remaining worker can request Inn recovery");Check(AiFacilityRequests(0,0,10000,0,5,1,1)==0,"no worker does not generate impossible building requests");Check(AiFacilityRequests(2,0,999,0,5,1,0)==0,"unfunded Inn request does not displace gathering");
 World();Thing(249)[1]=0;Obj(1,2,2,13,20,20);Obj(2,2,2,13,21,20);*(U32*)(0x544124+257)=6400;AiEconomy(2,256);Check(*(U32*)(0x587b0a+2*0x7628)==2,"missing Inn recovery suppresses competing construction and military bits");Check(*(U32*)(0x544124+257)==6400,"recovery request cannot invent or deduct credits");
 World();Thing(100)[1]=0;Thing(249)[1]=0;Obj(1,2,2,13,20,20);*(U32*)(0x544124+257)=4000;*(U16*)(0x4b5e4c+18*24+14)=3000;*(U16*)(0x4b5e4c+19*24+14)=1750;AiEconomy(2,256);Check(!*(U32*)(0x587b0a+2*0x7628),"missing headquarters reserve prevents spending its funds on Inn");
 World();Thing(100)[1]=0;Thing(249)[1]=0;Obj(1,2,2,13,20,20);*(U32*)(0x544124+257)=5000;*(U16*)(0x4b5e4c+18*24+14)=3000;*(U16*)(0x4b5e4c+19*24+14)=1750;AiEconomy(2,256);Check(*(U32*)(0x587b0a+2*0x7628)==2,"funds beyond headquarters reserve may recover Inn");
 for(int mode=0;mode<3;++mode){World();waveMode=mode!=0;lastStandMode=mode==2?1:2;Check(AiPromotionFacility(2,9,4)==5,"player and wave modes share racial promotion correction");}
 World();*(U8*)(0x4b3c38+50*32)=9;Obj(1,2,2,50,20,20);Unit(1)[39]=4;Unit(1)[18]=20;
 Check(AiInsightOrderAllowed(1,67,1000),"known Insight usable without a research prerequisite");Check(!AiInsightOrderAllowed(1,67,1001),"native Insight repeats throttled");Check(AiInsightOrderAllowed(1,67,1064),"valid Insight retry after cooldown");
 Unit(1)[39]=0;Check(!AiInsightOrderAllowed(1,67,2000),"unlearned Insight native orders rejected");Unit(1)[39]=4;Unit(1)[18]=19;Check(!AiInsightOrderAllowed(1,67,2000),"Insight needs twenty mana");Unit(1)[18]=20;Unit(1)[35]=31;Check(!AiInsightOrderAllowed(1,67,2000),"fully upgraded Insight native orders rejected");Thing(1)[24]=1;Check(AiInsightOrderAllowed(1,67,2000),"AI retry policy does not govern human commands");
 World();*(U8*)(0x4b3c38+50*32)=9;for(int w=6;w<=10;++w)Obj(w,2,2,13,20+w,20);Obj(1,2,2,50,20,20);Obj(2,2,2,50,21,20);Obj(3,2,2,50,22,20);Check(AiQueueAllowed(2,16),"opening Shamans can be queued before a Defender");Obj(4,2,2,50,23,20);Check(!AiQueueAllowed(2,16),"fourth Shaman yields to first Defender");Obj(5,2,2,16,24,20);Check(AiQueueAllowed(2,16),"Defender allows further Shaman expansion");
 World();Check(AiBasicReserve(2)==4,"without specialist protect four basic workers");Obj(1,2,2,14,20,20);Check(AiBasicReserve(2)==3,"living own specialist allows three-basic reserve");Thing(1)[24]=3;Check(AiBasicReserve(2)==4,"enemy specialist cannot lower reserve");Thing(1)[24]=2;Flags(Thing(1))=0;Check(AiBasicReserve(2)==4,"unhired specialist cannot lower reserve");
 World();*(U8*)(0x4b3c38+50*32)=9;for(int i=1;i<=4;++i)Obj(i,2,2,50,20+i,20);Obj(5,2,2,16,25,20);Obj(6,2,2,16,26,20);Obj(7,2,2,12,27,20);for(int i=8;i<=13;++i)Obj(i,2,2,13,20+i,20);Check(AiQueueAllowed(2,16),"four Shamans and two Defenders can continue toward three-to-one");Check(AiPreferredTraining(3,2,0,4,1)==16,"Shama fills its caster ratio before another Defender");
 World();for(int id=1;id<=5;++id)Obj(id,2,2,13,20+id,20);Obj(102,2,1,3,30,20);*(U8*)(0x4b5e4c+3*24)=3;*(U32*)(0x544124+257)=5000;orphanCanTrain=true;orphanAllowedOperation=4;AiEconomy(2,256);Check(orphanTrainingCalls==1&&orphanLastOperation==4,"eligible missing caster facility reaches native dispatch");
 World();for(int id=1;id<=5;++id)Obj(id,2,2,13,20+id,20);Obj(102,2,1,3,30,20);*(U8*)(0x4b5e4c+3*24)=3;*(U32*)(0x544124+257)=5000;orphanCanTrain=true;orphanAllowedOperation=4;reserved[1]=true;AiEconomy(2,256);Check(orphanTrainingCalls==0,"caster facility dispatch preserves explicit allied reservations");
 World();for(int id=1;id<=5;++id)Obj(id,2,2,13,20+id,20);Obj(102,2,1,3,30,20);*(U8*)(0x4b5e4c+3*24)=3;*(U32*)(0x544124+257)=5000;orphanCanTrain=false;orphanAllowedOperation=4;AiEconomy(2,256);Check(orphanTrainingCalls==0,"native ineligibility still prevents caster facility dispatch");
 printf("PASS %d native promotion and recovery-production checks\n",checks);return 0;}
