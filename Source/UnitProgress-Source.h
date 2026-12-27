// Real native work timers, also used by the game's progress list (0x456f7c).
// Queue: 1..count, nine-byte records; id +0, remaining +3, original +5, kind +7.
static bool UnitProgressValue(U8*t,int*width){
 if(t<Thing(1)||t>=Thing(2048)||((U32)(t-Thing(0))%124)||t[1]!=2||t[24]!=*(U8*)0x4b342c||!t[24]||t[0]>70||Flags(t)&0x200020)return false;
 int id=(t-Thing(0))/124,ext=Word(t,2);if(ext<=0||ext>=255||Word(Unit(id),0)!=id||!Word(Unit(id),16))return false;
 int task=Unit(id)[21],kind=task==0x13?11:task>=0x19&&task<=0x1c?12:task>=0x14&&task<=0x18?13:task>=0x1d&&task<=0x30?14:-1;
 if(kind<0)return false;int count=*(int*)0x4b3ae4;if(count<1||count>750)return false;
 for(int i=1;i<=count;++i){U8*r=(U8*)(0x5425b8+i*9);int owner=Word(r,0);if((owner!=id&&owner!=id+0x800)||r[7]!=kind)continue;
  unsigned total=Word(r,5),remaining=Word(r,3);if(!total||remaining>total)continue;
  *width=((total-remaining)*24+total/2)/total;return true;
 }return false;
}
static bool UnitProgressPlacement(U8*t,int*x,int*y){
 if(*(U32*)0x4b25a4!=0x41fd58||*(U16*)0x4b2648||*(U16*)0x4b26ca||*(U32*)0x652000)return false;
 int hp=Word(Unit((t-Thing(0))/124),16),max=*(U16*)(0x4b3c39+t[0]*32);
 if(*(U8*)0x659000&&max>0&&hp<max)*y-=6;
 bool wide=*(U32*)0x65c000==0x57494445;
 return *x>=1&&*x<=(wide?1399:493)&&*y>=1&&*y<=(wide?732:449);
}
#ifndef UNIT_PROGRESS_FIXTURE
static void UnitProgressPaint(int x,int y,int width){__asm{pushad
 push 0x5425a0
 push 6
 push 1
 push 24
 push 0x0e
 mov eax,x
 mov edx,y
 mov ebx,2
 mov ecx,width
 mov esi,0x4444d8
 call esi
 popad
}}
#else
static void UnitProgressPaint(int x,int y,int width);
#endif
extern "C" void __cdecl UnitProgressDraw(U8*t,int x,int y){GroupNumberDraw(t,x,y);int width;if(UnitProgressValue(t,&width)&&UnitProgressPlacement(t,&x,&y))UnitProgressPaint(x,y,width);}
