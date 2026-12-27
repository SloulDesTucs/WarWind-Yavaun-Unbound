// +300% building construction and repair progress: 4x native rate.
// Hook only the two worker building-progress calls, never the general HP routine.
static int BuildingConstructionAmount(int id,int amount){
 if(id<=0||id>=2048||amount<=0)return amount;
 U8*t=Thing(id);if(t[1]!=1||t[0]>=24)return amount;
 unsigned ext=Word(t,2);if(ext==0||ext>=200)return amount;
 U8*b=(U8*)(0x503f28+ext*7);
 unsigned maximum=*(U16*)(0x4b5e4d+t[0]*24),current=Word(b,2);
 if(current>=maximum)return amount;
 unsigned progress=(unsigned)amount*4u,remaining=maximum-current;
 return (int)(progress<remaining?progress:remaining);
}
extern "C" __declspec(naked) void BuildingConstructionEntry(){__asm{
 pushfd
 pushad
 push edx
 push eax
 call BuildingConstructionAmount
 add esp,8
 mov dword ptr [esp+20],eax
#ifdef BUILDING_CONSTRUCTION_PROGRESS
 push eax
 push dword ptr [esp+40]
 push dword ptr [esp+36]
 call ConstructionProgressOnWork
 add esp,12
#endif
 popad
 popfd
 push 0x44c028
 ret
}}
