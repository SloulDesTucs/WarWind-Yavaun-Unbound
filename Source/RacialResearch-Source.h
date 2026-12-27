// Shama'Li Elemental research uses the native saved research bit 0x4000.
// Paid by a Guru at a Temple; obsolete basic/elite military research is removed.
static const int ElementalResearchCost=1500;
extern "C" __declspec(naked) void OriginalRacialResearch(){__asm{
 push ecx
 push esi
 push ebp
 sub esp,4
 push 0x4500b6
 ret
}}
static U32 RacialResearchMask(U32 original,int definition,int role,U8*clan){
 if(!clan||clan[42]!=3||definition<0||definition>=24)return original;
 int site=*(U8*)(0x4b5e4c+definition*24);
 if(site==3&&(role==5||role==7))return 0;
 if(site==5){if(role==2||role==3||role==5||role==7)return 0;
  if(role==10){int player=(int)(clan-(U8*)0x5440f8)/257+1;
   if(!InsightResearched(player))return 0x8000;
   return (*(U32*)(clan+144)&0x4000)?0:0x4000;
  }
 }return original;
}
extern "C" __declspec(naked) void RacialResearchEntry(){__asm{
 push ebp
 mov ebp,esp
 sub esp,12
 mov [ebp-4],eax
 mov [ebp-8],edx
 mov [ebp-12],ebx
 call OriginalRacialResearch
 pushfd
 pushad
 push dword ptr [ebp-12]
 push dword ptr [ebp-8]
 push dword ptr [ebp-4]
 push eax
 call RacialResearchMask
 add esp,16
 mov [esp+28],eax
 popad
 popfd
 mov esp,ebp
 pop ebp
 ret
}}
static bool ElementalResearchActor(int id){
 if(id<1||id>=2048)return false;U8*t=Thing(id);int p=t[24],e=Word(t,2);
 if(t[1]!=2||t[0]!=51||p<1||p>8||e<1||e>=255||Word(Unit(id),0)!=id||!Word(Unit(id),16)||!(Flags(t)&0x80)||Flags(t)&0x200020)return false;
 int definition=(U16)Native(0x44ae44,Pos(id).x,Pos(id).y);
 return definition==24&&*(U8*)(0x544122+(p-1)*257)==3;
}
static int RacialResearchCharge(int cost,int reason,int player,U8*actor){
 int id=actor>=Thing(1)&&actor<Thing(2048)?(actor-Thing(0))/124:0;
 if(ElementalResearchActor(id)){
  if(player!=actor[24]||(InsightResearched(player)&&(*(U32*)(0x544188+(player-1)*257)&0x4000)))return 0;
  for(int other=1;other<2048;++other)if(other!=id&&Thing(other)[24]==player&&Thing(other)[1]==2&&Thing(other)[0]==51&&Word(Thing(other),2)>0&&Word(Thing(other),2)<255&&Word(Unit(other),0)==other&&Word(Unit(other),16)&&Unit(other)[21]==19&&ElementalResearchActor(other))return 0;
  cost=InsightResearched(player)?ElementalResearchCost:1250;
 }return Native(0x421844,cost,reason,player);
}
extern "C" __declspec(naked) void RacialResearchPriceEntry(){__asm{
 pushfd
 pushad
 push esi
 push ebx
 push edx
 push eax
 call RacialResearchCharge
 add esp,16
 mov [esp+28],eax
 popad
 popfd
 ret
}}
extern "C" __declspec(naked) void OriginalElementalTransform(){__asm{
 push ebx
 push ecx
 push esi
 mov ebx,eax
 push 0x4513c1
 ret
}}
static int ElementalTransform(int id,U8*clan){
 id=(U16)id;if(id<1||id>=2048||Thing(id)[1]!=2||Thing(id)[0]!=51)return -1;
 int owner=Thing(id)[24],e=Word(Thing(id),2);if(owner<1||owner>8||clan!=(U8*)(0x5440f8+(owner-1)*257))return 0;
 return clan[42]==3&&clan[65]&&(*(U32*)(clan+144)&0x4000)&&e>0&&e<255&&Word(Unit(id),0)==id&&Word(Unit(id),16)&&(Flags(Thing(id))&0x80)&&!(Flags(Thing(id))&0x200020)&&(Unit(id)[35]&31)==31;
}
extern "C" __declspec(naked) void ElementalTransformEntry(){__asm{
 pushfd
 pushad
 push edx
 push eax
 call ElementalTransform
 add esp,8
 cmp eax,-1
 je elemental_original
 mov [esp+28],eax
 popad
 popfd
 ret
 elemental_original:
 popad
 popfd
 jmp OriginalElementalTransform
}}
