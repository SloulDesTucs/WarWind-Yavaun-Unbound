#include <windows.h>
#include <stdio.h>
#include <string.h>
#include "VehicleGather-Source.cpp"
static int checks,printedResource;static char printed[64];
static void Check(bool yes,const char*m){++checks;if(!yes){printf("FAIL %s\n",m);ExitProcess(1);}}
static void Jump(U32 a,U32 b){*(U8*)a=0xe9;*(U32*)(a+1)=b-a-5;}
static void RecordPrint(const char*s){strncpy(printed,s,63);printed[63]=0;}
static void RecordResource(int resource){printedResource=resource;}
__declspec(naked) static void TextEntry(){__asm{pushad
 push eax
 call RecordPrint
 add esp,4
 popad
 ret
}}
__declspec(naked) static void ResourceEntry(){__asm{pushad
 push eax
 call RecordResource
 add esp,4
 popad
 ret
}}
static void World(int type){memset((void*)0x5044a0,0,2048*124);memset((void*)0x4ea7a0,0,255*120);memset((void*)0x4e9800,0,100*40);U8*t=Thing(1);t[0]=type;t[1]=2;Word(t,2)=1;Word(Unit(1),0)=1;U8*d=(U8*)(0x4b3c38+type*32);Unit(1)[27]=d[16];Unit(1)[30]=d[14];*(U16*)0x4b274c=1;*(U32*)0x65205c=1;printedResource=0;printed[0]=0;}
static void Probe(int address){Native(address,0x800003c2);}
int main(){SetErrorMode(0x8003);if(VirtualAlloc((void*)0x400000,0x270000,0x3000,PAGE_EXECUTE_READWRITE)!=(void*)0x400000)return 77;FILE*f=fopen("work/shared-native-image.bin","rb");if(!f)return 1;fread((void*)0x400000,1,0x260000,f);fclose(f);Jump(0x43fe50,(U32)TextEntry);Jump(0x43fddc,(U32)ResourceEntry);char text[48],expected[48];
 for(int type=0;type<=70;++type){World(type);U8*d=(U8*)(0x4b3c38+type*32);for(int ranged=0;ranged<2;++ranged){U8*r=d+(ranged?7:4);if(!r[0]&&!r[1]&&!r[2])strcpy(expected,"0");else sprintf(expected,"%d-%d",r[0]+1+r[2],r[1]+r[2]);if(ranged){int range=(r[0]||r[1]||r[2])?d[Thing(1)[1]==2?13:16]:0;char suffix[16];sprintf(suffix," (%d)",range);strcat(expected,suffix);}Check(PreciseStatValue(1,ranged,text)&&strcmp(text,expected)==0,"all native unit ordinary damage ranges");}sprintf(expected,"%d",d[16]);Check(PreciseStatValue(1,2,text)&&strcmp(text,expected)==0,"all native unit armor values");Check(PreciseStatValue(1,3,text)&&strlen(text)<24,"all stealth names and levels fit short field");}
 for(int type=0;type<6;++type){World(50);Thing(1)[0]=type;Thing(1)[1]=3;Word(Truck(1),0)=1;U8*d=(U8*)(0x4b4804+type*28);for(int ranged=0;ranged<2;++ranged){U8*r=d+(ranged?20:17);if(!r[0]&&!r[1]&&!r[2])strcpy(expected,"0");else sprintf(expected,"%d-%d",r[0]+1+r[2],r[1]+r[2]);if(ranged){int range=(r[0]||r[1]||r[2])?d[Thing(1)[1]==2?13:16]:0;char suffix[16];sprintf(suffix," (%d)",range);strcat(expected,suffix);}Check(PreciseStatValue(1,ranged,text)&&strcmp(text,expected)==0,"vehicle damage definitions use their own layout");}sprintf(expected,"%d",d[27]);Check(PreciseStatValue(1,2,text)&&strcmp(text,expected)==0,"vehicle armor is numeric");Check(!PreciseStatValue(1,3,text),"vehicles do not invent a stealth field");}
 World(50);Check(PreciseStatValue(1,0,text),"Shaman melee value available");strcpy(expected,text);Unit(1)[26]=1;U8*d=(U8*)(0x4b3c38+50*32);sprintf(expected,"%d-%d",d[4]+1+d[6]+5,d[5]+d[6]+5);Check(PreciseStatValue(1,0,text)&&strcmp(text,expected)==0,"Strength adds its live bonus");
 Word(Unit(1),22)=2;Thing(2)[0]=9;sprintf(expected,"%d-%d",d[7]+1+d[9]+12,d[8]+d[9]+12);{char suffix[16];sprintf(suffix," (%d)",d[13]);strcat(expected,suffix);}Check(PreciseStatValue(1,1,text)&&strcmp(text,expected)==0,"held weapon bonus included once with Strength");Thing(2)[0]=6;Unit(1)[27]=5;Check(PreciseStatValue(1,2,text)&&strcmp(text,"7")==0,"live armor and carried armor exceed vanilla category cap");
 World(50);Thing(1)[27]=2;sprintf(expected,"%d-%d",d[4]+1+d[6]+10,d[5]+d[6]+10);Check(PreciseStatValue(1,0,text)&&strcmp(text,expected)==0,"live combat status reflected without random draws");
 World(50);Thing(1)[27]=6;Check(PreciseStatValue(1,1,text),"PVQ ranged value available");{char suffix[16];sprintf(suffix," (%d)",d[13]>1?d[13]+4:d[13]);Check(strstr(text,suffix)!=0,"PVQ adds four to eligible attack range");}
 World(50);Unit(1)[29]=9;PreciseHitpointsDraw("HitPoints: 55");Check(!strcmp(printed,"HitPoints: 55"),"classic HP wrapper retains hitpoints without duplicate speed");
 World(50);Probe((int)PreciseMeleeEntry);Check(printed[0]&&printedResource==0,"native melee draw wrapper prints numeric text");Probe((int)PreciseRangedEntry);Check(printed[0]&&printedResource==0,"native ranged draw wrapper prints numeric text");Probe((int)PreciseArmorEntry);Check(strcmp(printed,"Speed: 0")==0,"native armor wrapper places speed below compact armor");Probe((int)PreciseStealthEntry);Check(strcmp(printed,"Normal (0)")==0,"native stealth wrapper retains name plus level");
 *(U32*)0x65205c=0;printed[0]=0;Probe((int)PreciseMeleeEntry);Check(printedResource==0x800003c2&&!printed[0],"disabled option follows original resource text route");
 *(U32*)0x65205c=1;*(U16*)0x4b274c=0x801;printedResource=0;Probe((int)PreciseMeleeEntry);Check(printedResource==0x800003c2,"non-unit selection falls back safely");Check(!PreciseStatValue(2048,0,text)&&!PreciseStatValue(1,4,text),"bounds enforced");
 printf("PASS %d precise unit/vehicle stats, live bonuses, native text-wrapper and vanilla fallback checks.\n",checks);return 0;}
