// Read-only selected-unit statistics; no random draws or combat state changes.
static char preciseStatText[4][48];
#include "PreciseStatValues.h"
static bool PreciseCompactArmor(int original){
 int id=*(U16*)0x4b274c;char value[48],line[96];if(!PreciseStatValue(id,2,value))return false;
 const char*armor=*(U32*)0x65205c?value:(const char*)Native(0x41094c,original);if(!armor)return false;
 char*p=line;const char*label="Armor: ";while(*label)*p++=*label++;for(int n=0;armor[n]&&p<line+94;++n)*p++=armor[n];*p=0;
 Native(0x43fd2c,531,349);Native(0x43fe50,(int)line);
 if(Thing(id)[1]==2){p=line;label="Speed: ";while(*label)*p++=*label++;p=StatNumber(p,Unit(id)[29]);*p=0;Native(0x43fd2c,531,365);Native(0x43fe50,(int)line);}return true;
}
static void PreciseStatDraw(int kind,int original){
 if(kind==2&&PreciseCompactArmor(original))return;
 if(*(U32*)0x65205c&&PreciseStatValue(*(U16*)0x4b274c,kind,preciseStatText[kind]))Native(0x43fe50,(int)preciseStatText[kind]);
 else Native(0x43fddc,original);
}
#define PRECISE_STAT_ENTRY(name,kind) \
extern "C" __declspec(naked) void name(){__asm{pushfd} __asm{pushad} \
 __asm{push eax} __asm{push kind} __asm{call PreciseStatDraw} __asm{add esp,8} \
 __asm{popad} __asm{popfd} __asm{ret}}
PRECISE_STAT_ENTRY(PreciseMeleeEntry,0)
PRECISE_STAT_ENTRY(PreciseRangedEntry,1)
PRECISE_STAT_ENTRY(PreciseArmorEntry,2)
PRECISE_STAT_ENTRY(PreciseStealthEntry,3)
#undef PRECISE_STAT_ENTRY

static void PreciseHitpointsDraw(const char* hp){Native(0x43fe50,(int)hp);}
extern "C" __declspec(naked) void PreciseHitpointsEntry(){__asm{
 pushfd
 pushad
 push eax
 call PreciseHitpointsDraw
 add esp,4
 popad
 popfd
 ret
}}
