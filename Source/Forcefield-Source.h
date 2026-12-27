#include "ResearchCost-Source.h"
#include "BuildingPrice-Source.h"
#include "Forcefield-Policy.h"
#include "RoadAccess-Source.h"
#include "ConstructionAccess-Source.h"
static bool ForcefieldCanBuild(int id){
 if(id<=0||id>=2048)return false;U8*t=Thing(id);int owner=t[24],ext=Word(t,2);
 return t[1]==2&&t[0]==14&&owner>=1&&owner<=8&&*(U8*)(0x544122+(owner-1)*257)==0&&ext>0&&ext<255&&Word(Unit(id),0)==id&&Word(Unit(id),16)>0;
}
static int ForcefieldAvailability(int owner,int type){
 owner=(U16)owner;type=(U16)type;
 if(owner<1||owner>8||type!=14||*(U8*)(0x544122+(owner-1)*257)!=0)return 0x10000;
 return *(U32*)(0x544124+(owner-1)*257)>=*(U16*)0x4b62ba?0:1;
}
static int ForcefieldRejectConstruction(int id,int category,int type){
 if(!Eligible())return 0;
 if(((U16)category==5&&(U16)type==1)||(U16)category==4){if(!ConstructionActorAllowed((U16)id,(U16)category==4?0x49:0x4b))return 1;}
 if((U16)category!=5)return 0;
 bool denied=((U16)type==0&&!ConstructionActorAllowed((U16)id,74))||((U16)type==2&&!ForcefieldCanBuild((U16)id))||((U16)type==3&&!RoadOrderAllowed((U16)id,0x4e))||((U16)type==4&&!RoadOrderAllowed((U16)id,0x4d));if(!denied)return 0;
 id=(U16)id;if(id>0&&id<2048&&Thing(id)[1]==2&&Word(Thing(id),2)>0&&Word(Thing(id),2)<255){Native(0x42b344,id,0);Word(Unit(id),2)=0;}return 1;
}
static int RestrictedBuildAvailability(int owner,int menu,int type){
 if((U16)menu==6&&(ConstructionRace((U16)owner)!=1||(U16)type!=24))return 0x10000;
 int command=(U16)menu==7?0x4b:(U16)menu==14?0x49:(U16)menu>=11&&(U16)menu<=13?(U16)menu+59:0;
 if(command&&!ConstructionAllowed((U16)owner,command))return 0x10000;
 if((U16)menu==13&&(U16)type!=14)return 0x10000; // Cruiser menu is Architect-only.
 if((U16)menu==8)return ForcefieldAvailability(owner,type);
 if((U16)menu==9&&!RoadOwnerAllowed((U16)owner))return 0x10000; // Rock Road
 if((U16)menu==10&&ConstructionRace((U16)owner)!=2)return 0x10000; // Eaggra Paved Road
 return -1; // Keep all original worker, dependency and price checks.
}
extern "C" __declspec(naked) void ForcefieldAvailabilityEntry(){__asm{
 pushfd
 pushad
 push ebx
 push edx
 push eax
 call RestrictedBuildAvailability
 add esp,12
 cmp eax,-1
 je originalAvailability
 mov dword ptr [esp+28],eax
 popad
 popfd
 ret
 originalAvailability:
 popad
 popfd
 push ecx
 push esi
 push edi
 push ebp
 sub esp,4
 push 0x4508e3
 ret
}}
extern "C" __declspec(naked) void ForcefieldConstructionEntry(){__asm{
 pushfd
 pushad
 push ebx
 push edx
 push eax
 call ForcefieldRejectConstruction
 add esp,12
 test eax,eax
 jz originalConstruction
 popad
 popfd
 ret
 originalConstruction:
 popad
 popfd
 push esi
 push edi
 push ebp
 sub esp,0x0c
 push 0x436ad2
 ret
}}
static int ForcefieldStep(int actor,const Point*p){return Eligible()&&p&&ForcefieldActorBlocked(actor,p->x,p->y,1);}
static int ForcefieldVehicleStep(int actor,int x,int y){return Eligible()&&ForcefieldActorBlocked(actor,x,y,2);}
extern "C" __declspec(naked) void ForcefieldStepEntry(){__asm{
 pushfd
 pushad
 push edx
 push eax
 call ForcefieldStep
 add esp,8
 test eax,eax
 jz nativeStep
 popad
 popfd
 xor eax,eax
 ret
 nativeStep:
 popad
 popfd
 push ecx
 push esi
 push edi
 push ebp
 sub esp,0x18
 push 0x42556f
 ret
}}
extern "C" __declspec(naked) void ForcefieldVehicleEntry(){__asm{
 pushfd
 pushad
 push ebx
 push edx
 push eax
 call ForcefieldVehicleStep
 add esp,12
 test eax,eax
 jz nativeVehicle
 popad
 popfd
 xor eax,eax
 ret
 nativeVehicle:
 popad
 popfd
 push esi
 push edi
 push ebp
 sub esp,0x1c
 push 0x43caea
 ret
}}

