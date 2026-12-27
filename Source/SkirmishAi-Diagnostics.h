#pragma once
// Read-only diagnostic counters. They never grant vision or change the world.
struct AiPlayerDiagnostic{U32 credits,workers,fighters,available,targets,threat,orders,requests,dispatches;};
struct AiTargetDiagnostic{U32 candidates,rejected_flags,rejected_level,rejected_fog,rejected_detection,accepted;};
struct AiDiagnosticState{U32 magic,version,frame,enabled,mode,participants,gate,passes,orders,loadStatus;AiPlayerDiagnostic player[8];AiTargetDiagnostic target[8];};
extern "C" {AiDiagnosticState AiDiagnostics={0x41495757,2};}
static bool AiIntervalDue(U32 frame,U32 previous,U32 interval){return frame<previous||frame-previous>=interval;}

#ifdef AI_REPLAY_DIAGNOSTICS
static U32 aiTraceVisibility[9][2048],aiTraceDecision[2048],aiTracePlayer[9];
static void AiTraceReset(){memset(aiTraceVisibility,0,sizeof(aiTraceVisibility));memset(aiTraceDecision,0,sizeof(aiTraceDecision));memset(aiTracePlayer,0,sizeof(aiTracePlayer));}
static void AiTraceDecision(int p,int id,int reason,int target=0){U32 sig=(U32)(reason+1)*65537u+(U32)target;U32&old=id?aiTraceDecision[id]:aiTracePlayer[p];if(old==sig)return;if(ReplayDiagnostic(13,id,reason,target,id?*(U32*)(Thing(id)+4):0,p,0))old=sig;}
static void AiTraceVisibility(int p,int id,int reason){U32 sig=1u+(U32)reason+((U32)Thing(id)[0]<<4)+((U32)Thing(id)[24]<<12)+((U32)Word(Thing(id),2)<<16);if(aiTraceVisibility[p][id]==sig)return;Point pos=Pos(id);U32 full=Inside(pos)&&Native(0x42aa9c,p-1,5,pos.x/2,pos.y/2)?1:0;if(ReplayDiagnostic(15,id,reason,p,*(U32*)(Thing(id)+4),Thing(id)[24],full))aiTraceVisibility[p][id]=sig;}
static void AiTraceProduction(int p,U32 stage,U32 bits,U32 bank,U32 workers,U32 fighters){ReplayDiagnostic(14,p,stage,bits,bank,workers,fighters);}
#else
static void AiTraceReset(){}
static void AiTraceDecision(int,int,int,int=0){}
static void AiTraceVisibility(int,int,int){}
static void AiTraceProduction(int,U32,U32,U32,U32,U32){}
#endif
