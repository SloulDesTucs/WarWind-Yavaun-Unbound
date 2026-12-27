#include <windows.h>
#include <cstdio>
#include <cstring>
typedef unsigned char U8;typedef unsigned short U16;typedef unsigned U32;struct Point{short x,y;};
static U8*Thing(int id){return(U8*)(0x5044a0+id*124);}static bool explored[96][96];static int draws,checks;
static int Native(U32 fn,int a=0,int d=0,int b=0,int c=0){return fn==0x42aa9c&&a==0&&d==1&&(unsigned)b<96&&(unsigned)c<96&&explored[c][b];}
#include "MinimapExploration-Source.h"
static void Check(bool v,const char*s){++checks;if(!v){printf("FAIL %s\n",s);ExitProcess(1);}}
static void Draw(){__asm{pushad
 mov eax,0x50451c
 call MinimapBuildingEntry
 popad}}
int main(){if(VirtualAlloc((void*)0x400000,0x270000,0x3000,PAGE_EXECUTE_READWRITE)!=(void*)0x400000)return 77;
 U8*t=Thing(1);t[0]=7;t[1]=1;t[24]=5;*(Point*)(t+4)={150,159};*(U8*)0x4b342c=1;*(U8*)(0x4b5e53+7*24)=6;*(U8*)(0x4b5e54+7*24)=6;
 Check(!MinimapBuildingExplored(t),"unknown enemy Inn cannot mark unexplored minimap");
 explored[79][75]=true;Check(MinimapBuildingExplored(t),"explored enemy Inn remains shown");explored[79][75]=false;explored[81][77]=true;Check(MinimapBuildingExplored(t),"partially explored building footprint remains known");explored[81][77]=false;
 t[24]=1;Check(MinimapBuildingExplored(t),"own building retained");t[24]=2;*(U32*)0x544198=2;*(U32*)(0x544198+257)=1;Check(MinimapBuildingExplored(t),"mutual allied building retained");*(U32*)(0x544198+257)=0;Check(!MinimapBuildingExplored(t),"one-way alliance cannot expose unknown building");
 t[24]=0;Check(!MinimapBuildingExplored(t),"unexplored neutral building hidden");t[24]=5;t[1]=2;Check(MinimapBuildingExplored(t),"unit-marker route unaffected");t[1]=1;
 *(Point*)(t+4)={-8,-8};Check(!MinimapBuildingExplored(t),"off-map coordinates rejected");*(Point*)(t+4)={150,159};
 U8*stub=(U8*)0x4214c0;stub[0]=0xff;stub[1]=5;*(U32*)(stub+2)=(U32)&draws;stub[6]=0xc3;
 Draw();Check(draws==0,"hidden marker skips native renderer");explored[79][75]=true;Draw();Check(draws==1,"known marker delegates to native/addon renderer");
 printf("PASS %d minimap exploration checks\n",checks);return 0;}
