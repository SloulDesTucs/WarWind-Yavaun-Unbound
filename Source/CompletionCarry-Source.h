// Presentation-only completion notices, around the native per-unit simulation.
// Snapshot actual work, not starting objects or HP repairs. Native execution is unchanged.
struct CompletionWatch {int id,type,owner,task,target,hp;U8 occupied[256];};
static bool CompletionActor(int id){return id>0&&id<2048&&Thing(id)[1]==2&&Thing(id)[0]<=70&&Word(Thing(id),2)>0&&Word(Thing(id),2)<255&&Word(Unit(id),0)==id&&Word(Unit(id),16)>0;}
static void CompletionText(int id,const char* suffix){
 if(id<1||id>=2048||Thing(id)[24]!=*(U8*)0x4b342c)return;
 U8*t=Thing(id);unsigned resource=t[1]==2?0x8000015a+t[0]:t[1]==3?0x800001c5+t[0]:t[1]==1?0x800001a9+t[0]:0;
 const char*name=resource?(const char*)Native(0x41094c,resource):"Landmine";char text[90];int n=0;
 if(!name)return;while(*name&&n<64){char c=*name++;if(c!='<'&&c!='>')text[n++]=c;}
 for(int i=0;suffix[i]&&n<89;++i)text[n++]=suffix[i];text[n]=0;
 Native(0x4183cc,(int)text,150);
}
static void CompletionBefore(int id,CompletionWatch*w){
 w->id=0;if(!CompletionActor(id)||Thing(id)[24]!=*(U8*)0x4b342c)return;
 U8*t=Thing(id),*u=Unit(id);int task=u[21];w->id=id;w->owner=t[24];w->type=t[0];w->task=task;w->target=0;w->hp=0;
 if(task>=11&&task<=16){int target=Word(u,2);if(target>0&&target<2048&&Thing(target)[1]==1&&Thing(target)[0]<24){int e=Word(Thing(target),2);if(e>0&&e<200&&Word((U8*)(0x503f28+e*7),0)==target){w->target=target;w->hp=Word((U8*)(0x503f28+e*7),2);}}}
 if(task>=70&&task<=72&&(*(U32*)(t+20)&0x10000u)){int target=Word(u,2);if(target>0&&target<2048&&Thing(target)[1]==3&&Thing(target)[0]<6&&Word(Thing(target),2)>0&&Word(Thing(target),2)<100&&Word(Truck(target),0)==target){w->target=target;w->hp=Truck(target)[21];}}
 if(task==74&&(*(U32*)(t+20)&0x20000000u)){
  memset(w->occupied,0,sizeof(w->occupied));for(int n=1;n<2048;++n)if(Thing(n)[1])w->occupied[n>>3]|=1u<<(n&7);
 }else if(!w->target&&!(task>=25&&task<=28&&(*(U32*)(t+20)&0x1000)))w->id=0;
}
static void CompletionAfter(CompletionWatch*w){
 if(!w->id)return;
 if(w->target&&w->task>=70&&w->task<=72){U8*t=Thing(w->target);int e=Word(t,2);if(t[1]!=3||t[0]>=6||e<1||e>=100)return;int max=*(U16*)(0x4b4804+t[0]*28);if(Word(Truck(w->target),0)==w->target&&max>0&&w->hp<max&&Truck(w->target)[21]>=max)CompletionText(w->target," completed.");return;}
 if(w->target){U8*t=Thing(w->target);int e=Word(t,2);if(t[1]!=1||t[0]>=24||e<1||e>=200)return;U8*b=(U8*)(0x503f28+e*7);int max=*(U16*)(0x4b5e4d+t[0]*24);
  if(Word(b,0)==w->target&&max>0&&w->hp<max&&Word(b,2)>=max)CompletionText(w->target," completed.");return;}
 if(w->task>=25&&w->task<=28){if(CompletionActor(w->id)&&Thing(w->id)[24]==w->owner&&Thing(w->id)[0]!=w->type)CompletionText(w->id," training completed.");return;}
 for(int n=1;n<2048;++n)if(!(w->occupied[n>>3]&(1u<<(n&7)))&&Thing(n)[24]==w->owner&&(Thing(n)[1]==5&&Thing(n)[0]==0))CompletionText(n," completed.");
}
static int CarryHeroRace(int type){if(type>=52&&type<=54)return 0;if(type>=55&&type<=57)return 2;if(type==58||type==59)return 3;if(type>=61&&type<=63)return 1;return -1;}
static bool CarryEligible(int id){
 if(!CompletionActor(id))return false;U8*t=Thing(id);int owner=*(U8*)0x4b342c;
 if(t[24]!=owner||owner<1||owner>8||!(Flags(t)&0x80)||Unit(id)[21]==2||Unit(id)[21]==3)return false;
 int race=*(U8*)(0x544122+(owner-1)*257),type=t[0],role=*(U8*)(0x4b3c38+type*32);
 if(role==12)return CarryHeroRace(type)==race;
 return Native(0x42b3c0,id)==race&&role!=1&&role!=4&&role!=11&&role!=13;
}
static void CarryCycle(int direction){
 int start=*(int*)0x4b6f14;if(start<0||start>=2048)start=0;
 int step=(direction&2047)==2047?-1:1,id=start;
 for(int n=0;n<2048;++n){id=(id+step+2048)%2048;if(id==start)break;if(CarryEligible(id)){*(int*)0x4b6f14=id;return;}}
 *(int*)0x4b6f14=start;
}
#ifndef COMPLETION_CARRY_FIXTURE
extern "C" __declspec(naked) void OriginalCompletionRun(){__asm{
 push ebx
 push ecx
 push esi
 push edi
 push ebp
 push 0x4306d5
 ret
}}
extern "C" __declspec(naked) void CompletionRunEntry(){__asm{
 sub esp,280
 pushfd
 pushad
 lea eax,[esp+36]
 push eax
 push edx
 call CompletionBefore
 add esp,8
 popad
 popfd
 call OriginalCompletionRun
 pushfd
 pushad
 lea eax,[esp+36]
 push eax
 call CompletionAfter
 add esp,4
 popad
 popfd
 lea esp,[esp+280]
 ret
}}
extern "C" __declspec(naked) void CarryCycleEntry(){__asm{
 pushfd
 pushad
 push eax
 call CarryCycle
 add esp,4
 popad
 popfd
 ret
}}
#endif
