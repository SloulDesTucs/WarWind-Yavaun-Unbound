// A read-only indicator of the next native recruitment check, shared by own Inns.
static bool InnProgressValue(U8*t,int*height){
 if(t<Thing(1)||t>=Thing(2048)||((U32)(t-Thing(0))%124)||t[1]!=1||t[0]>=24||t[24]!=*(U8*)0x4b342c||t[24]<1||t[24]>8)return false;
 if(*(U8*)(0x4b5e4c+t[0]*24)!=1)return false;
 int id=(t-Thing(0))/124,ext=Word(t,2);if(ext<1||ext>=200)return false;U8*b=(U8*)(0x503f28+ext*7);
 if(Word(b,0)!=id||!Word(b,2))return false;
 int count=*(int*)0x4b3ae4;if(count<1||count>750)return false;
 int preferred=*(U16*)(0x544192+(t[24]-1)*257),fallback=-1;
 for(int n=1;n<=count;++n){U8*r=(U8*)(0x5425b8+n*9);if(r[7]!=15)continue;int actor=Word(r,0)&0x7ff;
  if(actor<1||actor>=2048||Thing(actor)[1]!=2||Thing(actor)[24]!=t[24])continue;
  int ue=Word(Thing(actor),2);if(ue<1||ue>=255||Word(Unit(actor),0)!=actor||!Word(Unit(actor),16))continue;
  unsigned total=Word(r,5),remaining=Word(r,3);if(!total||remaining>total)continue;
  if(actor==preferred){*height=((total-remaining)*48+total/2)/total;return true;}
  if(fallback<0)fallback=((total-remaining)*48+total/2)/total;
 }
 if(fallback<0)return false;*height=fallback;return true;
}
static bool InnProgressPlacement(U8*t,int*x,int*y){
 if(*(U32*)0x4b25a4!=0x41fd58||*(U16*)0x4b2648||*(U16*)0x4b26ca||*(U32*)0x652000)return false;
 int width=*(U8*)(0x4b5e53+t[0]*24),height=*(U8*)(0x4b5e54+t[0]*24);if(width<1||width>16||height<1||height>16)return false;
 *x=(Pos((t-Thing(0))/124).x-(int)*(U8*)0x5440e5+width)*24+3;
 *y=(Pos((t-Thing(0))/124).y-(int)*(U8*)0x5440e4)*24+(height*24-50)/2;
 bool wide=*(U32*)0x65c000==0x57494445;
 return *x>=0&&*y>=0&&*x+5<=(wide?1424:518)&&*y+50<=(wide?736:453);
}
#ifndef INN_PROGRESS_FIXTURE
static void InnProgressRect(int x,int y,int w,int h,int colour){__asm{
 pushad
 push 0x5425a0
 push 0
 push 0
 push w
 push colour
 mov eax,x
 mov edx,y
 mov ebx,h
 mov ecx,w
 mov esi,0x4444d8
 call esi
 popad
 }}
#else
static void InnProgressRect(int x,int y,int w,int h,int colour);
#endif
static void BuildingBarPaint(int x,int y,int fill,int colour){
 InnProgressRect(x,y,5,50,8);InnProgressRect(x+1,y+1,3,48,0);if(fill)InnProgressRect(x+1,y+49-fill,3,fill,colour);
}
static void InnProgressDrawShift(U8*t,int shift){int fill,x,y;if(!InnProgressValue(t,&fill)||!InnProgressPlacement(t,&x,&y))return;
 x+=shift;bool wide=*(U32*)0x65c000==0x57494445;if(x+5>(wide?1424:518))return;BuildingBarPaint(x,y,fill,14);
}
extern "C" void __cdecl InnProgressDraw(U8*t){InnProgressDrawShift(t,0);}
static bool BuildingHealthValue(U8*t,int*fill){
 if(!*(U8*)0x659000||t<Thing(1)||t>=Thing(2048)||((U32)(t-Thing(0))%124)||t[1]!=1||t[0]>=24||t[24]>8||(*(U32*)(t+16)&0x200020))return false;
 int id=(t-Thing(0))/124,ext=Word(t,2);if(ext<1||ext>=200)return false;U8*b=(U8*)(0x503f28+ext*7);
 unsigned maximum=*(U16*)(0x4b5e4d+t[0]*24),hp=Word(b,2);if(Word(b,0)!=id||!maximum||!hp||hp>=maximum)return false;
 if(t[24]!=*(U8*)0x4b342c){
  int player=*(U8*)0x4b342c-1,x=Pos(id).x/2,y=Pos(id).y/2,visible=0,level=0;
  if(player<0||player>=8)return false;
  __asm{pushad
  mov eax,player
  mov edx,5
  mov ebx,x
  mov ecx,y
  mov esi,0x42aa9c
  call esi
  mov visible,eax
  popad
  }
  if(!visible)return false;
  __asm{pushad
  mov eax,t
  mov edx,1
  mov esi,0x423830
  call esi
  mov level,eax
  popad
  }
  if(level)return false;
 }
 *fill=(hp*48+maximum/2)/maximum;if(*fill<1)*fill=1;return true;
}
// Accumulate visible own buildings; emit bars only after all roof/sprite
// commands are queued. Native queue layer 0 is painted last, in insertion order.
static U16 buildingOverlayPending[200];
static void ResetBuildingOverlays(){memset(buildingOverlayPending,0,sizeof(buildingOverlayPending));}
static void BuildingOverlayCollect(U8*t){
 if(t<Thing(1)||t>=Thing(2048)||((U32)(t-Thing(0))%124)||t[1]!=1||t[0]>=24||t[24]>8)return;
 int ext=Word(t,2);if(ext>0&&ext<200)buildingOverlayPending[ext]=(U16)((t-Thing(0))/124);
}
static void BuildingOverlayFlush(int queue){
 if(queue!=0x5425a0)return;
#ifndef INN_PROGRESS_FIXTURE
 WallPlansDraw();
#endif
 for(int ext=1;ext<200;++ext){int id=buildingOverlayPending[ext];buildingOverlayPending[ext]=0;if(!id)continue;
  // Three rectangles at most; never overrun the native command buffer.
  if(*(U32*)(0x5425a0+8)+3>*(U32*)(0x5425a0+4))continue;
  // Buildings no longer display health/construction bars. Keep the Inn's
  // independent gold recruitment timer at its normal position.
  InnProgressDrawShift(Thing(id),0);
 }
}
extern "C" __declspec(naked) void BuildingOverlayEntry(){__asm{
 pushfd
 pushad
 push eax
 call BuildingOverlayFlush
 add esp,4
 popad
 popfd
 push ebx
 push ecx
 push edx
 push esi
 push edi
 push 0x444431
 ret
}}
// Preserve native class, object and layer arguments. Collection has no draw order.
extern "C" __declspec(naked) void InnProgressEntry(){__asm{
 pushfd
 pushad
 cmp eax,1
 jne ordinary_inn_draw
 push edx
 call BuildingOverlayCollect
 add esp,4
 ordinary_inn_draw:
 popad
 popfd
 push esi
 push edi
 push ebp
 mov ebp,esp
 sub esp,0x2c
 push 0x420494
 ret
}}