// Keep the original O action marker; rebinding and grid hotkeys remain intact.
static const char* SpellActionInfo(unsigned id){
 static const U32 first[]={0x8000002cu,0x80000077u,0x800000c2u,0x8000010du};
 static const char* const info[]={
  "Clairvoyance\nMana: 10 | Effect: reveals map and removes illusions | Damage: none | Area: 10-tile reveal",
  "Mind Blast\nMana: 10 per pulse | Effect: single-target attack | Damage: 12 per pulse, ignores armor",
  "Compulsive Fear\nMana: 10 | Effect: makes nearby living units flee | Damage: none | Area: up to 4 targets within 4 tiles",
  "Mind Shield\nMana: 30 | Effect: conceals a unit or eligible object | Damage: none",
  "Command Voice\nMana: 60 | Effect: may permanently convert one eligible living target | Damage: none",
  "Fiery Bolt\nMana: 15 | Effect: fire attack on living units | Damage: 20-40 before armor | Area: 7 x 7 tiles",
  "Crumble\nMana: 35 | Effect: damages buildings, vehicles and other constructs | Damage: 300-400 before armor | Area: 7 x 7 tiles",
  "Blood Boil\nMana: 60 | Buff: +3 armor, +2 speed, +10 attack damage | Target dies when the effect expires",
  "Phantasm\nMana: 30 | Effect: summons one controlled creature illusion | Damage: none",
  "Land Vision\nMana: 5 | Effect: self-buff for vision and detection | Damage: none",
  "Ground Friend\nMana: 5 | Effect: lets a friendly unit cross difficult terrain without its movement penalty | Damage: none",
  "Tree Growth\nMana: 45 | Effect: grows trees on eligible terrain | Damage: none | Area: 5 x 5 tiles",
  "Regenerative Touch\nMana: 25 | Effect: grants +1 HP regeneration to one unit | Damage: none",
  "Meteor Storm\nMana: 60 | Effect: repeated area attacks | Damage: 8-20 per impact before armor | Area: varies, 2 x 9 to 9 x 2 tiles",
  "Nature's Voice\nMana: 40 | Effect: may permanently control one neutral creature | Damage: none",
  "Seer\nMana: 20 | Effect: reveals map and removes illusions | Damage: none | Area: 10-tile reveal",
  "Healing\nMana: 12 per pulse | Effect: heals one injured unit | Healing: up to 8 HP per pulse",
  "Insight\nMana: 20 | Effect: permanently grants one random missing body upgrade to the caster | Damage: none",
  "Personal Vision Quest\nMana: 25 | Buff: +4 sight, +2 movement, +6 attack damage, maximum detection | No healing",
  "Tame Bonca\nMana: 20 | Effect: permanently brings a neutral Bonca into the Herdmaster's clan | Range: 2 tiles"
 };
 for(unsigned race=0;race<4;++race)if(id>=first[race]&&id<first[race]+20)return info[id-first[race]];
 return 0;
}
static const char* ForcefieldText(U32 id){const char* hall=HallHeroResource(id);if(hall)return hall;const char* price=BuildingPriceText(id);if(price)return price;const char* research=ResearchCostText(id);if(research)return research;const char* art=WallArtworkResource(id);if(art)return art;const char* spell=SpellActionInfo(id);if(spell)return spell;switch(id){
 case 0x800002e6u:return "Elemental research completed.";
 case 0x800002e7u:return "Insight research completed.";
 // Worker research help: faction construction restrictions also apply here.
 case 0x800003ddu:case 0x800003deu:return "Researches Bio-Upgrades in a Laboratory.";
 case 0x800003dfu:return "Researches Bio-Upgrades, Jump Troops and Drones in a Laboratory.";
 case 0x800003e8u:case 0x800003e9u:return "Researches Bio-Upgrades in a Garage.";
 case 0x800003eau:return "Researches Bio-Upgrades, Barges, Drones and Colossus in a Garage. Truck construction is Engineer-only; landmines need no research.";
 case 0x800003f3u:case 0x800003f4u:return "Researches Bio-Upgrades in a Plant.";
 case 0x800003f5u:return "Researches Bio-Upgrades, Grenadiers and Drones in a Plant. Eaggra cannot construct vehicles or landmines.";
 case 0x800003feu:return "Shama'Li use Insight for body upgrades. They cannot build a Guild House or bridges.";
 case 0x80000400u:return "Shama'Li use Insight for body upgrades. Designers cannot research or construct bridges, barges or landmines.";
 case 0x800003ffu:return "War College is available from the start. Scouts, Warriors and their elite promotions need no research; elite unit-count requirements still apply.";
 case 0x80000407u:return "After Insight, a Guru researches Elemental at a Temple for 1500R. All five body upgrades are needed for transformation.";
 case 0x80000402u:return "Grand Master promotion needs no research. Train a Disciple at an Outpost; the required unit count still applies.";
 case 0x80000404u:return "Templar promotion needs no research. Train a Defender at an Outpost; the required unit count still applies.";
 case 0x80000187u:return "Herdmaster";
 // The four racial command labels are separate from the encyclopedia page.
 case 0x8000003fu:case 0x8000008au:case 0x800000d5u:case 0x80000120u:return "Tame Bonca";
 case 0x80000668u:return "[^p23]       Insight \001\001 A Guru must research Insight in a Temple for 1250 resources to unlock it for the clan. Other Shama'Li non-workers can then learn it for 100 resources. It costs 20 mana and permanently upgrades one random unupgraded body part of the caster. The caster survives. A fully upgraded caster gains nothing and spends no mana. \001\001 -MORE- \001\001Sh. Adv. Spells";
 case 0x80000669u:return "[^p23]       Tame Bonca \001\001 A Shama'Li Herdmaster can tame a neutral Bonca within 2 tiles. The spell costs 20 mana and permanently brings the Bonca into the Herdmaster's clan. \001\001 -END- \001\001Sh. Adv. Spells";
 case 0x80000023u:return "F<o>rcefield  70R";
 case 0x8000006eu:return "F<o>rcefield  60R";
 case 0x800000b9u:return "F<o>rcefield  45R";
 case 0x80000104u:return "F<o>rcefield  60R";
 case 0x80000549u:return "Forcefields block enemies. Their owner and allies can pass safely.";
 case 0x80000627u:return "[^p50]                        Solid Wall \001                        A Servant is needed to build a solid \001                        wall. These walls are used as barriers \001                        to keep things in or out, to surround \001                        towns, villages, and supply centers, \001                        or as obstacles for approaching  \001                        enemies. They are tough to demolish \001                        and immovable once placed. \001\001                        Forcefield \001                        Cost: 70 resources. \001                        Blocks enemies; owner and allies \001                        can pass safely. No crossing damage. \001 \001                        -MORE- \001 \001\001Walls - Tha' Roon";
 case 0x80000628u:return "[^p50]                        Solid Wall \001                        A Worker is needed to build a solid \001                        wall.  These walls are used as \001                        barriers to keep things in or out,  \001                        to surround towns, villages, and \001                        supply centers, or as obstacles for \001                        approaching enemies.  They are tough \001                        to demolish and immovable once \001                        placed. \001\001                        Forcefield \001                        Cost: 60 resources. \001                        Blocks enemies; owner and allies \001                        can pass safely. No crossing damage. \001 \001                        -MORE- \001                          \001\001Walls - Obblinox";
 case 0x80000629u:return "[^p50]                        Solid Wall \001                        A Scrub is needed to build a solid \001                        wall.  These walls are used as \001                        barriers to keep things in or out, \001                        to surround towns, villages, and \001                        supply centers, or as obstacles for \001                        approaching enemies.  They are tough \001                        to demolish and immovable once  \001                        placed. \001\001                        Forcefield \001                        Cost: 45 resources. \001                        Blocks enemies; owner and allies \001                        can pass safely. No crossing damage. \001 \001                        -MORE- \001   \001\001Walls - Eaggra";
 case 0x8000062au:return "[^p50]                        Solid Wall \001                        An Initiate is needed to build a \001                        solid wall.  These walls are used as \001                        barriers to keep things in or out, to \001                        surround towns, villages, and supply \001                        centers, or as obstacles for \001                        approaching enemies.  They are tough \001                        to demolish and immovable once  \001                        placed. \001\001                        Forcefield \001                        Cost: 60 resources. \001                        Blocks enemies; owner and allies \001                        can pass safely. No crossing damage. \001 \001                        -END- \001 \001\001Walls - Shama' Li";
 default:return 0;
}}
extern "C" __declspec(naked) void ForcefieldTextEntry(){__asm{
 pushfd
 pushad
 push eax
 call ForcefieldText
 add esp,4
 test eax,eax
 jz nativeText
 mov dword ptr [esp+28],eax
 popad
 popfd
 ret
 nativeText:
 popad
 popfd
 push ebx
 push edx
 mov edx,eax
 and edx,0x7fff0000
 push 0x410956
 ret
}}
