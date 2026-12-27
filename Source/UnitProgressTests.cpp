#include <windows.h>
#include <stdio.h>
#include <string.h>
#include <initializer_list>
typedef unsigned char U8;typedef unsigned short U16;typedef unsigned U32;
static U8*Thing(int id){return (U8*)(0x5044a0+id*124);}static U16&Word(U8*p,int n){return *(U16*)(p+n);}static U8*Unit(int id){return (U8*)(0x4ea7a0+Word(Thing(id),2)*120);}static U32 Flags(U8*p){return *(U32*)(p+16);}
static void GroupNumberDraw(U8*,int,int){}
#include "UnitProgress-Source.h"
static int checks;static void Check(bool ok,const char*m){++checks;if(!ok){printf("FAIL %s\n",m);ExitProcess(1);}}
static int& Calls(){return *(int*)0x65ef00;}static int*Bar(int i){return (int*)(0x65f000+i*20);}
static void Reset(int task=0x13,int kind=11,int remaining=50,int total=100){memset((void*)0x5044a0,0,2048*124);memset((void*)0x4ea7a0,0,255*120);memset((void*)0x5425b8,0,751*9);Calls()=0;*(int*)0x4b3ae4=1;*(U8*)0x4b342c=1;*(U32*)0x4b25a4=0x41fd58;*(U16*)0x4b2648=0;*(U16*)0x4b26ca=0;*(U32*)0x652000=0;*(U32*)0x65c000=0;*(U8*)0x659000=1;U8*t=Thing(1);t[0]=15;t[1]=2;t[24]=1;Word(t,2)=1;Word(Unit(1),0)=1;Word(Unit(1),16)=100;Unit(1)[21]=(U8)task;*(U16*)(0x4b3c39+15*32)=100;U8*r=(U8*)0x5425c1;Word(r,0)=1;Word(r,3)=remaining;Word(r,5)=total;r[7]=(U8)kind;}
__declspec(naked) static void DrawQueued(U8*t,int*frame){__asm{pushad
 mov esi,[esp+36]
 mov ebp,[esp+40]
 mov eax,0x65a000
 call eax
 popad
 ret
}}
__declspec(naked) static void NativeTimerCreate(int id,int kind,int duration){__asm{pushad
 mov eax,[esp+36]
 mov ebx,[esp+40]
 mov edx,[esp+44]
 mov esi,0x426ef8
 call esi
 popad
 ret
}}
__declspec(naked) static void NativeTimerStep(){__asm{pushad
 mov eax,0x426f58
 call eax
 popad
 ret
}}
__declspec(naked) static void DrawVehicle(U8*t,int*frame){__asm{pushad
 mov esi,[esp+36]
 mov ebp,[esp+40]
 mov eax,[ebp-12]
 xor ecx,ecx
 mov edx,0x65a080
 call edx
 popad
 ret
}}
static void VehicleQueue(){int f[16]={};f[5]=48;f[3]=48;DrawVehicle(Thing(1),f+8);}
static void Queue(int x=200,int y=120){int f[16]={};f[5]=x-152;f[3]=y-72;DrawQueued(Thing(1),f+8);}
int main(int argc,char**argv){if(VirtualAlloc((void*)0x400000,0x260000,0x3000,PAGE_EXECUTE_READWRITE)!=(void*)0x400000)return 77;
 FILE*f=fopen(argc>1?argv[1]:"work/unit-progress/hp.bin","rb");if(!f)return 1;fread((void*)0x65a000,1,4096,f);fclose(f);*(BYTE*)0x42095c=*(BYTE*)0x420802=*(BYTE*)0x420b74=0xc3;*(U32*)0x652040=(U32)&UnitProgressDraw;
 // Log the native bordered-box call: x, y, fill width, colour, total width.
 BYTE paint[]={0x60,0x8b,0x3d,0,0xef,0x65,0,0x6b,0xff,20,0x81,0xc7,0,0xf0,0x65,0,0x89,0x07,0x89,0x57,4,0x89,0x4f,8,0x8b,0x44,0x24,36,0x89,0x47,12,0x8b,0x44,0x24,40,0x89,0x47,16,0xff,0x05,0,0xef,0x65,0,0x61,0xc2,20,0};memcpy((void*)0x4444d8,paint,sizeof(paint));
 FILE*native=fopen("work/shared-native-image.bin","rb");if(!native)return 1;fseek(native,0x26ef8,SEEK_SET);fread((void*)0x426ef8,1,0x271dc-0x26ef8,native);fclose(native);
 Reset();*(int*)0x4b3ae4=0;NativeTimerCreate(1,11,100);int actual;Check(UnitProgressValue(Thing(1),&actual)&&actual==0,"original native timer creation produces empty progress");for(int i=0;i<25;++i)NativeTimerStep();Check(UnitProgressValue(Thing(1),&actual)&&actual==6,"original timer advances bar to one quarter");
 *(U32*)(Thing(1)+16)|=4;for(int i=0;i<20;++i)NativeTimerStep();Check(UnitProgressValue(Thing(1),&actual)&&actual==6,"native suspended work leaves progress unchanged");*(U32*)(Thing(1)+16)&=~4u;
 for(int i=0;i<75;++i)NativeTimerStep();Check(*(int*)0x4b3ae4==0&&!UnitProgressValue(Thing(1),&actual),"original completion removes timer and hides bar");
 for(int task=0;task<=0x72;++task){Reset(task,task==0x13?11:task>=0x19&&task<=0x1c?12:task>=0x14&&task<=0x18?13:14);int width=-1;bool expected=task>=0x13&&task<=0x30;Check(UnitProgressValue(Thing(1),&width)==expected,"only research, training and body-upgrade tasks qualify");if(expected)Check(width==12,"every supported task uses its real timer ratio");}
 for(int kind=11;kind<=14;++kind)for(int remain: {100,75,50,25,1,0}){Reset(kind==11?0x13:kind==12?0x19:kind==13?0x14:0x1d,kind,remain);int w=-1;Check(UnitProgressValue(Thing(1),&w)&&w==(24*(100-remain)+50)/100,"work advances from empty to full using remaining time");Queue();Check(Calls()==1&&Bar(0)[0]==200&&Bar(0)[1]==120&&Bar(0)[2]==w&&Bar(0)[3]==14&&Bar(0)[4]==24,"native visible-unit hook draws gold bar in health slot for healthy unit");}
 Reset();Word(Unit(1),16)=50;Queue();Check(Calls()==2&&Bar(0)[3]==77&&Bar(0)[1]==120&&Bar(1)[3]==14&&Bar(1)[1]==114,"damage stacks progress six pixels above actual native health bar");Word(Unit(1),16)=100;Calls()=0;Queue();Check(Calls()==1&&Bar(0)[1]==120,"healing returns progress to health-bar slot");
 Reset();Word(Unit(1),16)=50;*(U8*)0x659000=0;Queue();Check(Calls()==1&&Bar(0)[1]==120,"hidden health-bar option does not reserve an empty extra row");
 Reset();Word((U8*)0x5425c1,0)=0x801;int width;Check(UnitProgressValue(Thing(1),&width)&&width==12,"native encoded timer owner supported");
 Reset();Word((U8*)0x5425c1,0)=2;Check(!UnitProgressValue(Thing(1),&width),"another unit timer excluded");
 Reset();((U8*)0x5425c1)[7]=12;Check(!UnitProgressValue(Thing(1),&width),"wrong timer kind excluded");
 Reset();Word((U8*)0x5425c1,5)=0;Check(!UnitProgressValue(Thing(1),&width),"zero duration safe");Reset();Word((U8*)0x5425c1,3)=101;Check(!UnitProgressValue(Thing(1),&width),"corrupt remaining duration safe");
 Reset();*(int*)0x4b3ae4=0;Queue();Check(!Calls(),"completed or cancelled work disappears when timer removed");
 for(int n: {-1,751,0x7fffffff}){Reset();*(int*)0x4b3ae4=n;Check(!UnitProgressValue(Thing(1),&width),"invalid timer counts rejected");}
 Reset();Word(Unit(1),16)=0;Queue();Check(!Calls(),"dead unit hidden");
 Reset();Thing(1)[24]=2;Check(!UnitProgressValue(Thing(1),&width),"enemy work information not disclosed");
 Reset();*(U32*)(Thing(1)+16)=0x200020;Queue();Check(!Calls(),"contained or hidden unit skipped");
 Reset();Thing(1)[1]=3;Check(!UnitProgressValue(Thing(1),&width),"vehicles excluded");Reset();Thing(1)[1]=1;Check(!UnitProgressValue(Thing(1),&width),"buildings excluded");
 Reset();Word(Thing(1),2)=255;Check(!UnitProgressValue(Thing(1),&width),"invalid extension safe");Reset();Word(Unit(1),0)=2;Check(!UnitProgressValue(Thing(1),&width),"stale extension safe");
 for(int mode=0;mode<4;++mode){Reset();if(mode==0)*(U32*)0x4b25a4=0x468bf0;if(mode==1)*(U16*)0x4b2648=1;if(mode==2)*(U16*)0x4b26ca=1;if(mode==3)*(U32*)0x652000=1;UnitProgressDraw(Thing(1),200,120);Check(!Calls(),"menus, modal dialogs, end screens and save picker hidden");}
 Reset();for(int y: {1,120,449})for(int x: {1,200,493}){Calls()=0;UnitProgressDraw(Thing(1),x,y);Check(Calls()==1,"classic viewport boundary accepted");}
 for(int y: {0,450}){Calls()=0;UnitProgressDraw(Thing(1),200,y);Check(!Calls(),"classic vertical edges clipped");}
 Reset();*(U32*)0x65c000=0x57494445;UnitProgressDraw(Thing(1),1399,732);Check(Calls()==1,"widescreen canvas edges accepted");Calls()=0;UnitProgressDraw(Thing(1),1400,732);UnitProgressDraw(Thing(1),1399,733);Check(!Calls(),"widescreen sidebar and HUD protected");
 Reset();Word(Unit(1),16)=50;UnitProgressDraw(Thing(1),200,5);Check(!Calls(),"stacked bar clipped at top edge");
 Reset();*(U32*)0x652040=0;Queue();Check(!Calls(),"health hook remains safe without progress callback");
 Reset();Thing(1)[1]=3;Thing(1)[0]=0;Word((U8*)0x4e9828,0)=1;((U8*)0x4e9828)[21]=50;*(U16*)0x4b4804=100;VehicleQueue();Check(Calls()==1&&Bar(0)[2]==12,"damaged vehicle displays native half-health bar");Calls()=0;((U8*)0x4e9828)[21]=100;VehicleQueue();Check(Calls()==0,"full-health vehicle hides health bar");((U8*)0x4e9828)[21]=50;*(U8*)0x659000=0;VehicleQueue();Check(Calls()==0,"shared unit health toggle hides vehicle health bar");*(U8*)0x659000=1;VehicleQueue();Check(Calls()==1,"same toggle re-enables damaged vehicle bar");
 printf("PASS %d native timer, task, health stacking, queue-hook and viewport checks. Drawing is captured by a native-call fixture substitute.\n",checks);
}
