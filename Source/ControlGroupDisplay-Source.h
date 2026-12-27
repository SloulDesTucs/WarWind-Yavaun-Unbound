// Group membership uses the native 10 x 18-word table. Group 0 keeps legacy use.
static bool groupNumbersVisible=true,groupNumbersHeld=false;
static bool groupRecalling,groupCenter,groupRepeat,groupDidCenter;
static int groupInputKey=-1,groupLastKey,groupLastPlayer;
static U32 groupLastTap,groupLastFrame;
static U16* GroupMembers(int group){return(U16*)(0x4b99e0+group*36);}
static U32 GroupMilliseconds(){typedef DWORD(WINAPI*ClockFn)();static ClockFn clock;if(!clock)clock=SETUP_API(ClockFn,"KERNEL32.dll","GetTickCount");return clock();}
static void GroupUnique(int latest){
 if(latest<1||latest>9)return;U16*assigned=GroupMembers(latest);
 for(int group=0;group<=9;++group)if(group!=latest){U16*members=GroupMembers(group);int out=0;
  for(int i=0;i<18&&members[i];++i){bool moved=false;for(int n=0;n<18&&assigned[n];++n)if(members[i]==assigned[n])moved=true;if(!moved)members[out++]=members[i];}
  for(;out<18;++out)members[out]=0;
 }
}
extern "C" __declspec(naked) void OriginalGroupAssign(){__asm{
 push ebx
 push edx
 mov ebx,eax
 mov edx,ebx
 push 0x47adb2
 ret
}}
static int GroupAssign(int group){if(group<0||group>9)return 0;U16 adjacent=GroupMembers(group)[18];int result=Native((U32)OriginalGroupAssign,group);GroupMembers(group)[18]=adjacent;GroupUnique(group);groupLastKey=0;return result;}
extern "C" __declspec(naked) void GroupAssignEntry(){__asm{
 pushfd
 pushad
 push eax
 call GroupAssign
 add esp,4
 mov [esp+28],eax
 popad
 popfd
 ret
}}
static void GroupInputObserve(int message,int key,U32 flags){if(message==0x100||message==0x104){groupInputKey=key;groupRepeat=(flags&0x40000000u)!=0;if(key<'1'||key>'9')groupLastKey=0;}}
extern "C" __declspec(naked) void GroupInputEntry(){__asm{
 pushfd
 pushad
 push ebx
 push edx
 push eax
 call GroupInputObserve
 add esp,12
 popad
 popfd
 cmp eax,0x100
 push 0x650009
 ret
}}
static bool GroupDoubleTap(int group,U32 now){bool doubleTap=groupLastKey==group&&(U32)(now-groupLastTap)<=350;groupLastKey=doubleTap?0:group;groupLastTap=now;return doubleTap;}
extern "C" void __cdecl ControlGroupKey(int group){
 if(group<0||group>9||*(U8*)0x4b276d)return;
 if(groupInputKey==group+'0'&&groupRepeat)return;
 if(*(U8*)0x4b276c){if(group)Native(0x47adac,group);return;}
 U32 frame=*(U32*)0x542530;int player=*(U8*)0x4b342c;
 if(frame<groupLastFrame||player!=groupLastPlayer)groupLastKey=0;groupLastFrame=frame;groupLastPlayer=player;
 groupCenter=group==0;if(group)groupCenter=GroupDoubleTap(group,GroupMilliseconds());else groupLastKey=0;groupRecalling=true;groupDidCenter=false;
 Native(0x47ae00,group);groupRecalling=false;
 // Publish after the native recall has chosen its original centre. The renderer
 // consumes this once, bypassing glide for this double-tap only.
 if(group>0&&groupCenter&&groupDidCenter)*(volatile U32*)0x652058=0x47534e50;
}
extern "C" __declspec(naked) void GroupCenterEntry(){__asm{
 pushfd
 cmp byte ptr [groupRecalling],0
 je original_group_center
 cmp byte ptr [groupCenter],0
 jne original_group_center
 popfd
 ret
 original_group_center:
 popfd
 mov byte ptr [groupDidCenter],1
 push 0x42196c
 ret
}}
static int GroupNumber(U8*t){
 if(t<Thing(1)||t>=Thing(2048)||((U32)(t-Thing(0))%124)||t[24]!=*(U8*)0x4b342c||!t[24]||Flags(t)&0x200020)return 0;
 int id=(t-Thing(0))/124,ext=Word(t,2);
 if(t[1]==2){if(ext<1||ext>=255||Word(Unit(id),0)!=id||!Word(Unit(id),16))return 0;}
 else if(t[1]==3){if(ext<1||ext>=100||Word(Truck(id),0)!=id||!Truck(id)[21])return 0;}else return 0;
 for(int group=1;group<=9;++group)for(int n=0;n<18&&GroupMembers(group)[n];++n)if(GroupMembers(group)[n]==id)return group;
 return 0;
}
#ifndef GROUP_LABEL_FIXTURE
static void GroupRect(int x,int y,int width,int height,int colour){__asm{
 pushad
 push 0x5425a0
 push 6
 push 0
 push width
 push colour
 mov eax,x
 mov edx,y
 mov ebx,height
 mov ecx,width
 mov esi,0x4444d8
 call esi
 popad
}}
#else
static void GroupRect(int x,int y,int width,int height,int colour);
#endif
// Compact 4x5 digits: seven-pixel badge height is 30% below the old ten.
static const U8 groupDigits[9][5]={
 {2,6,2,2,7},{14,1,6,8,15},{14,1,6,1,14},
 {9,9,15,1,1},{15,8,14,1,14},{7,8,14,9,6},
 {15,1,2,4,4},{6,9,6,9,6},{6,9,7,1,14}};
static void GroupNumberDraw(U8*t,int x,int y){
 if(!groupNumbersVisible)return; int group=GroupNumber(t);if(!group||*(U32*)0x4b25a4!=0x41fd58||*(U16*)0x4b2648||*(U16*)0x4b26ca||*(U32*)0x652000)return;
 x+=27;y-=3;bool wide=*(U32*)0x65c000==0x57494445;
 if(x<1||y<1||x+6>(wide?1424:518)||y+7>(wide?740:456))return;
 GroupRect(x,y,6,7,0);
 for(int row=0;row<5;++row){U8 bits=groupDigits[group-1][row];for(int col=0;col<4;){if(!(bits&(1<<(3-col)))){++col;continue;}int first=col;while(col<4&&(bits&(1<<(3-col))))++col;GroupRect(x+1+first,y+1+row,col-first,1,14);}}
}
