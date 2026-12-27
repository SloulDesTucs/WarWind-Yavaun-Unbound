#include <windows.h>
#include <cstdio>
#include <cstring>
typedef unsigned char U8;typedef unsigned short U16;typedef unsigned U32;
struct Point{short x,y;};static bool eligible=true;static U8 objects[2048][124];static int tiles[192][192];static U8*Thing(int id){return objects[id];}static U32 Flags(U8*t){return *(U32*)(t+16);}static bool Eligible(){return eligible;}static bool Inside(Point p){return (unsigned)p.x<192&&(unsigned)p.y<192;}static Point Pos(int id){return *(Point*)(Thing(id)+4);}
static int Native(U32 fn,int a,int d,int b=0,int c=0){if(fn==0x423e58)return ((unsigned)d<192&&(unsigned)b<192)?tiles[b][d]:0;if((unsigned)a>=192||(unsigned)d>=192)return 0;int mask=0;int dx[]={0,1,0,-1},dy[]={-1,0,1,0};for(int k=0;k<4;++k){int x=a+dx[k],y=d+dy[k];if((unsigned)x<192&&(unsigned)y<192&&tiles[y][x]&&(Thing(tiles[y][x])[0]==b||Thing(tiles[y][x])[0]==c))mask|=1<<k;}return mask;}
#include "WallArtwork-Source.h"
static int checks;static void Check(bool ok,const char*n){++checks;if(!ok){printf("FAIL %s\n",n);ExitProcess(1);}}
static void Wall(int id,int x,int y,int type=1){U8*t=Thing(id);t[0]=type;t[1]=5;*(Point*)(t+4)={(short)x,(short)y};*(U32*)(t+10)=type==1?0x800100b7:type==2?0x800100b6:type==3?0x80010108:0x80010109;tiles[y][x]=id;}
int main(){if(VirtualAlloc((void*)0x4b0000,0x10000,0x3000,PAGE_READWRITE)!=(void*)0x4b0000)return 77;U8 table[]={6,9,6,2,8,4,3,3,7,0,5,0,1,1,1,1};memcpy((void*)0x4b3af8,table,16);U8 roadTable[]={2,3,2,0,4,1,0,1,5,0,1,0,1,0,1,0};memcpy((void*)0x4b3ae8,roadTable,16);
for(int type=1;type<=4;++type)for(int cardinal=0;cardinal<16;++cardinal)for(int diagonal=0;diagonal<16;++diagonal){memset(objects,0,sizeof(objects));memset(tiles,0,sizeof(tiles));Wall(1,20,20,type);int dx[]={0,1,0,-1,-1,1,1,-1},dy[]={-1,0,1,0,-1,-1,1,1},id=2;for(int k=0;k<8;++k)if((k<4?cardinal:diagonal)&(1<<(k%4)))Wall(id++,20+dx[k],20+dy[k],type);int connected=diagonal;if(type>2){int sides[]={9,3,6,12};for(int k=0;k<4;++k)if(cardinal&sides[k])connected&=~(1<<k);}
Thing(1)[8]=249;U8 before[124];memcpy(before,Thing(1),124);WallArtworkTick();Check(Thing(1)[8]==(connected?(type>2?6:10)+cardinal*15+connected-1:(type>2?roadTable[cardinal]:table[cardinal])),"all connection combinations");before[8]=Thing(1)[8];Check(!memcmp(before,Thing(1),124),"only graphic field changes");memset(tiles,0,sizeof(tiles));tiles[20][20]=1;WallArtworkTick();if(connected)Check(Thing(1)[8]==(type>2?roadTable[0]:table[0]),"removed neighbours restore native frame");}
memset(objects,0,sizeof(objects));memset(tiles,0,sizeof(tiles));Wall(1,0,0);Wall(2,1,1);WallArtworkTick();Check(Thing(1)[8]==13,"map corner bounds");eligible=false;Thing(1)[8]=6;WallArtworkTick();Check(Thing(1)[8]==6,"inactive game unchanged");Check(WallArtworkResource(0x800100b6)==(const char*)WallArt182,"forcefield resource");Check(WallArtworkResource(0x800100b7)==(const char*)WallArt183,"solid resource");Check(!WallArtworkResource(0x800100b8),"unrelated asset");printf("Wall artwork: %d checks passed\n",checks);}



