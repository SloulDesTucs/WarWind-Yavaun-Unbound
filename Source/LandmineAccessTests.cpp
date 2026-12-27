#include <windows.h>
#include <cstdio>
#include <cstring>
typedef unsigned char U8;typedef unsigned short U16;typedef unsigned U32;
static U8*Thing(int id){return(U8*)(0x5044a0+id*124);}static U16&Word(U8*p,int n){return*(U16*)(p+n);}static U8*Unit(int id){return(U8*)(0x4ea7a0+Word(Thing(id),2)*120);}static U32 Flags(U8*p){return*(U32*)(p+16);}
static unsigned randomValue,visuals;
static int Native(U32 fn,int a=0,int d=0,int b=0,int c=0){if(fn==0x42b344)return 0;if(fn==0x49a7cc)return randomValue;if(fn==0x47c264){++visuals;return 0;}int out;__asm{pushad
mov eax,a
mov edx,d
mov ebx,b
mov ecx,c
call fn
mov out,eax
popad}return out;}

struct Point{short x,y;};static bool Eligible(){return true;}static const char*WallArtworkResource(U32){return 0;}
static const char* HallHeroResource(U32){return 0;}
static bool InsightResearched(int){return false;}
#include "Forcefield-Source.h"
static int checks;static void Check(bool ok,const char*n){++checks;if(!ok){printf("FAIL %s\n",n);ExitProcess(1);}}
static LONG CALLBACK Crash(EXCEPTION_POINTERS*p){printf("Fault %08lx at %08lx\n",p->ExceptionRecord->ExceptionCode,p->ContextRecord->Eip);ExitProcess(4);}
int main(int argc,char**argv){AddVectoredExceptionHandler(1,Crash);if(VirtualAlloc((void*)0x400000,0x270000,MEM_COMMIT|MEM_RESERVE,PAGE_EXECUTE_READWRITE)!=(void*)0x400000)return 77;
 FILE*f=fopen(argv[1],"rb");if(!f)return 3;fseek(f,0,SEEK_END);int size=ftell(f);rewind(f);U8*file=new U8[size];fread(file,1,size,f);fclose(f);auto*nt=(IMAGE_NT_HEADERS*)(file+((IMAGE_DOS_HEADER*)file)->e_lfanew);auto*sections=IMAGE_FIRST_SECTION(nt);for(int i=0;i<nt->FileHeader.NumberOfSections;++i)if(sections[i].PointerToRawData&&sections[i].PointerToRawData+sections[i].SizeOfRawData<=(unsigned)size)memcpy((void*)(0x400000+sections[i].VirtualAddress),file+sections[i].PointerToRawData,sections[i].SizeOfRawData);delete[]file;


 for(int owner=1;owner<=8;++owner)for(int race=0;race<4;++race)for(int type=12;type<=70;++type){
  *(U8*)(0x544122+(owner-1)*257)=race;Thing(1)[1]=2;Thing(1)[0]=(U8)type;Thing(1)[24]=(U8)owner;Word(Thing(1),2)=1;Word(Unit(1),0)=1;Word(Unit(1),16)=40;
  bool allowed=race==1&&type==24;
  Check(ConstructionActorAllowed(1,74)==allowed,"native landmine task actor policy");
  Check(ConstructionActorAllowed(1,0x1004)==allowed,"legacy menu identifier actor policy");
  Check((RestrictedBuildAvailability(owner,6,type)!=0x10000)==allowed,"landmine menu race and specialist policy");
  Check((ForcefieldRejectConstruction(1,5,0)==0)==allowed,"direct category5/type0 landmine creation policy");
  if(!allowed){Unit(1)[21]=74;Word(Unit(1),2)=99;*(U32*)(0x544124+(owner-1)*257)=9999;
   Check(ConstructionRejectTask(1)==1,"forbidden queued AI task rejected");
   Check(*(U32*)(0x544124+(owner-1)*257)==9999&&Word(Unit(1),2)==0,"rejection preserves bank and clears task target");}
 }
 printf("PASS %d landmine access and rejection checks\n",checks);return 0;}
