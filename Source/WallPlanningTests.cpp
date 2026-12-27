#include <windows.h>
#include <cstdio>
#include <cstring>
typedef unsigned char U8;typedef unsigned short U16;typedef unsigned U32;
struct Point{short x,y;};
static U8*Thing(int id){return (U8*)(0x5044a0+id*124);}static U16&Word(U8*p,int n){return *(U16*)(p+n);}static U8*Unit(int id){return (U8*)(0x4ea7a0+Word(Thing(id),2)*120);}static U32&Flags(U8*p){return *(U32*)(p+16);}
static int Abs(int x){return x<0?-x:x;}static bool Inside(Point p){return (unsigned)p.x<192&&(unsigned)p.y<192;}static Point Pos(int id){return *(Point*)(Thing(id)+4);}static int Distance(Point a,Point b){return (a.x-b.x)*(a.x-b.x)+(a.y-b.y)*(a.y-b.y);}
static bool Eligible(){return true;}static bool Worker(int id){return id>0&&id<2048&&Thing(id)[1]==2&&(Thing(id)[0]==13||Thing(id)[0]==14||Thing(id)[0]==23||Thing(id)[0]==24||Thing(id)[0]==33||Thing(id)[0]==34||Thing(id)[0]==43||Thing(id)[0]==44)&&Word(Thing(id),2)>0&&Word(Thing(id),2)<255&&Word(Unit(id),0)==id&&Word(Unit(id),16)>0;}
static int RealNative(U32 fn,int a=0,int d=0,int b=0,int c=0){int out;__asm{pushad
 mov eax,a
 mov edx,d
 mov ebx,b
 mov ecx,c
 call fn
 mov out,eax
 popad
 }return out;}
