#include "WallArtwork-Data.h"
static const char* WallArtworkResource(U32 resource){
 if(resource==0x800100b6u)return (const char*)WallArt182;
 if(resource==0x800100b7u)return (const char*)WallArt183;
 if(resource==0x80010108u)return (const char*)WallArt264;
 if(resource==0x80010109u)return (const char*)WallArt265;
 return 0;
}
static int WallArtworkAt(int x,int y,bool road=false){
 if(x<0||x>=192||y<0||y>=192)return 0;
 int id=Native(0x423e58,5,x,y);if(id<=0||id>=2048)return 0;U8*t=Thing(id);
 return t[1]==5&&(road?(t[0]==3||t[0]==4):(t[0]==1||t[0]==2))&&!(Flags(t)&0x200000)?id:0;
}
static bool WallArtworkDiagonal(Point p,int dx,int dy,bool road){
 // An orthogonal road bend already joins these tiles: do not draw a shortcut
 // across its inside corner. Existing isolated diagonal roads still connect.
 return WallArtworkAt(p.x+dx,p.y+dy,road)&&(!road||(!WallArtworkAt(p.x+dx,p.y,true)&&!WallArtworkAt(p.x,p.y+dy,true)));
}
static void WallArtworkTick(){
 if(!Eligible())return;
 for(int id=1;id<2048;++id){U8*t=Thing(id);if(t[1]!=5||(t[0]<1||t[0]>4))continue;
 U32 resource=*(U32*)(t+10);bool road=t[0]==3||t[0]==4;if(resource!=(road?(t[0]==3?0x80010108u:0x80010109u):(t[0]==1?0x800100b7u:0x800100b6u)))continue;
 Point p=Pos(id);if(!Inside(p))continue;
 // Destroyed objects can outlive their last drawn frame during native cleanup.
 // Restore the original cardinal frame so a cached diagonal/connected sprite
 // cannot remain visible after the wall or road has been destroyed.
 if(Flags(t)&0x200000){int cardinal=Native(0x424a38,p.x,p.y,road?3:1,road?4:2)&15;t[8]=((U8*)0x4b3ae8)[(road?0:16)+cardinal];continue;}
 int cardinal=Native(0x424a38,p.x,p.y,road?3:1,road?4:2)&15;
 int diagonal=(WallArtworkDiagonal(p,-1,-1,road)?1:0)|(WallArtworkDiagonal(p,1,-1,road)?2:0)|(WallArtworkDiagonal(p,1,1,road)?4:0)|(WallArtworkDiagonal(p,-1,1,road)?8:0);
 int first=road?6:10;
 if(diagonal)t[8]=(U8)(first+cardinal*15+diagonal-1);
 else if(t[8]>=first)t[8]=((U8*)0x4b3ae8)[(road?0:16)+cardinal];
 }
}
