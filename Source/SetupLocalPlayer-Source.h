// Select the current native session participant, never a fixed nickname.
static bool setupDefaultLocalPending;
static bool SetupDefaultLocalPlayer(){
 if(!setupDefaultLocalPending||*(U32*)0x612550!=1||!*(U8*)0x6127c5)return false;
 U32 local=*(U32*)0x612565;if(local==0xfd||local==0xfe||local==0xff)return false;
 for(int i=1;i<8;++i)if(*(U32*)(0x61a15a+i*14)==local)*(U32*)(0x61a15a+i*14)=*(U8*)(0x6127c5+i*42)?0xfd:0xff;
 *(U32*)0x61a15a=local;setupDefaultLocalPending=false;return true;
}