static void NativeAction(int id,int code,int tile){__asm{pushad
 push tile
 mov eax,1
 mov edx,id
 mov ebx,code
 xor ecx,ecx
 mov esi,0x48a684
 call esi
 popad
}}
static int Native(U32 fn,int a=0,int d=0,int b=0,int c=0){if(fn==0x425568||fn==0x423e58||fn==0x4249c8||fn==0x4508dc)return RealNative(fn,a,d,b,c);return 0;}
static int orders,paints,lastCode,lastTile;
static void Order(int id,int code,Point p){++orders;lastCode=code;lastTile=p.y*192+p.x;Unit(id)[21]=code==0x59?0:code;Word(Thing(id),25)=lastTile;if(code==0x59)RealNative(0x4271dc,id,-1);}
static void Stop(int id){Order(id,0x59,Pos(id));}
static void InnProgressRect(int,int,int,int,int){++paints;}
static bool ForcefieldCanBuild(int id){return id>0&&id<2048&&Thing(id)[0]==14&&Thing(id)[24]==1;}
static bool playback;static bool WallReplayPlayback(){return playback;}static void WallOrder(int id,int code,Point p){Order(id,code,p);}
#define SETUP_API(type,library,name) ((type)GetProcAddress(GetModuleHandleA(library),name))
#include "RoadAccess-Source.h"
#include "ConstructionAccess-Source.h"
static int TacticsInput(int,int){return 0;}
#include "WallPlanning-Source.h"
static int checks;static void Check(bool v,const char*m){++checks;if(!v){printf("FAIL %s\n",m);fflush(stdout);ExitProcess(1);}}
static U32& Bank(){return *(U32*)0x544124;}
static void Mouse(int x,int y){*(short*)0x4c2c25=(short)(x*24+12);*(short*)0x4c2c27=(short)(y*24+12);}
static void Reset(){memset((void*)0x5044a0,0,2048*124);memset((void*)0x4ea7a0,0,255*120);for(int t=0;t<192*192;++t)*(U16*)(0x4f1f28+t*2)=0x1000;memset((void*)0x5425b8,0,751*9);WallPlansReset();playback=false;orders=paints=0;*(int*)0x4b3ae4=0;*(U32*)0x4b25a4=0x41fd58;*(U16*)0x4b2648=*(U16*)0x4b26ca=0;*(U32*)0x652000=0;*(U32*)0x65c000=0;*(U8*)0x4b342c=1;*(U16*)0x4b2640=1;*(U16*)0x4b60ec=0x4b;*(U16*)0x4b60ee=5;*(U8*)0x5440e4=*(U8*)0x5440e5=0;*(U32*)0x5425a4=2000;*(U32*)0x5425a8=0;Bank()=1000;
 U8*t=Thing(1);t[0]=13;t[1]=2;t[24]=1;Word(t,2)=1;*(Point*)(t+4)={10,10};Word(Unit(1),0)=1;Word(Unit(1),16)=45;*(U8*)0x4b2660=0;
}
static void Drag(){Mouse(11,10);Check(WallInput(0x201,0)==1,"press captures wall placement");Check(*(U16*)0x4b60ec==0&&*(U16*)0x4b60ee==1,"native placement polling disabled while dragging");Mouse(14,10);WallPlansDraw();Check(paints==16,"four transparent outlines drawn during drag");Check(Bank()==1000&&orders==0,"preview is free and issues no order");Check(WallInput(0x202,0)==1,"release confirms line");Check(wallPlans[1].count==4&&Bank()==1000,"confirmed waiting segments remain free");}
int main(int argc,char**argv){if(VirtualAlloc((void*)0x400000,0x270000,0x3000,PAGE_EXECUTE_READWRITE)!=(void*)0x400000)return 77;if(argc!=2)return 2;FILE*f=fopen(argv[1],"rb");if(!f)return 2;fread((void*)0x400000,1,0x260000,f);fclose(f);
 U16 line[192];for(int n=0;n<1000;++n){Point a={(short)((n*37)%192),(short)((n*23)%192)},b={(short)((n*73+19)%192),(short)((n*47+5)%192)};int count=WallLine(a,b,line);Check(count==1+(Abs(b.x-a.x)>Abs(b.y-a.y)?Abs(b.x-a.x):Abs(b.y-a.y)),"line length and capacity");Check(line[0]==a.y*192+a.x&&line[count-1]==b.y*192+b.x,"line endpoints");for(int i=1;i<count;++i)Check(line[i]!=line[i-1]&&Abs(line[i]%192-line[i-1]%192)<=1&&Abs(line[i]/192-line[i-1]/192)<=1,"continuous unique tiles");}
 Reset();Drag();int before=orders;WallPlansTick(1);Check(orders==before+1&&lastCode==0x4b&&lastTile==1931,"only first segment dispatched");Check(Bank()==1000,"dispatch does not prepay queue");
 // Exercise the real worker construction-start routine, including cost deduction
 // and native work timer, rather than simulating the money/timing requirement.
 RealNative(0x436acc,1,5,1,0x4b62b0);Check(Bank()==940,"native start charges exactly one 60R solid wall");Check(WallTimer(1),"native construction timer exists");Check(!WallExists(1931),"wall has no physical object before construction completes");before=orders;WallPlansTick(2);Check(orders==before&&Bank()==940,"active native construction is not charged again");
 Check(WallInput(0x204,0)==1&&!wallPlans[1].actor,"cancel removes waiting queue immediately");Check(!WallTimer(1),"cancel stops current native construction timer");Check(Bank()==940,"cancel never charges the remaining segments");Check(WallInput(0x205,0)==1,"cancel release cannot open another action");paints=0;WallPlansDraw();Check(paints==0,"cancelled outlines vanish without a tick");
 Reset();Drag();Bank()=59;before=orders;WallPlansTick(1);Check(orders==before&&wallPlans[1].count==4,"insufficient funds waits without prepayment");Bank()=60;WallPlansTick(66);Check(orders==before+1,"queue resumes when one segment is affordable");WallNewOrder(1);Check(!wallPlans[1].actor,"replacement order cancels plan");
 Reset();Drag();Word(Unit(1),16)=0;WallPlansTick(1);Check(!wallPlans[1].actor,"builder death removes plan");
 Reset();Mouse(11,10);WallInput(0x201,0);Check(WallInput(0x100,27)==1&&!wallDrag.actor,"Escape cancels drag");Check(Bank()==1000&&!wallPlans[1].actor,"cancelled drag costs nothing");
 Reset();*(U16*)0x4b60ec=7;Mouse(11,10);Check(WallInput(0x201,0)==0,"other placement tools unchanged");
 Reset();*(U16*)0x4b2648=1;Mouse(11,10);Check(WallInput(0x201,0)==0,"menus not intercepted");
 Reset();Thing(1)[0]=14;*(U16*)0x4b60ec=0x4c;Mouse(11,10);WallInput(0x201,0);Mouse(14,10);WallInput(0x202,0);Check(wallPlans[1].command==0x4c,"Forcefield line retains its native wall type");
 Reset();Drag();wallSave.size=1;wallSave.count=sizeof(wallSave)-8;wallSave.magic=0x4e4c5057;wallSave.version=1;for(int e=0;e<255;++e)wallSave.plans[e]=wallPlans[e];wallSave.check=WallSaveCheck(wallSave);WallPlansReset();Check(WallRestoreRecord(wallSave)&&wallPlans[1].count==4,"save record restores waiting line");wallSave.check^=1;WallPlansReset();Check(!WallRestoreRecord(wallSave)&&!wallPlans[1].actor,"corrupt record rejected without restoring plans");
 Reset();Drag();playback=true;before=orders;WallPlansTick(1);Check(orders==before,"playback does not duplicate recorded wall commands");
 Reset();Drag();WallPlansTick(1);int nextBefore=orders;Thing(2)[0]=1;Thing(2)[1]=5;Thing(2)[24]=1;Word(Thing(2),25)=30;*(Point*)(Thing(2)+4)={11,10};*(U16*)(0x4f1f28+1931*2)=0x1002;WallPlansTick(2);Check(wallPlans[1].head==1&&orders==nextBefore+1&&lastTile==1932,"completed front advances to the next segment only");
 Reset();U8 route[6];memcpy(route,(void*)0x443b78,6);const U8 noRoute[]={0x31,0xc0,0xc2,4,0};memcpy((void*)0x443b78,noRoute,5);NativeAction(1,0x4b,1931);Check(Unit(1)[21]==0x4b||Unit(1)[21]==0x4c,"original native wall command enters its construction state");Check(Word(Thing(1),25)==1931,"original command preserves target tile");Check(Bank()==1000,"original order does not pay before construction starts");memcpy((void*)0x443b78,route,6);
 Reset();Drag();FILE*save=fopen("work/wall-plans/queue-save.NSV","wb");Check(save!=0,"open fixture save");char sig[10]={};fwrite(sig,1,10,save);for(int i=0;i<25;++i){U32 h[2]={1,1};fwrite(h,1,8,save);fputc(0,save);}fclose(save);GetFullPathNameA("work/wall-plans/queue-save.NSV",260,(char*)0x4b48e2,0);strcpy((char*)0x4b49e6,(char*)0x4b48e2);WallPlansSave();WallPlansReset();WallPlansRestore();Check(wallPlans[1].count==4,"actual save append and scan restore line");
 Reset();const U8 fallback[]={0xb8,0xd2,4,0,0,0xc3};memcpy((void*)0x650004,fallback,sizeof(fallback));Check(RealNative((U32)WallInputEntry,0x777,0)==1234,"unhandled input reaches existing pause/group chain");Mouse(11,10);Check(RealNative((U32)WallInputEntry,0x201,0)==1&&wallDrag.actor==1,"actual input entry captures wall drag");
 Reset();Drag();WallPlansTick(1);WallNewOrder(1,0x4b,1931);Check(wallPlans[1].actor==1,"native acknowledgement preserves current plan");WallNewOrder(1,0x4b,1939);Check(!wallPlans[1].actor,"genuinely different wall order replaces plan");
 Reset();*(U16*)0x4b60ec=0x4c;Mouse(11,10);Check(WallInput(0x201,0)==1&&!wallDrag.actor,"simple worker cannot start Forcefield drag");
 Reset();Drag();WallPlansTick(1);wallOrderCaller=0x4893ea;Check(WallNativeContinuation(1,0x4b),"native automatic continuation suppressed");wallPlans[1]=WallPlan{};Check(WallNativeContinuation(1,0x4b),"late continuation after last segment also suppressed");Check(!WallNativeContinuation(1,1),"native replacement move still accepted");wallOrderCaller=0x41bc85;Check(!WallNativeContinuation(1,0x4b),"direct wall order not classified as native continuation");

 for(int command=0x4b;command<=0x4e;++command){
  Reset();Thing(1)[0]=14;if(command==0x4d||command==0x4e){*(U8*)0x544122=1;Thing(1)[0]=24;}*(U16*)0x4b60ec=command;Drag();before=orders;WallPlansTick(1);Check(orders==before+1&&lastCode==command,"every line tool dispatches correct native command");
  int type=command==0x4b?1:command==0x4c?2:command==0x4d?4:3;int price=*(U16*)(WallPriceTable(command)+*(U8*)0x544122*2);int bank=Bank();RealNative(0x436acc,1,5,type,WallPriceTable(command));Check(Bank()==bank-price,"native line start charges one segment only");Check(WallTimer(1),"all line tools keep native work timer");before=orders;WallPlansTick(2);Check(orders==before,"active line timer prevents double dispatch");
  Check(WallInput(0x204,0)==1&&!wallPlans[1].actor&&!WallTimer(1),"cancel any line removes queue and work timer");Check(Bank()==bank-price,"cancel leaves remaining line uncharged");
  Reset();Thing(1)[0]=14;if(command==0x4d||command==0x4e){*(U8*)0x544122=1;Thing(1)[0]=24;}*(U16*)0x4b60ec=command;Drag();wallSave.size=1;wallSave.count=sizeof(wallSave)-8;wallSave.magic=0x4e4c5057;wallSave.version=1;for(int e=0;e<255;++e)wallSave.plans[e]=wallPlans[e];wallSave.check=WallSaveCheck(wallSave);WallPlansReset();Check(WallRestoreRecord(wallSave)&&wallPlans[1].command==command,"all line types save/restore");
  wallOrderCaller=0x4893ea;Check(WallNativeContinuation(1,command),"all line tools suppress native continuation");
 }
 Reset();Thing(2)[0]=3;Thing(2)[1]=5;*(Point*)(Thing(2)+4)={11,10};*(U16*)(0x4f1f28+1931*2)=0x1002;Check(WallExists(1931,0x4e)&&!WallExists(1931,0x4b),"roads do not count as solid walls");Thing(2)[0]=1;Check(!WallExists(1931,0x4e)&&WallExists(1931,0x4b),"walls do not count as roads");

 Reset();*(U8*)0x544122=0;Thing(1)[16]|=1;U8*other=Thing(2);other[0]=14;other[1]=2;other[24]=1;Word(other,2)=2;*(Point*)(other+4)={18,10};Word(Unit(2),0)=2;Word(Unit(2),16)=45;other[16]|=1;*(U16*)0x4b2640=0x801;
 Check(WallChooseBuilder({11,10},0x4b)==1,"solid wall uses nearest selected worker");Check(!WallCanBuildLine(1,0x4e)&&!WallCanBuildLine(2,0x4d),"Tha Roon cannot plan either road");Check(WallChooseBuilder({11,10},0x4c)==2,"Forcefield chooses eligible Architect over nearer ordinary worker");*(U8*)0x544122=1;Thing(2)[0]=24;Bank()=0;Check(WallCanBuildLine(2,0x4d),"allowed road builder waits for funds");

 // The input history, rather than only the endpoints, defines road corners.
 for(int command=0x4d;command<=0x4e;++command){
  Reset();Thing(1)[0]=14;if(command==0x4d||command==0x4e){*(U8*)0x544122=1;Thing(1)[0]=24;}*(U16*)0x4b60ec=command;Mouse(11,10);WallInput(0x201,0);Mouse(15,10);WallInput(0x200,0);Mouse(15,14);WallInput(0x200,0);Mouse(18,14);WallInput(0x200,0);WallPlansDraw();
  Check(wallDrag.count==12,"road retains horizontal/vertical/horizontal legs");Check(wallDrag.tiles[4]==10*192+15&&wallDrag.tiles[8]==14*192+15,"road retains both corners");int savedCount=wallDrag.count;WallPlansDraw();Check(wallDrag.count==savedCount,"stationary redraw does not reshape road");
  Mouse(18,16);WallInput(0x202,0);Check(wallPlans[1].count==14&&wallPlans[1].tiles[13]==16*192+18,"release appends final road leg");Check(Bank()==1000,"bent preview remains free");
  for(int n=1;n<wallPlans[1].count;++n){int a=wallPlans[1].tiles[n-1],b=wallPlans[1].tiles[n];Check(Abs(a%192-b%192)+Abs(a/192-b/192)==1,"road never takes a diagonal step");}
  Reset();Thing(1)[0]=14;if(command==0x4d||command==0x4e){*(U8*)0x544122=1;Thing(1)[0]=24;}*(U16*)0x4b60ec=command;Mouse(11,10);WallInput(0x201,0);Mouse(11,15);WallInput(0x200,0);Mouse(16,15);WallInput(0x202,0);Check(wallPlans[1].tiles[5]==15*192+11&&wallPlans[1].count==11,"vertical first then horizontal keeps the vertical endpoint");
 }
 Reset();wallDrag.command=0x4e;wallDrag.start=wallDrag.end={0,0};wallDrag.count=1;wallDrag.tiles[0]=0;WallDragUpdate({191,191});Check(wallDrag.count==192&&wallDrag.end.x==191&&wallDrag.end.y==0,"long bent road remains within saved queue capacity");
 Reset();wallDrag.command=0x4e;wallDrag.start=wallDrag.end={10,10};wallDrag.count=1;wallDrag.tiles[0]=1930;WallDragUpdate({15,10});WallDragUpdate({12,10});Check(wallDrag.count==3,"backtracking trims duplicate road tiles");
 Reset();Mouse(11,10);WallInput(0x201,0);Mouse(15,10);WallInput(0x200,0);Mouse(15,14);WallInput(0x202,0);Check(wallPlans[1].count==5,"solid walls retain direct diagonal behaviour");
 printf("Wall planning: %d checks passed\n",checks);return 0;
}


