// Shama'Li Herdmaster's replacement for its unavailable Summoning slot.
// Target validation is strict; the native Nature's Voice conversion routine
// performs the permanent ownership transfer and keeps War Wind's lists/counters.
static volatile U8 boncaGuaranteedChance;
static bool BoncaTameEligibleCaster(int id,bool active=true){
 if(id<1||id>=2048)return false;U8*t=Thing(id);int owner=t[24];
 return t[1]==2&&t[0]==45&&owner>=1&&owner<=8&&*(U8*)(0x544122+(owner-1)*257)==3&&
  Word(t,2)>0&&Word(t,2)<255&&Word(Unit(id),0)==id&&Word(Unit(id),16)>0&&
  Unit(id)[21]!=2&&Unit(id)[21]!=3&&(Flags(t)&0x80)&&(!active||!(Flags(t)&0x200020));
}
// Grant access independently of the learned bit. Casting still requires it.
static bool BoncaTameCaster(int id){return BoncaTameEligibleCaster(id)&&(Unit(id)[39]&16);}
static void BoncaTameGrant(int id){
 if(!BoncaTameEligibleCaster(id,false)||(Unit(id)[39]&16))return;
 Unit(id)[39]|=16u;
 if(Flags(Thing(id))&1)*(U32*)0x4b264c|=4u;
}
static bool BoncaTameTarget(int id){
 if(id<1||id>=2048)return false;U8*t=Thing(id);
 return t[1]==2&&t[0]==0&&t[24]==0&&Word(t,2)>0&&Word(t,2)<255&&
  Word(Unit(id),0)==id&&Word(Unit(id),16)>0&&Unit(id)[21]!=2&&Unit(id)[21]!=3&&
  *(U8*)(0x4b3c38+t[0]*32)==11&&!(Flags(t)&0x200020);
}
static int BoncaTameValidate(int caster,int x,int y){
 caster=(U16)caster;if(!BoncaTameCaster(caster))return 0;
 int target=Native(0x423e58,2,x&255,y&255);
 if(!BoncaTameTarget(target))return 0;
 Word(Unit(caster),2)=(U16)target;return 1;
}
extern "C" __declspec(naked) void BoncaTameValidatorEntry(){__asm{
 pushfd
 pushad
 push ebx
 push edx
 push eax
 call BoncaTameValidate
 add esp,12
 mov dword ptr [esp+28],eax
 popad
 popfd
 ret
}}
extern "C" __declspec(naked) void BoncaTameChanceEntry(){__asm{
 cmp byte ptr [boncaGuaranteedChance],0
 jne guaranteed
 push 0x453fb6
 push 0x49a7cc
 ret
 guaranteed:
 xor eax,eax
 ret
}}
static int BoncaTameEffect(int caster){
 caster=(U16)caster;if(!BoncaTameCaster(caster))return 0;
 int target=Word(Unit(caster),2);if(!BoncaTameTarget(target)||Unit(caster)[18]<20)return 0;
 U8 mana=Unit(caster)[18],nativeCost=*(U8*)0x4b6532;
 // The original routine computes its chance from caster mana and its legacy
 // global fee. Temporarily provide the fee, while the chance hook only returns
 // zero during this one deterministic Herdmaster cast.
 Unit(caster)[18]=100;*(U8*)0x4b6532=20;boncaGuaranteedChance=1;
 int result=Native(0x453ea8,caster);
 boncaGuaranteedChance=0;*(U8*)0x4b6532=nativeCost;
 Unit(caster)[18]=(U8)(mana-20);
 return result;
}
extern "C" __declspec(naked) void BoncaTameEffectEntry(){__asm{
 pushfd
 pushad
 push eax
 call BoncaTameEffect
 add esp,4
 mov dword ptr [esp+28],eax
 popad
 popfd
 ret
}}

// Menus may be used during tactical pause and while a unit is inside a building.
// Grant knowledge before the native menu reads its mask, without advancing time.
static void BoncaTameMenuGrant(int id){BoncaTameGrant((U16)id);}
extern "C" __declspec(naked) void BoncaTameMenuEntry(){__asm{
 pushfd
 pushad
 push edx
 call BoncaTameMenuGrant
 add esp,4
 popad
 popfd
 push ebx
 push ecx
 push esi
 sub esp,4
 push 0x44e536
 ret
}}
