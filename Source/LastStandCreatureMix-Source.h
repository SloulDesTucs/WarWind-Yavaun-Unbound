// Shared native creature IDs 0-11 match the generator's creature list.
static int lastStandMix[12]={0,0,0,0,0,0,0,100,0,0,0,0};static U32 lastStandSerial;
static int LastStandMixTotal(){int total=0;for(int i=0;i<12;++i)total+=lastStandMix[i];return total;}
static int LastStandCreature(){
 int total=LastStandMixTotal();if(total<=0)return 7;
 // Low-discrepancy weighted sampling spreads a mix even across small waves.
 U32 sample=(lastStandSerial*2654435761u)>>16;int pick=(int)(sample*(U32)total/65536u);
 for(int i=0;i<12;++i){if(pick<lastStandMix[i])return i;pick-=lastStandMix[i];}return 7;
}
