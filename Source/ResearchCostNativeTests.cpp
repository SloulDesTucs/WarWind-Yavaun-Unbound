#include <windows.h>
#include <cstdio>
#include <cstring>
typedef unsigned char U8;typedef unsigned short U16;typedef unsigned U32;
static U8*Thing(int id){return(U8*)(0x5044a0+id*124);}static U16&Word(U8*p,int n){return*(U16*)(p+n);}static U8*Unit(int id){return(U8*)(0x4ea7a0+Word(Thing(id),2)*120);}static U32 Flags(U8*p){return*(U32*)(p+16);}
static unsigned randomValue,visuals;
static int Native(U32 fn,int a=0,int d=0,int b=0,int c=0){if(fn==0x49a7cc)return randomValue;if(fn==0x47c264){++visuals;return 0;}int out;__asm{pushad
mov eax,a
mov edx,d
mov ebx,b
mov ecx,c
call fn
mov out,eax
popad}return out;}

#include "ResearchCost-Source.h"
static int checks;static void Check(bool ok,const char*n){++checks;if(!ok){printf("FAIL %s\n",n);ExitProcess(1);}}
static LONG CALLBACK Crash(EXCEPTION_POINTERS*p){printf("Fault %08lx at %08lx\n",p->ExceptionRecord->ExceptionCode,p->ContextRecord->Eip);ExitProcess(4);}
int main(int argc,char**argv){AddVectoredExceptionHandler(1,Crash);if(VirtualAlloc((void*)0x400000,0x270000,MEM_COMMIT|MEM_RESERVE,PAGE_EXECUTE_READWRITE)!=(void*)0x400000)return 77;
 FILE*f=fopen(argv[1],"rb");if(!f)return 3;fseek(f,0,SEEK_END);int size=ftell(f);rewind(f);U8*file=new U8[size];fread(file,1,size,f);fclose(f);auto*nt=(IMAGE_NT_HEADERS*)(file+((IMAGE_DOS_HEADER*)file)->e_lfanew);auto*sections=IMAGE_FIRST_SECTION(nt);for(int i=0;i<nt->FileHeader.NumberOfSections;++i)if(sections[i].PointerToRawData&&sections[i].PointerToRawData+sections[i].SizeOfRawData<=(unsigned)size)memcpy((void*)(0x400000+sections[i].VirtualAddress),file+sections[i].PointerToRawData,sections[i].SizeOfRawData);delete[]file;

 // Use the real building-definition lookup, with its tile search isolated.
 *(U8*)0x423e58=0xb8;*(U32*)0x423e59=200;*(U8*)0x423e5d=0xc3;
 *(U8*)0x44c208=0x31;*(U8*)0x44c209=0xc0;*(U8*)0x44c20a=0xc3;
 *(U16*)0x4b2640=1;*(U8*)0x4b342c=1;Thing(1)[1]=2;Thing(1)[24]=1;Word(Thing(1),2)=1;
 Thing(200)[1]=1;Word(Thing(200),2)=1;*(U16*)(0x503f2a+7)=100;
 for(int type=0;type<24;++type){int role=*(U8*)(0x4b5e4c+24*type);if(role<3||role>5)continue;
 Thing(200)[0]=type;Check(Native(0x44ae44,0,0)==type+1,"real native lookup returns definition, not Thing 200");
 for(int race=0;race<4;++race){Thing(1)[0]=12+race*10;
 unsigned actual=(*(U32*)(0x4b61aa+(role-3)*10+race*2))>>16;
 char want[48];sprintf(want,"Conduct research  %uR",actual);
 Check(!strcmp(ResearchCostText(0x80000010+race*75),want),"tooltip matches native debit lookup using original game prices");
 printf("definition %d / race %d: %uR\n",type,race,actual);
 }}printf("PASS %d native building lookup and real research-price checks\n",checks);return 0;}
