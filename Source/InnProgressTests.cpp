#include <windows.h>
#include <stdio.h>
#include <string.h>
typedef unsigned char U8;typedef unsigned short U16;typedef unsigned U32;struct Point{short x,y;};
static U8*Thing(int id){return(U8*)(0x5044a0+id*124);}static U16&Word(U8*p,int n){return*(U16*)(p+n);}static U8*Unit(int id){return(U8*)(0x4ea7a0+Word(Thing(id),2)*120);}static Point Pos(int id){return*(Point*)(Thing(id)+4);}
#define INN_PROGRESS_FIXTURE
#include "InnProgress-Source.h"
static int checks,calls;struct Rect{int x,y,w,h,c;};static Rect rects[10];static void InnProgressRect(int x,int y,int w,int h,int c){rects[calls++]={x,y,w,h,c};}
static void Check(bool v,const char*m){++checks;if(!v){printf("FAIL %s\n",m);ExitProcess(1);}}
static void World(int type=1,int player=1){memset((void*)0x5044a0,0,2048*124);memset((void*)0x4ea7a0,0,255*120);memset((void*)0x503f28,0,200*7);memset((void*)0x5425b8,0,751*9);*(int*)0x4b3ae4=1;*(U8*)0x4b342c=player;*(U8*)0x5440e5=*(U8*)0x5440e4=0;*(U32*)0x4b25a4=0x41fd58;*(U16*)0x4b2648=*(U16*)0x4b26ca=0;*(U32*)0x652000=*(U32*)0x65c000=0;*(U8*)0x4b2661=0;*(U16*)(0x544192+(player-1)*257)=1;
 U8*t=Thing(10);t[0]=type;t[1]=1;t[24]=player;Word(t,2)=1;*(Point*)(t+4)={2,2};Word((U8*)0x503f2f,0)=10;Word((U8*)0x503f2f,2)=500;
 U8*u=Thing(1);u[0]=12;u[1]=2;u[24]=player;Word(u,2)=1;Word(Unit(1),0)=1;Word(Unit(1),16)=100;
 U8*r=(U8*)0x5425c1;Word(r,0)=0x801;Word(r,3)=384;Word(r,5)=384;r[7]=15;calls=0;ResetBuildingOverlays();*(U32*)0x5425a4=1000;*(U32*)0x5425a8=0;}
__declspec(naked) static void CreateTimer(){__asm{pushad
 mov eax,0x801
 mov ebx,15
 mov edx,384
 mov esi,0x426ef8
 call esi
 popad
 ret
}}
__declspec(naked) static void StepTimer(){__asm{pushad
 mov eax,0x426f58
 call eax
 popad
 ret
}}
__declspec(naked) static void DrawEntry(U8*t,int kind){__asm{pushad
 mov edx,[esp+36]
 mov eax,[esp+40]
 call InnProgressEntry
 popad
 ret
}}
int main(){if(VirtualAlloc((void*)0x400000,0x260000,0x3000,PAGE_EXECUTE_READWRITE)!=(void*)0x400000)return 77;FILE*f=fopen("work/shared-native-image.bin","rb");if(!f)return 1;fread((void*)0x400000,1,0x260000,f);fclose(f);
 for(int race=0;race<4;++race)for(int player=1;player<=8;++player){World(1+race*6,player);for(int q=0;q<=4;++q){Word((U8*)0x5425c1,3)=384-q*96;int fill=-1;Check(InnProgressValue(Thing(10),&fill)&&fill==q*12,"each faction/player Inn reads shared timer from empty to full");calls=0;InnProgressDraw(Thing(10));Check(calls==(q?3:2),"empty bar or correct amount of gold is drawn");Check(rects[0].x==147&&rects[0].y==83&&rects[0].w==5&&rects[0].h==50,"bar sits beside right edge of actual Inn footprint");if(q)Check(rects[2].h==q*12&&rects[2].y==132-q*12&&rects[2].w==3&&rects[2].c==14,"gold fill grows upward");}}
 for(int type=0;type<24;++type){World(type);int h;Check(InnProgressValue(Thing(10),&h)==(type%6==1),"only the four Inn building types qualify");}
 World();int fill;Thing(10)[24]=2;Check(!InnProgressValue(Thing(10),&fill),"other players recruitment is hidden");World();Word((U8*)0x503f2f,2)=0;Check(!InnProgressValue(Thing(10),&fill),"destroyed or unfinished Inn has no bar");World();Word((U8*)0x503f2f,0)=11;Check(!InnProgressValue(Thing(10),&fill),"invalid building extension rejected");World();Word((U8*)0x5425c1,5)=0;Check(!InnProgressValue(Thing(10),&fill),"zero duration rejected");World();Word((U8*)0x5425c1,3)=385;Check(!InnProgressValue(Thing(10),&fill),"invalid remaining duration rejected");World();((U8*)0x5425c1)[7]=11;Check(!InnProgressValue(Thing(10),&fill),"research timers are not mistaken for recruitment");World();*(int*)0x4b3ae4=751;Check(!InnProgressValue(Thing(10),&fill),"timer array bound enforced");World();Word(Unit(1),16)=0;Check(!InnProgressValue(Thing(10),&fill),"dead timer owner rejected");
 World();*(U16*)0x4b26ca=1;InnProgressDraw(Thing(10));Check(calls==0,"menu/end screen suppresses display");World();*(Point*)(Thing(10)+4)={20,2};InnProgressDraw(Thing(10));Check(calls==0,"classic map side panel protected");*(U32*)0x65c000=0x57494445;InnProgressDraw(Thing(10));Check(calls==2,"Enhanced UI canvas uses expanded map width");
 World();*(int*)0x4b3ae4=0;CreateTimer();Check(InnProgressValue(Thing(10),&fill)&&fill==0,"real native recurring timer starts at empty");for(int n=0;n<96;++n)StepTimer();Check(InnProgressValue(Thing(10),&fill)&&fill==12,"real timer advances indicator to quarter");*(U8*)0x650000=1;for(int n=0;n<10;++n){calls=0;InnProgressDraw(Thing(10));}Check(InnProgressValue(Thing(10),&fill)&&fill==12,"drawing during tactical pause cannot advance timer");for(int n=0;n<288;++n)StepTimer();Check(InnProgressValue(Thing(10),&fill)&&fill==0&&*(int*)0x4b3ae4==1,"native repeat reset returns bar to empty without spawning a guaranteed recruit");
 World();U8 unwind[]={0x83,0xc4,0x2c,0x5d,0x5f,0x5e,0xc3};memcpy((void*)0x420494,unwind,sizeof(unwind));DrawEntry(Thing(10),1);Check(calls==0,"visible-building entry defers overlay until roof commands are queued");BuildingOverlayFlush(0x5425a0);Check(calls==2,"map queue flush emits the Inn indicator after roof commands");calls=0;DrawEntry(Thing(10),2);Check(calls==0,"other visible-thing classes bypass indicator");
 printf("PASS %d Inn timer, repeat, ownership, faction, draw geometry, pause and viewport checks.\n",checks);
}
