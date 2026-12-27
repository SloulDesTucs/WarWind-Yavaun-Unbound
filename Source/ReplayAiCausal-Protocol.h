#pragma once
// Observation-group IDs join recorder rows; they do not identify every attempted order.
#ifdef AI_REPLAY_DIAGNOSTICS
static U32 ReplayCausalBegin(U32 family,int subject,int operation);
static void AiTraceQueueGate(int player,int operation,int reason,int basic,int scouts,int army,int leaseActor,int leaseOperation,int leader);
static void ReplayAiGateReset();
static void ReplayAiWorkerRecovery(int id,int reason,int kind,Point target);
#else
static void AiTraceQueueGate(int,int,int,int,int,int,int,int,int){}
static void ReplayAiGateReset(){}
static void ReplayAiWorkerRecovery(int,int,int,Point){}
#endif
