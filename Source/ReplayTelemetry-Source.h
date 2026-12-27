// Extended diagnostic events. All routines observe only; they never issue orders.
static U32 replayCallbacks,replayClockAt,replayClockFrame,replayClockCallbacks;
static U32 replayProductionSig[9][48],replayProductionAt[9][48],replayLeaderSig[9];
static U32 replayHireState[2048];static U8 replayTimerLive[2048];
// Correlation IDs identify changed observation groups, not every native attempt.
static U32 replayCausalGroup;
static U32 ReplayCausalBegin(U32 family,int subject,int operation){
 if((ReplayControl.mode!=2&&ReplayControl.mode!=9)||!ReplayOffline()||family<1||family>6||*(U32*)0x542530<ReplayControl.lastFrame)return 0;
 if(family==2||family==3||family==5){if(subject<1||subject>=2048)return 0;ReplayEntity(subject,*(U32*)0x542530);}else if(subject<1||subject>8)return 0;
 if(ReplayControl.mode!=2&&ReplayControl.mode!=9)return 0;
 U32 id=++replayCausalGroup,frame=*(U32*)0x542530,ordinal=ReplayControl.count;
 ReplayEvent e={25,frame,id,replayCallbacks,ordinal,family|(*(U8*)0x650000?0x10000u:0u),(U32)subject,(U32)operation};ReplayAppend(e);
 return ReplayControl.mode==2||ReplayControl.mode==9?id:0;
}
#include "ReplayAiGate-Source.h"
#include "ReplayAiWork-Source.h"

static void ReplayTelemetryReset(){replayCausalGroup=0;ReplayAiGateReset();ReplayAiWorkReset();replayCallbacks=0;replayClockAt=replayClockFrame=replayClockCallbacks=0;memset(replayProductionSig,0,sizeof(replayProductionSig));memset(replayProductionAt,0,sizeof(replayProductionAt));memset(replayLeaderSig,0,sizeof(replayLeaderSig));memset(replayHireState,0,sizeof(replayHireState));memset(replayTimerLive,0,sizeof(replayTimerLive));}
static void ReplayClockProbe(bool force=false){
 if(ReplayControl.mode!=2&&ReplayControl.mode!=9)return;U32 wall=ReplayWallTime()-replayWallStart,frame=*(U32*)0x542530;
 if(!force&&wall-replayClockAt<1000)return;
 ReplayEvent e={17,frame,wall,replayCallbacks,*(U8*)0x650000?1u:0u,replayClockFrame,replayClockCallbacks,0};ReplayAppend(e);replayClockAt=wall;replayClockFrame=frame;replayClockCallbacks=replayCallbacks;
}
static void ReplayProductionNative(int p,int op,int stage,int result){
 if(ReplayControl.mode!=2||!ReplayOffline()||p<1||p>8||op<0||op>=48)return;
 U8*clan=(U8*)(0x5440f8+(p-1)*257);int race=clan[42];if(race>3)return;
 U32 missing=0,cost=0xffffffffu,flags=0,worker=0,bank=*(U32*)(clan+44);U32*meta=(U32*)(0x4b7acc+op*16);
 if(op>=11&&op<=17){int type=12+race*10+meta[2]-1;
  if(type<12||type>51)return;missing=(U32)Native(0x42b958,(int)clan,type,0);
  cost=(U32)Native(0x478ed0,meta[0],meta[1],race,meta[2]-1);
  if(bank<cost)flags|=1;if(missing&0xffffu)flags|=2;if(missing>>16)flags|=4;
  bool available=false;for(int id=1;id<2048;++id)if(Thing(id)[1]==2&&Thing(id)[24]==p&&(Flags(Thing(id))&0x80)&&!(Flags(Thing(id))&0x200024)&&Word(Thing(id),2)>0&&Word(Thing(id),2)<255&&Word(Unit(id),0)==id&&Word(Unit(id),16)&&Thing(id)[0]<=70&&*(U8*)(0x4b3c38+Thing(id)[0]*32)==((meta[2]==3||meta[2]==6||meta[2]==8||meta[2]==10)?(int)meta[2]-1:2)){available=true;break;}if(!available)flags|=8;
 }
 if(op==5){int type=13+race*10;cost=Word((U8*)(0x4b3c38+type*32),23);missing=(U32)Native(0x42bc5c,p,type);
  if(bank<cost)flags|=1;if(missing&8)flags|=64;if(!clan[61])flags|=32;
  bool visitor=false;for(int id=1;id<2048;++id)if(Thing(id)[1]==2&&Thing(id)[24]==p&&Thing(id)[0]==type&&!(Flags(Thing(id))&0x80)&&Word(Thing(id),2)>0&&Word(Thing(id),2)<255&&Word(Unit(id),16)){visitor=true;break;}if(!visitor)flags|=16;
  bool inn=false,room=false;for(int id=1;id<2048;++id)if(Thing(id)[1]==1&&Thing(id)[24]==p&&Thing(id)[0]<24&&*(U8*)(0x4b5e4c+Thing(id)[0]*24)==1&&Word(Thing(id),2)>0&&Word(Thing(id),2)<200&&ReplayHp(id)){
   inn=true;Point spot={0,0};if(Native(0x455fc4,Word(Thing(id),2),(int)&spot))room=true;
  }if(inn&&!room)flags|=128;

 }
 if(stage==2){worker=*(U16*)(0x587b54+p*0x7628+op*11);if(worker>=2048)worker=0;if(worker)ReplayEntity(worker,*(U32*)0x542530);}
 U32 frame=*(U32*)0x542530,sig=(U32)result*31+missing*17+flags*71+worker*977;
 if(stage==1&&replayProductionSig[p][op]==sig+1&&frame>=replayProductionAt[p][op]&&frame-replayProductionAt[p][op]<240)return;
 if(stage==1){replayProductionSig[p][op]=sig+1;replayProductionAt[p][op]=frame;}
 ReplayCausalBegin(6,p,op|(stage<<8));
 ReplayEvent e={18,frame,(U32)p,(U32)op|((U32)stage<<8)|(flags<<16),stage==2?worker:(U32)result,missing,bank,cost};ReplayAppend(e);
}
static void ReplayLeaderStates(U32 frame){
 for(int p=1;p<=8;++p){int leader=0,workers=0,training=0;for(int id=1;id<2048;++id)if(Thing(id)[24]==p){if(Thing(id)[1]==2&&Thing(id)[0]<=70&&Word(Thing(id),2)>0&&Word(Thing(id),2)<255&&Word(Unit(id),0)==id&&Word(Unit(id),16)>0){int role=*(U8*)(0x4b3c38+Thing(id)[0]*32);if(role==1)leader=id;if((role==2||role==3)&&(Flags(Thing(id))&0x80)&&!(Flags(Thing(id))&0x200024)){++workers;if(AiOrphanTraining(id))++training;}}}
  U32 phase=aiOrphan[p].phase,sig=(leader?1u:0u)|(phase<<1)|((U32)workers<<8)|((U32)training<<16);if(replayLeaderSig[p]==sig+1)continue;replayLeaderSig[p]=sig+1;
  int ally=phase==2?AiOrphanAlly(p,{96,96}):0;ReplayEvent e={20,frame,(U32)p,phase|(leader?256u:0u),(U32)leader,(U32)workers|((U32)training<<16),*(U32*)(0x544124+(p-1)*257),(U32)ally};ReplayAppend(e);
 }
}
static void ReplayHire(int id,U32 frame,bool active,U32 generation){
 U8 state=active&&Thing(id)[1]==2?((Flags(Thing(id))&0x80)?2:1):0;
 U32 signature=(generation<<8)|state;if(signature==replayHireState[id])return;replayHireState[id]=signature;
 ReplayEvent e={23,frame,(U32)id,state,ReplayIdentity(id),0,0,generation};ReplayAppend(e);
}
static void ReplayTimerEnds(U32 frame){
 U8 live[2048]={0};int count=*(int*)0x4b3ae4;if(count<0||count>750)return;
 for(int n=1;n<=count;++n){U8*t=(U8*)(0x5425b8+n*9);int id=Word(t,0)&0x7ff;if(id&&t[7]==12)live[id]=1;}
 for(int id=1;id<2048;++id){if(replayTimerLive[id]&&!live[id]){ReplayEvent e={22,frame,(U32)id,12,ReplayIdentity(id),Thing(id)[1]==2&&Word(Thing(id),2)>0&&Word(Thing(id),2)<255&&Word(Unit(id),0)==id?Unit(id)[21]:0,0,replayEntityGeneration[id]};ReplayAppend(e);}replayTimerLive[id]=live[id];}
}
extern "C" __declspec(naked) void ReplayEligibilityOriginal(){__asm{push ebx
 push ecx
 push esi
 push edi
 push ebp
 push 0x47a331
 ret}}
