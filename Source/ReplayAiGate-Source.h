// Read-only observations of the mod's own queue guard. No eligibility or path
// queries are repeated by this probe, and it never changes a gameplay decision.
struct ReplayAiGateMemo {int reason,basic,scouts,army,leaseActor,leaseOperation,leader;bool seen;};
static ReplayAiGateMemo replayAiGateMemo[9][49];
static void ReplayAiGateReset(){memset(replayAiGateMemo,0,sizeof(replayAiGateMemo));}
static void AiTraceQueueGate(int player,int operation,int reason,int basic,int scouts,int army,int leaseActor,int leaseOperation,int leader){
 if(ReplayControl.mode!=2||!ReplayOffline()||player<1||player>8||(operation<0||(operation>=48&&operation!=255))||reason<0||reason>9||(operation==255&&reason!=0&&reason!=4&&reason!=5&&reason!=6))return;
 ReplayAiGateMemo&m=replayAiGateMemo[player][operation==255?48:operation];
 if(m.seen&&m.reason==reason&&m.basic==basic&&m.scouts==scouts&&m.army==army&&m.leaseActor==leaseActor&&m.leaseOperation==leaseOperation&&m.leader==leader)return;
 // Three rows form one observation. Do not leave a final partial gate group.
 if(ReplayControl.capacity<3||ReplayControl.count>ReplayControl.capacity-3){ReplayFail(7,*(U32*)0x542530);return;}
 U32 group=ReplayCausalBegin(1,player,operation);if(!group)return;
 U32 frame=*(U32*)0x542530,bank=*(U32*)(0x544124+(player-1)*257);
 ReplayEvent gate={26,frame,group,(U32)player|((U32)operation<<8)|((U32)reason<<16),(U32)leaseActor,bank,0,0};ReplayAppend(gate);
 ReplayEvent state={27,frame,group,(U32)basic,(U32)scouts,(U32)army,(U32)leaseOperation,(U32)leader};ReplayAppend(state);
 m.reason=reason;m.basic=basic;m.scouts=scouts;m.army=army;m.leaseActor=leaseActor;m.leaseOperation=leaseOperation;m.leader=leader;m.seen=true;
}
