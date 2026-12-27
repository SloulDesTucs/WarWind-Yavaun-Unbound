#include <windows.h>
#include <cstdio>
#include <cstring>
#include <initializer_list>
#include "VehicleGather-Source.cpp"
struct Sprite{U32 resource,frame;};static Sprite sprites[40];static int count,checks;
static void Record(U32 r,U32 f){if(count<40)sprites[count++]={r,f};}
__declspec(naked) static void Draw(){__asm{pushad
 push edx
 push eax
 call Record
 add esp,8
 popad
 ret 4}}
__declspec(naked) static void NoOp(){__asm{ret}}
__declspec(naked) static void Zero(){__asm{xor eax,eax
 ret}}
__declspec(naked) static void NoRectangle(){__asm{ret 24}}
static void Check(bool b,const char*s){++checks;if(!b){printf("FAIL %s\n",s);ExitProcess(1);}}
static void Jump(U32 a,U32 b){*(U8*)a=0xe9;*(U32*)(a+1)=b-a-5;}
static void Call(U32 a,U32 b){*(U8*)a=0xe8;*(U32*)(a+1)=b-a-5;}
static LONG CALLBACK Crash(EXCEPTION_POINTERS*p){printf("Fault %lx at %lx after %d checks\n",p->ExceptionRecord->ExceptionCode,p->ContextRecord->Eip,checks);fflush(stdout);ExitProcess(3);}
static void Card(int type){memset(Thing(1),0,124);memset((void*)0x4ea7a0,0,255*120);Thing(1)[0]=type;Thing(1)[1]=2;Thing(1)[24]=1;Word(Thing(1),2)=1;Word(Unit(1),0)=1;Word(Unit(1),16)=40;Unit(1)[18]=20;Unit(1)[35]=31;Unit(1)[39]=31;count=0;U8*t=Thing(1),*u=Unit(1),*item=Thing(0);U32 fn=0x46a674;__asm{pushad
 push item
 xor eax,eax
 mov edx,t
 mov ebx,u
 mov ecx,item
 call fn
 popad}}
static U32 cachedFrames[15],cacheRecord[4],seenFrame,seenHeader;
__declspec(naked) static void Cache(){__asm{lea eax,cacheRecord
 ret}}
__declspec(naked) static void GetArt(){__asm{lea eax,HallHeroArt
 ret}}
__declspec(naked) static void RenderReached(){__asm{mov seenFrame,edi
 mov seenHeader,eax
 push 0x413704
 ret}}
static void RenderFrame(int frame){U32 fn=0x4135e4;__asm{pushad
 mov eax,0x800400f0
 mov edx,frame
 call fn
 popad}}
int main(){AddVectoredExceptionHandler(1,Crash);SetErrorMode(0x8003);if(VirtualAlloc((void*)0x400000,0x270000,0x3000,PAGE_EXECUTE_READWRITE)!=(void*)0x400000)return 77;FILE*f=fopen("work/shared-native-image.bin","rb");if(!f)return 2;fread((void*)0x400000,1,0x260000,f);fclose(f);
 Jump(0x413a7c,(U32)Draw);Jump(0x413a98,(U32)Draw);for(int a: {0x43fcfc,0x43fd2c,0x43fd80,0x43fddc,0x43fe50})Jump(a,(U32)NoOp);Jump(0x4299d8,(U32)Zero);Jump(0x414888,(U32)NoRectangle);
 Card(58);Check(count==11&&sprites[0].resource==0x80040003&&sprites[0].frame==0,"reproduces native hero role selecting full briefing background");
 Call(0x46a6d2,(U32)HallPortraitEntry);
 for(int race=0;race<4;++race){Card(12+race*10+9);Check(count==11,"ordinary mage still uses native card and five upgrade/spell icons");Sprite baseline[40];memcpy(baseline,sprites,sizeof(baseline));
  for(int type=52;type<=63;++type)if(type!=60&&CarryHeroRace(type)==race){Card(type);Check(count==11&&sprites[0].resource==0x800400f0&&sprites[0].frame==(U32)(type-52),"racial hero uses own medallion portrait instead of frame zero");for(int n=1;n<count;++n)Check(sprites[n].resource==baseline[n].resource&&sprites[n].frame==baseline[n].frame,"hero upgrades and learned spells use own race's icon row");}
 }
 const U8*art=(const U8*)HallHeroResource(0x800400f0);Check(art&&*(U16*)(art+24)==15,"virtual native resource contains all hero portraits");for(int n=0;n<15;++n){const U8*frame=art+*(U32*)(art+8)+*(U32*)(art+28+n*4);U32 w=Word((U8*)frame,14),h=Word((U8*)frame,12);Check(*(U32*)(frame+4)==2&&*(U32*)frame==16+w*h&&w>20&&w<65&&h>20&&h<65,"native portrait frame layout and dimensions valid");}
 // Execute the real cache-miss renderer through its archive metadata read.
 // The original archive has no entry F0; the old path dereferenced garbage.
 cacheRecord[1]=(U32)cachedFrames;Jump(0x413538,(U32)Cache);Jump(0x41094c,(U32)GetArt);Jump(0x413680,(U32)RenderReached);
 Call(0x41365e,(U32)HallRawResourceEntry);memset((void*)0x413663,0x90,5);
 *(U32*)0x4c2a54=0x660000; // deliberately invalid archive offset table
 for(int n=0;n<15;++n){seenFrame=0;RenderFrame(n);Check(seenFrame==(U32)(art+*(U32*)(art+8)+*(U32*)(art+28+n*4)),"real native sprite renderer reaches every hero frame without invalid archive access");Check(seenHeader==(U32)art,"native renderer metadata reads the virtual header");}
 printf("PASS %d native Hall rendering, hero portrait, race ability and resource checks.\n",checks);return 0;}