extern "C" __declspec(naked) void ReplayQueueOriginal(){__asm{push ebx
 push ecx
 push esi
 push edi
 push ebp
 push 0x474cb9
 ret}}
extern "C" __declspec(naked) void ReplayEligibilityEntry(){__asm{
 push ebp
 mov ebp,esp
 sub esp,8
 mov dword ptr [ebp-4],eax
 mov dword ptr [ebp-8],edx
 // The original entry is also the shared Guru training-availability check.
 // Keep the replay telemetry wrapper and the one-Guru restriction on this hook.
 pushfd
 pushad
 push dword ptr [ebp-4]
 push dword ptr [ebp-8]
 call GuruAlreadyActive
 add esp,8
 test eax,eax
 jnz guru_already_active
 popad
 popfd
 call ReplayEligibilityOriginal
 pushfd
 pushad
 push eax
 push 1
 push dword ptr [ebp-8]
 push dword ptr [ebp-4]
 call ReplayProductionNative
 add esp,16
 popad
 popfd
 mov esp,ebp
 pop ebp
 ret
 guru_already_active:
 popad
 popfd
 xor eax,eax
 mov esp,ebp
 pop ebp
 ret
}}
extern "C" __declspec(naked) void ReplayQueueEntry(){__asm{
 push ebp
 mov ebp,esp
 sub esp,8
 mov dword ptr [ebp-4],eax
 mov dword ptr [ebp-8],edx
 pushfd
 pushad
 push edx
 push eax
 call AiQueueAllowed
 add esp,8
 test eax,eax
 jnz ai_queue_continue
 popad
 popfd
 xor eax,eax
 mov esp,ebp
 pop ebp
 ret
 ai_queue_continue:
 popad
 popfd
 call ReplayQueueOriginal
 pushfd
 pushad
 push eax
 push 2
 push dword ptr [ebp-8]
 push dword ptr [ebp-4]
 call ReplayProductionNative
 add esp,16
 popad
 popfd
 mov esp,ebp
 pop ebp
 ret
}}
