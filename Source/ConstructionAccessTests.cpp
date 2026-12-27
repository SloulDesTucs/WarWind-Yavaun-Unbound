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

 const int actions[]={0x1004,0x4b,0x49,0x46,0x47,0x48};
 for(int owner=1;owner<=8;++owner)for(int race=0;race<4;++race){*(U8*)(0x544122+(owner-1)*257)=race;
 Thing(1)[1]=2;Thing(1)[24]=owner;Word(Thing(1),2)=1;Word(Unit(1),0)=1;Word(Unit(1),16)=40;
 for(int n=0;n<6;++n){bool expected=n==0?race!=3:n<3?(race==1||race==2):n<5?race==1:race==0;
 Check(ConstructionAllowed(owner,actions[n])==expected,"six racial restrictions across all player slots");
 if(n==0){Check(ConstructionFacilityAvailability(owner,4)==(race==3),"Tech Facility menu policy");if(race==3)Check(Native((U32)ConstructionFacilityEntry,owner,4,43)==0x10000,"Tech Facility hidden through native menu ABI");}
 else{int menu=n==1?7:n==2?14:n==3?11:n==4?12:13;
 Check((RestrictedBuildAvailability(owner,menu,43)==0x10000)==!expected,"wall bridge and transport menu restrictions");}
 if(!expected){Unit(1)[21]=n==0?15:actions[n];Word(Unit(1),2)=123;*(U32*)(0x544124+(owner-1)*257)=9999;*(int*)0x4b3ae4=0;
 Check(Native((U32)ConstructionTaskEntry,(int)Thing(1),1,(int)Unit(1))==1,"forbidden native task is consumed");Check(*(U32*)(0x544124+(owner-1)*257)==9999&&*(int*)0x4b3ae4==0&&Word(Unit(1),2)==0,"rejected task neither charges nor starts construction");}
 }
 Check(ConstructionAllowed(owner,67)&&ConstructionAllowed(owner,68)&&ConstructionAllowed(owner,69),"spell actions remain unchanged");
 Check(ConstructionFacilityAvailability(owner,3)==1&&ConstructionFacilityPost(0x10107)==0x10001,"War College clears prerequisite bits but preserves builder and affordability checks");Check(!ConstructionFacilityAvailability(owner,5)&&ConstructionFacilityPost(0x10107)==0x10107,"other building menu options untouched");
 Unit(1)[21]=1;Check(ConstructionRejectTask(1)==0,"ordinary building task is permitted for every race");
 Check(ConstructionAllowed(owner,0x4d)==(race==1||race==2)&&ConstructionAllowed(owner,0x4e)==(race==1||race==2),"both road construction tasks restricted to Eaggra and Obblinox");
 if(race==0){Thing(1)[0]=14;*(U32*)(0x544124+(owner-1)*257)=9999;Check(ForcefieldAvailability(owner,14)==0,"Tha Roon forcefield construction remains available");}
 if(race==3){Check(ForcefieldRejectConstruction(1,5,1)==1,"solid wall direct construction rejected");Check(ForcefieldRejectConstruction(1,4,0)==1,"bridge direct construction rejected");Check(ForcefieldRejectConstruction(1,8,0)==0&&ForcefieldRejectConstruction(1,8,1)==0,"drone construction not mistaken for bridge");}
 }
 printf("PASS %d construction restrictions and native ABI checks\n",checks);return 0;}


