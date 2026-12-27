#ifndef YAVAUN_FORCEFIELD_POLICY
#define YAVAUN_FORCEFIELD_POLICY
// Native category 5 / subtype 2. Keep ownership decisions shared by movement
// and route planning; never change the authored object or the shared terrain map.
static bool ForcefieldAllied(int a,int b){
 if(a==b)return true;
 return a>=1&&a<=8&&b>=1&&b<=8&&
  (*(U8*)(0x544198+(a-1)*257)&(1u<<(b-1)))&&
  (*(U8*)(0x544198+(b-1)*257)&(1u<<(a-1)));
}
static bool ForcefieldObject(const U8*t){return t[1]==5&&t[0]==2;}
static bool ForcefieldEnemy(int owner,const U8*t){return ForcefieldObject(t)&&!ForcefieldAllied(owner,t[24]);}
static bool ForcefieldTileBlocked(int owner,int x,int y){
 if((unsigned)x>=192||(unsigned)y>=192)return false;
 unsigned id=*(U16*)(0x4f1f28+(y*192+x)*2)&2047;
 for(int visited=0;id&&id<2048&&visited<2048;++visited){
  const U8*t=(const U8*)(0x5044a0+id*124);
  if(!t[1])break;
  if(ForcefieldEnemy(owner,t))return true;
  id=*(const U16*)(t+14);
 }
 return false;
}
static bool ForcefieldActorBlocked(int actor,int x,int y,int size){
 actor=(short)actor;if(actor<=0||actor>=2048)return false;
 const U8*t=(const U8*)(0x5044a0+actor*124);
 if(t[1]!=2&&t[1]!=3)return false;
 for(int dy=0;dy<size;++dy)for(int dx=0;dx<size;++dx)
  if(ForcefieldTileBlocked(t[24],x+dx,y+dy))return true;
 return false;
}
static bool ForcefieldRouteOverlay(U8*bits,int owner,bool vehicle){
 bool found=false;
 for(int id=1;id<2048;++id){const U8*t=(const U8*)(0x5044a0+id*124);if(!ForcefieldEnemy(owner,t))continue;
  int x=*(const short*)(t+4),y=*(const short*)(t+6);
  if((unsigned)x>=192||(unsigned)y>=192)continue;
  found=true;
  for(int dy=vehicle?-1:0;dy<=0;++dy)for(int dx=vehicle?-1:0;dx<=0;++dx){
   int px=x+dx,py=y+dy;if((unsigned)px>=192||(unsigned)py>=192)continue;
   int at=py*192+px;bits[at>>3]&=(U8)~(128>>(at&7));
  }
 }
 return found;
}

#endif
