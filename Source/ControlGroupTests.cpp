#include <windows.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "VehicleGather-Source.cpp"
static int checks,centres,selected;
static U32 heads[16],commands[2000*9];
static void Check(bool v,const char*m){++checks;if(!v){printf("FAIL %s\n",m);ExitProcess(1);}}
static void SelectRecord(int id){if(!id||id>=2048)return;int head=*(U16*)0x4b2640;if(!head)*(U16*)0x4b2640=id;else {int n=head;while(Word(Thing(n),69))n=Word(Thing(n),69);Word(Thing(n),69)=id;}Word(Thing(id),69)=0;++selected;}
__declspec(naked) static void SelectStub(){__asm{pushad
 push eax
 call SelectRecord
 add esp,4
 popad
 ret 8
}}
static void CenterRecord(int id){++centres;*(U32*)0x5440e2=0x99887766;}
__declspec(naked) static void CenterStub(){__asm{pushad
 push eax
 call CenterRecord
 add esp,4
 popad
 ret
}}
static void Jump(U32 site,U32 to){*(U8*)site=0xe9;*(U32*)(site+1)=to-site-5;}
static void UnitAt(int id,int owner=1){U8*t=Thing(id);t[0]=13;t[1]=2;t[24]=owner;Word(t,2)=id;Word(Unit(id),0)=id;Word(Unit(id),16)=100;}
static void World(){memset((void*)0x5044a0,0,2048*124);memset((void*)0x4ea7a0,0,255*120);memset((void*)0x4b99e0,0,10*36);*(U16*)0x4b2640=0;*(U8*)0x4b276c=*(U8*)0x4b276d=0;*(U8*)0x4b342c=1;*(U32*)0x542530=100;*(U32*)0x4b25a4=0x41fd58;*(U16*)0x4b2648=*(U16*)0x4b26ca=0;*(U32*)0x652000=0;*(U32*)0x65c000=0;*(U32*)0x652058=0;centres=selected=0;groupRecalling=groupCenter=groupRepeat=false;groupInputKey=-1;groupLastKey=groupLastTap=0;groupLastFrame=0;groupLastPlayer=1;for(int i=1;i<=20;++i)UnitAt(i);}
static void Selection(int a,int b=0,int c=0){*(U16*)0x4b2640=a;Word(Thing(a),69)=b;if(b)Word(Thing(b),69)=c;if(c)Word(Thing(c),69)=0;}
static void PaintReset(){memset(heads,0,sizeof(heads));memset(commands,0,sizeof(commands));*(U32*)0x5425a0=8;*(U32*)0x5425a8=0;*(U32*)0x5425ac=(U32)heads;*(U32*)0x5425b0=(U32)commands;}
static LONG WINAPI Crash(EXCEPTION_POINTERS*p){printf("CRASH eip=%lx address=%lx checks=%d\n",p->ContextRecord->Eip,(unsigned long)p->ExceptionRecord->ExceptionInformation[1],checks);fflush(stdout);ExitProcess(1);return 0;}
__declspec(naked) static void DrawQueued(U8*t,int*frame,int entry){__asm{pushad
 mov esi,[esp+36]
 mov ebp,[esp+40]
 mov eax,[ebp-12]
 mov edx,[esp+44]
 call edx
 popad
 ret
}}
__declspec(naked) static void InputProbe(int message,int key,U32 flags){__asm{pushad
 mov eax,[esp+36]
 mov edx,[esp+40]
 mov ebx,[esp+44]
 call GroupInputEntry
 popad
 ret
}}
int main(){AddVectoredExceptionHandler(1,Crash);if(VirtualAlloc((void*)0x400000,0x260000,0x3000,PAGE_EXECUTE_READWRITE)!=(void*)0x400000)return 77;FILE*f=fopen("work/shared-native-image.bin","rb");if(!f)return 1;fread((void*)0x400000,1,0xa0000,f);fclose(f);*(void**)0x620564=(void*)GetModuleHandleA;*(void**)0x620568=(void*)GetProcAddress;
 // Execute original group assignment/recall bodies; substitute selection UI and camera only.
 U8 deselect[]={0x66,0xc7,5,0x40,0x26,0x4b,0,0,0,0xc3};memcpy((void*)0x41cb5c,deselect,sizeof(deselect));Jump(0x41c730,(U32)SelectStub);Jump(0x42196c,(U32)CenterStub);Jump(0x47adac,(U32)GroupAssignEntry);*(U8*)0x47aeb1=0xe8;*(U32*)0x47aeb2=(U32)GroupCenterEntry-0x47aeb6;
 World();Selection(1,2);*(U8*)0x4b276c=1;ControlGroupKey(1);Check(GroupMembers(1)[0]==1&&GroupMembers(1)[1]==2&&GroupMembers(1)[2]==0,"Ctrl assignment executes native selected-unit storage");Selection(2,3);ControlGroupKey(2);Check(GroupMembers(1)[0]==1&&GroupMembers(1)[1]==0&&GroupMembers(2)[0]==2&&GroupMembers(2)[1]==3,"reassignment moves only chosen units out of previous group");Check(GroupNumber(Thing(1))==1&&GroupNumber(Thing(2))==2&&GroupNumber(Thing(3))==2,"one displayed number follows latest membership");
 Selection(1,3);Native(0x47adac,3);Check(GroupMembers(1)[0]==0&&GroupMembers(2)[0]==2&&GroupMembers(2)[1]==0,"legacy/native assignment also enforces unique groups");
 World();GroupMembers(1)[0]=1;GroupMembers(1)[1]=2;*(U32*)0x5440e2=0x12345678;ControlGroupKey(1);Check(selected==2&&centres==0&&*(U32*)0x5440e2==0x12345678,"single recall selects original group without any camera movement");Check(*(U32*)0x652058==0,"single recall cannot request a camera snap");ControlGroupKey(1);Check(centres==1&&*(U32*)0x5440e2==0x99887766,"double recall invokes the original centring path");Check(*(U32*)0x652058==0x47534e50,"double tap publishes one-shot snap after native centring");ControlGroupKey(1);Check(centres==1,"third tap begins a new pair");
 World();GroupMembers(1)[0]=1;ControlGroupKey(1);groupLastTap-=351;ControlGroupKey(1);Check(centres==0,"slow second press does not centre");ControlGroupKey(2);ControlGroupKey(1);Check(centres==0,"different group breaks double tap sequence");
 World();GroupMembers(1)[0]=1;ControlGroupKey(1);GroupInputObserve(0x100,'A',0);ControlGroupKey(1);Check(centres==0,"another keyboard action interrupts the tap pair");ControlGroupKey(0);ControlGroupKey(1);Check(centres==0,"group zero also interrupts the tap pair");
 World();GroupMembers(1)[0]=1;GroupInputObserve(0x100,'1',0);ControlGroupKey(1);GroupInputObserve(0x100,'1',0x40000000);ControlGroupKey(1);Check(selected==1&&centres==0,"held-key repeat is not a double tap");GroupInputObserve(0x100,'1',0);ControlGroupKey(1);Check(centres==1,"released and pressed key can double tap");
 World();GroupMembers(1)[0]=1;*(U8*)0x4b276d=1;ControlGroupKey(1);Check(selected==0&&centres==0,"Alt digit does not recall");*(U8*)0x4b276d=0;GroupMembers(0)[0]=1;ControlGroupKey(0);Check(centres==1,"legacy group zero preserves original centring");
 World();GroupMembers(1)[0]=1;Native(0x47ae00,1);Check(centres==1,"other native recall callers retain original centring");
 World();for(int g=1;g<=9;++g){for(int i=0;i<18;++i)GroupMembers(g)[i]=i+1;GroupUnique(g);for(int i=1;i<=18;++i)Check(GroupNumber(Thing(i))==g,"all 18 slots report the latest group 1 through 9");}
 World();GroupMembers(4)[0]=1;PaintReset();GroupNumberDraw(Thing(1),200,120);int records=*(U32*)0x5425a8;Check(records>=6&&records<25,"number queues a compact bitmap through original native box primitive");U16*r=(U16*)((U8*)commands+4);Check(r[0]==3&&r[1]==227&&r[2]==117&&r[3]==7&&r[4]==6&&r[5]==0&&r[6]==6&&r[7]==0,"badge background is placed at unit top right");for(int i=1;i<records;++i){U16*q=(U16*)((U8*)commands+i*36+4);Check(q[0]==3&&q[1]>=228&&q[1]<=231&&q[2]>=118&&q[2]<=122&&q[3]==1&&q[5]==14,"gold glyph pixels remain inside the badge");}
 UnitAt(1,2);PaintReset();GroupNumberDraw(Thing(1),200,120);Check(!*(U32*)0x5425a8,"enemy and ally units do not display your group numbers");UnitAt(1);*(U32*)(Thing(1)+16)=0x200020;Check(!GroupNumber(Thing(1)),"embarked or hidden units have no label");*(U32*)(Thing(1)+16)=0;Word(Unit(1),16)=0;Check(!GroupNumber(Thing(1)),"dead units have no label");Word(Unit(1),16)=100;*(U16*)0x4b26ca=1;PaintReset();GroupNumberDraw(Thing(1),200,120);Check(!*(U32*)0x5425a8,"menu screen suppresses map labels");*(U16*)0x4b26ca=0;PaintReset();GroupNumberDraw(Thing(1),500,120);Check(!*(U32*)0x5425a8,"classic viewport prevents HUD overlap");*(U32*)0x65c000=0x57494445;PaintReset();GroupNumberDraw(Thing(1),1000,120);Check(*(U32*)0x5425a8>0,"Enhanced UI viewport supports badges beyond classic width");
 World();GroupMembers(3)[0]=1;FILE*hp=fopen("work/group-labels/hp.bin","rb");if(!hp)return 1;fread((void*)0x65a000,1,4096,hp);fclose(hp);*(U8*)0x42095c=*(U8*)0x420802=*(U8*)0x420b74=0xc3;*(U32*)0x652040=(U32)UnitProgressDraw;*(U8*)0x659000=0;int frame[16]={};frame[5]=48;frame[3]=48;PaintReset();DrawQueued(Thing(1),frame+8,0x65a000);Check(*(U32*)0x5425a8>=6,"actual visible-unit hook draws badge even with health bars disabled");
 Thing(1)[1]=3;Thing(1)[0]=0;Word(Thing(1),2)=1;Word(Truck(1),0)=1;Truck(1)[21]=100;PaintReset();DrawQueued(Thing(1),frame+8,0x65a080);Check(*(U32*)0x5425a8>=6,"actual vehicle hook draws its group badge");
 World();for(int i=1;i<18;++i)Word(Thing(i),69)=i+1;Word(Thing(18),69)=0;*(U16*)0x4b2640=1;GroupMembers(9)[0]=19;Native(0x47adac,8);Check(GroupMembers(8)[17]==18&&GroupMembers(9)[0]==19,"full 18-unit assignment cannot erase adjacent group");
 *(U8*)0x650009=0xc3;InputProbe(0x100,'7',0x40000000);Check(groupInputKey=='7'&&groupRepeat,"native input wrapper reads original key repeat flag");InputProbe(0x100,'7',0);Check(!groupRepeat,"fresh key press clears native repeat state");
 World();for(int g=1;g<=9;++g)GroupMembers(g)[0]=g;PaintReset();for(int g=1;g<=9;++g)GroupNumberDraw(Thing(g),20+(g-1)*22,30);
 unsigned char pixels[260*60*3];for(int n=0;n<260*60;++n){pixels[n*3]=66;pixels[n*3+1]=57;pixels[n*3+2]=40;}
 for(unsigned n=0;n<*(U32*)0x5425a8;++n){U16*r=(U16*)((U8*)commands+n*36+4);for(int yy=r[2];yy<r[2]+r[3]&&yy<60;++yy)for(int xx=r[1];xx<r[1]+r[4]&&xx<260;++xx){int at=(yy*260+xx)*3;pixels[at]=r[5]==14?255:10;pixels[at+1]=r[5]==14?220:10;pixels[at+2]=r[5]==14?100:10;}}
 FILE*preview=fopen("work/group-labels/badges.ppm","wb");if(preview){fprintf(preview,"P6\n260 60\n255\n");fwrite(pixels,1,sizeof(pixels),preview);fclose(preview);}
 printf("PASS %d group membership, native recall, camera gating, repeat, digit and native badge-queue checks.\n",checks);
}
