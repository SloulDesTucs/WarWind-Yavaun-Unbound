#pragma once
// Passive player-unit health regeneration on the game's native healing cadence.
static U32 healthRegenLast[2048];
static U16 healthRegenEntity[2048];
static U8 healthRegenRemainder[2048];
static int HealthRegenHundredths(int id){
 if(id<1||id>=2048)return 0;U8*t=Thing(id);int owner=t[24];
 if(t[1]!=2||owner<1||owner>8)return 0;int race=*(U8*)(0x544122+(owner-1)*257);
 return race==1?150:(race==0||race==2||race==3?15:0);
}
static U32 HealthRegenPeriod(){
 U32 index=(*(U32*)0x4b628e>>16)&0xffff;if(index>10)index=1;
 U32 interval=*(U16*)(0x4b26b2+index*2);return interval?interval:16;
}
static void HealthRegenerationTick(U32 frame){
 const U32 period=HealthRegenPeriod();
 for(int id=1;id<2048;++id){
  U8*t=Thing(id);U16 ext=Word(t,2);
  if(t[1]!=2||t[0]>70||ext==0||ext>=255||Word(Unit(id),0)!=id){healthRegenLast[id]=0;healthRegenEntity[id]=0;healthRegenRemainder[id]=0;continue;}
  int rating=HealthRegenHundredths(id);
  if(!rating){healthRegenLast[id]=0;healthRegenEntity[id]=0;healthRegenRemainder[id]=0;continue;}
  if(healthRegenEntity[id]!=ext||healthRegenLast[id]==0){healthRegenEntity[id]=ext;healthRegenLast[id]=frame;healthRegenRemainder[id]=0;continue;}
  if(frame<healthRegenLast[id]){healthRegenLast[id]=frame;continue;}
  if(frame-healthRegenLast[id]<period)continue;
  healthRegenLast[id]=frame;
  U8*u=Unit(id);U8*def=(U8*)(0x4b3c38+t[0]*32);U16 hp=Word(u,16),maximum=Word(def,1);
  if(!hp||hp>=maximum){healthRegenRemainder[id]=0;continue;}
  U32 heal=0;
  U32 whole=(U32)rating/100;U32 fraction=(U32)rating%100+healthRegenRemainder[id];
  whole+=fraction/100;healthRegenRemainder[id]=(U8)(fraction%100);heal=whole;
  if(heal){U32 next=hp+heal;Word(u,16)=next>maximum?maximum:(U16)next;if(Flags(t)&1)*(U32*)0x4b264c|=4;if(next>=maximum)healthRegenRemainder[id]=0;}
 }
}
