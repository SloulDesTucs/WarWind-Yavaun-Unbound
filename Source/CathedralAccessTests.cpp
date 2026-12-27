#include <windows.h>
#include <stdio.h>
#include <string.h>
typedef unsigned char U8;typedef unsigned short U16;typedef unsigned U32;
static U8*Thing(int id){return(U8*)(0x5044a0+id*124);}static U16&Word(U8*p,int n){return*(U16*)(p+n);}static U8*Unit(int id){return(U8*)(0x4ea7a0+Word(Thing(id),2)*120);}static bool Eligible(){return true;}
static int Native(U32 fn,int a=0,int d=0,int b=0,int c=0){int out;__asm{pushad
mov eax,a
mov edx,d
mov ebx,b
mov ecx,c
call fn
mov out,eax
popad}return out;}
#include "ConstructionAccess-Source.h"
static void Hook(U32 at,U32 fn,int len=5){memset((void*)at,0x90,len);*(U8*)at=0xe9;*(U32*)(at+1)=fn-at-5;}
static int checks;static void Check(bool b,const char*s){if(!b){printf("FAIL %s\n",s);ExitProcess(1);}checks++;}
static LONG CALLBACK Crash(EXCEPTION_POINTERS*p){printf("FAULT %08lx at %08lx\n",p->ExceptionRecord->ExceptionCode,p->ContextRecord->Eip);ExitProcess(4);return 0;}
int main(int argc,char**argv){AddVectoredExceptionHandler(1,Crash);if(argc!=2)return 2;if(VirtualAlloc((void*)0x400000,0x270000,MEM_RESERVE|MEM_COMMIT,PAGE_EXECUTE_READWRITE)!=(void*)0x400000)return 77;
FILE*f=fopen(argv[1],"rb");fseek(f,0,SEEK_END);int n=ftell(f);rewind(f);U8*b=new U8[n];fread(b,1,n,f);fclose(f);IMAGE_NT_HEADERS*nt=(IMAGE_NT_HEADERS*)(b+((IMAGE_DOS_HEADER*)b)->e_lfanew);IMAGE_SECTION_HEADER*ss=IMAGE_FIRST_SECTION(nt);for(int i=0;i<nt->FileHeader.NumberOfSections;i++)if(ss[i].PointerToRawData&&ss[i].PointerToRawData+ss[i].SizeOfRawData<=(unsigned)n)memcpy((void*)(0x400000+ss[i].VirtualAddress),b+ss[i].PointerToRawData,ss[i].SizeOfRawData);delete[]b;
Thing(1)[0]=22;Thing(1)[1]=2;Thing(1)[24]=1;Word(Thing(1),2)=1;Word(Unit(1),0)=1;
for(int p=1;p<=8;p++){U8*clan=(U8*)(0x5440f8+(p-1)*257);memset(clan,0,257);clan[42]=1;*(U32*)(clan+44)=10000;Word(clan,154)=1;clan[97]=1;}
*(int*)0x4b66e8=3;
Check((Native(0x44aacc,1,5,24)&0x800002)==0x800002,"original Cathedral requires research and Courthouse despite Tech Facility");
Hook(0x44aacc,(U32)ConstructionFacilityEntry,6);Hook(0x44ae20,(U32)ConstructionFacilityPostEntry);Hook(0x44ae3e,(U32)ConstructionFacilityPostEntry);
for(int p=1;p<=8;p++){U8*clan=(U8*)(0x5440f8+(p-1)*257);for(int courthouse=0;courthouse<=1;courthouse++){clan[60]=courthouse;for(int research=0;research<=1;research++){*(U32*)(clan+144)=research;
Check(Native(0x44aacc,p,5,24)==0,"Engineer and completed Tech Facility allow Cathedral without other prerequisites");
clan[97]=0;Check((Native(0x44aacc,p,5,24)&0x100)!=0,"Tech Facility still required");clan[97]=1;
Check((Native(0x44aacc,p,5,23)&0x10000)!=0,"ordinary Obblinox worker cannot build Cathedral");
*(U32*)(clan+44)=0;Check((Native(0x44aacc,p,5,24)&1)!=0,"normal resource price still required");*(U32*)(clan+44)=10000;
}}}
printf("PASS %d mapped native Cathedral eligibility checks\n",checks);
}