// Read-only worker classification, not an assertion of strategic intent.
static U32 ReplayWorkerClass(int id){
 if(!Worker(id))return 0;if(!(Flags(Thing(id))&0x80))return 9;U8*u=Unit(id);if(TacticsManaged(id))return 8;
 if(WorkerRecoveryBusy(id)||u[21]==2||u[21]==3||Flags(Thing(id))&0x200020)return 9;
 for(int i=1,n=*(int*)0x4b3ae4;i<=n&&i<=750;++i){U8*q=(U8*)(0x5425b8+i*9);if((Word(q,0)&0x7ff)!=id||!Word(q,3))continue;if(q[7]==12||q[7]==14)return 5;if(q[7]==11)return 6;if(q[7]==5)return 7;}
 if(u[21]==9||Word(u,22)||Word(u,24))return 3;
 if(u[21]==7||u[21]==8)return 2;
 if(*(U32*)(u+4)||*(U32*)(u+8))return 4;
 WorkerRecoveryIntent&w=workerRecovery[Word(Thing(id),2)];if(w.id==id&&*(U32*)0x542530<w.hurtUntil)return 10;
 if(!u[21]&&!Word(u,2))return 1;return 11;
}
