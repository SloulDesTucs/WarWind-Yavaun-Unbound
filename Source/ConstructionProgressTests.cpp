#include <windows.h>
#include <stdio.h>
#include <string.h>
typedef unsigned char U8;typedef unsigned short U16;typedef unsigned U32;struct Point{short x,y;};
static U8*Thing(int i){return(U8*)(0x5044a0+i*124);}static U16&Word(U8*p,int n){return*(U16*)(p+n);}static U8*Unit(int i){return(U8*)(0x4ea7a0+Word(Thing(i),2)*120);}static Point Pos(int i){return*(Point*)(Thing(i)+4);}static bool Worker(int id){return id>0&&id<2048&&Thing(id)[1]==2&&Thing(id)[0]==43&&Word(Thing(id),2)>0&&Word(Thing(id),2)<255&&Word(Unit(id),0)==id&&Word(Unit(id),16)>0;}
#include "ConstructionProgress-State.h"
#define BUILDING_CONSTRUCTION_PROGRESS
#include "BuildingSpeed-Source.h"
#include "InnProgress-Source.h"
static int checks;static void Check(bool ok,const char*m){++checks;if(!ok){printf("FAIL %s\n",m);ExitProcess(1);}}
static U32 heads[2048],commands[2000*9];
static void World(int type=1){memset((void*)0x5044a0,0,2048*124);memset((void*)0x503f28,0,200*7);memset((void*)0x4ea7a0,0,255*120);ResetConstructionProgress();ResetBuildingOverlays();*(U8*)0x659000=1;*(U8*)0x4b342c=1;*(U32*)0x4b25a4=0x41fd58;*(U16*)0x4b2648=*(U16*)0x4b26ca=0;*(U32*)0x652000=*(U32*)0x65c000=0;*(U8*)0x5440e5=*(U8*)0x5440e4=0;*(int*)0x4b3ae4=0;
 U8*t=Thing(10);t[0]=type;t[1]=1;t[24]=1;Word(t,2)=1;*(Point*)(t+4)={2,2};Word((U8*)0x503f2f,0)=10;Word((U8*)0x503f2f,2)=100;*(U16*)(0x4b5e4d+type*24)=500;
 memset(heads,0,sizeof(heads));memset(commands,0,sizeof(commands));*(U32*)0x5425a0=1024;*(U32*)0x5425a4=2000;*(U32*)0x5425a8=0;*(U32*)0x5425ac=(U32)heads;*(U32*)0x5425b0=(U32)commands;
}
static int AddHp(int id,int amount){U8*b=(U8*)(0x503f28+Word(Thing(id),2)*7);int max=*(U16*)(0x4b5e4d+Thing(id)[0]*24);Word(b,2)=(U16)(Word(b,2)+amount>max?max:Word(b,2)+amount);return Word(b,2)==max;}
__declspec(naked) static void NativeHp(){__asm{pushad
 push edx
 push eax
 call AddHp
 add esp,8
 mov [esp+28],eax
 popad
 ret
}}
static void Work(int site,int id,int amount){__asm{pushad
 mov eax,id
 mov edx,amount
 mov esi,site
 call esi
 popad
}}
static void Queue(){__asm{pushad
 mov eax,0x5425a0
 call BuildingOverlayEntry
 popad
}}
static void Jump(U32 a,U32 target){*(U8*)a=0xe9;*(U32*)(a+1)=target-a-5;}
int main(){if(VirtualAlloc((void*)0x400000,0x260000,0x3000,PAGE_EXECUTE_READWRITE)!=(void*)0x400000)return 77;FILE*f=fopen("work/shared-native-image.bin","rb");if(!f)return 2;fread((void*)0x400000,1,0x260000,f);fclose(f);Jump(0x44c028,(U32)NativeHp);*(U8*)0x42ec0a=*(U8*)0x42f077=0xe8;*(U32*)0x42ec0b=(U32)BuildingConstructionEntry-0x42ec0f;*(U32*)0x42f078=(U32)BuildingConstructionEntry-0x42f07c;*(U8*)0x42ec0f=*(U8*)0x42f07c=0xc3;
 for(int type=0;type<24;++type){World(type);int fill=-1;Check(!ConstructionProgressValue(Thing(10),&fill),"damaged completed building alone never starts construction bar");Work(0x42ec0a,10,2);Check(Word((U8*)0x503f2f,2)==108&&ConstructionProgressValue(Thing(10),&fill)&&fill==10,"all faction types use native scaled construction progress");Word((U8*)0x503f2f,2)=496;Work(0x42ec0a,10,2);Check(!ConstructionProgressValue(Thing(10),&fill),"bar disappears at native completion");Word((U8*)0x503f2f,2)=100;Work(0x42f077,10,2);Check(!ConstructionProgressValue(Thing(10),&fill),"repair cannot revive completed construction bar");}
 World();ConstructionProgressOnWork(10,0x42ec0f,8);int fill;Thing(10)[24]=2;Check(!ConstructionProgressValue(Thing(10),&fill),"enemy construction progress hidden");
 World();U8*w=Thing(1);w[0]=43;w[1]=2;w[24]=1;Word(w,2)=1;Word(Unit(1),0)=1;Word(Unit(1),16)=40;Word(Unit(1),2)=10;Unit(1)[21]=11;*(int*)0x4b3ae4=1;Word((U8*)0x5425c1,0)=0x801;((U8*)0x5425c1)[7]=5;Check(ConstructionProgressValue(Thing(10),&fill),"loaded native kind-5 construction timer restores bar without changing simulation");ResetConstructionProgress();((U8*)0x5425c1)[7]=20;Check(!ConstructionProgressValue(Thing(10),&fill),"repair timer cannot be mistaken for construction");
 World();ConstructionProgressOnWork(10,0x42ec0f,8);InnProgressRect(147,83,5,50,2); // existing roof/opaque rectangle on last native layer
 BuildingOverlayCollect(Thing(10));BuildingOverlayCollect(Thing(10));BuildingOverlayFlush(0x5425a0);
 Check(*(U32*)0x5425a8==4,"duplicate visible roof passes emit just one complete bar");U32*roof=(U32*)heads[0];U32*bar=(U32*)roof[0];Check(bar!=0&&((U16*)(bar+1))[0]==3,"bar is appended after roof in final layer");U32*inside=(U32*)bar[0];U32*brown=(U32*)inside[0];Check(((U16*)(brown+1))[5]==6,"construction fill uses brown colour");Check(heads[12]==0,"overlay avoids old priority-six layer");
 World();ConstructionProgressOnWork(10,0x42ec0f,8);BuildingOverlayCollect(Thing(10));*(U32*)0x5425a4=2;BuildingOverlayFlush(0x5425a0);Check(*(U32*)0x5425a8==0,"native queue capacity protected");
 World();ConstructionProgressOnWork(10,0x42ec0f,8);BuildingOverlayCollect(Thing(10));U8 unwind[]={0x5f,0x5e,0x5a,0x59,0x5b,0xc3};memcpy((void*)0x444431,unwind,sizeof(unwind));Queue();Check(*(U32*)0x5425a8==3,"real queue entry hook injects overlays and preserves native prologue");
 World();int health;Check(BuildingHealthValue(Thing(10),&health)&&health==10,"damaged completed building uses existing brown vertical health fill");Word((U8*)0x503f2f,2)=500;Check(!BuildingHealthValue(Thing(10),&health),"full-health building has no health bar");Word((U8*)0x503f2f,2)=200;*(U8*)0x659000=0;Check(!BuildingHealthValue(Thing(10),&health),"unit health toggle also disables building health");BuildingOverlayCollect(Thing(10));BuildingOverlayFlush(0x5425a0);Check(*(U32*)0x5425a8==0,"disabled health toggle suppresses building overlay");
 World();Thing(10)[24]=2;memset((void*)0x545610,255,8*0x1680);Check(!BuildingHealthValue(Thing(10),&health),"fog hides enemy building health");memset((void*)0x545610,0,8*0x1680);Check(BuildingHealthValue(Thing(10),&health),"visible enemy building can show damaged health");
 World();U8*leader=Thing(1);leader[0]=42;leader[1]=2;leader[24]=1;Word(leader,2)=1;Word(Unit(1),0)=1;Word(Unit(1),16)=100;*(int*)0x4b3ae4=1;*(U16*)0x544192=1;U8*timer=(U8*)0x5425c1;Word(timer,0)=0x801;Word(timer,3)=50;Word(timer,5)=100;timer[7]=15;BuildingOverlayCollect(Thing(10));BuildingOverlayFlush(0x5425a0);Check(*(U32*)0x5425a8==6,"damaged Inn shows health and recruitment bars simultaneously");U32*node=(U32*)heads[0];for(int i=0;i<3;++i)node=(U32*)node[0];Check(((U16*)(node+1))[1]==154,"recruitment bar shifts alongside damaged Inn health bar");
 printf("PASS %d construction/repair, load-timer, brown fill, roof-layer and queue-hook checks. Native HP body is stubbed.\n",checks);
}
