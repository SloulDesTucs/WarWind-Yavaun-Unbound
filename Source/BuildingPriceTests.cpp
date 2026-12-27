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

#include "BuildingPrice-Source.h"
static int checks;static void Check(bool ok,const char*n){++checks;if(!ok){printf("FAIL %s\n",n);ExitProcess(1);}}
static LONG CALLBACK Crash(EXCEPTION_POINTERS*p){printf("Fault %08lx at %08lx\n",p->ExceptionRecord->ExceptionCode,p->ContextRecord->Eip);ExitProcess(4);}
int main(int argc,char**argv){AddVectoredExceptionHandler(1,Crash);if(VirtualAlloc((void*)0x400000,0x270000,MEM_COMMIT|MEM_RESERVE,PAGE_EXECUTE_READWRITE)!=(void*)0x400000)return 77;
 FILE*f=fopen(argv[1],"rb");if(!f)return 3;fseek(f,0,SEEK_END);int size=ftell(f);rewind(f);U8*file=new U8[size];fread(file,1,size,f);fclose(f);auto*nt=(IMAGE_NT_HEADERS*)(file+((IMAGE_DOS_HEADER*)file)->e_lfanew);auto*sections=IMAGE_FIRST_SECTION(nt);for(int i=0;i<nt->FileHeader.NumberOfSections;++i)if(sections[i].PointerToRawData&&sections[i].PointerToRawData+sections[i].SizeOfRawData<=(unsigned)size)memcpy((void*)(0x400000+sections[i].VirtualAddress),file+sections[i].PointerToRawData,sections[i].SizeOfRawData);delete[]file;


 const unsigned original[24]={3000,1750,650,2000,1750,2000,2500,1500,600,2000,1750,3000,2250,1250,550,2000,1500,2250,2750,1500,600,2000,1750,2250};
 *(U32*)0x4b66ec=1;*(U32*)0x4b66e8=0;Thing(1)[1]=2;Thing(1)[24]=1;Word(Thing(1),2)=1;
 for(int id=0;id<24;++id){unsigned old=*(U16*)(0x4b5e4c+id*24+14);Check(old==original[id],"original definition price verified");if(id%6>=3)*(U16*)(0x4b5e4c+id*24+14)=old-500;}
 for(int id=0;id<24;++id){int race=id/6,role=id%6;unsigned price=*(U16*)(0x4b5e4c+id*24+14);Check(price==original[id]-(role>=3?500:0),"only selected building roles reduced by exactly 500");if(role<3)continue;
 U32 key=0x80000000u+27+race*75+role;const char*text=BuildingPriceText(key);char tail[20];sprintf(tail,"  %uR",price);Check(text&&strstr(text,tail),"tooltip matches changed live building price");
 memset((void*)0x5440f8,0,257);*(U8*)0x544122=race;*(U16*)(0x5440f8+154)=1;Thing(1)[0]=12+race*10;*(U32*)(0x5440f8+52)=5000;
 *(U32*)0x544124=price-1;Check(Native(0x44aacc,1,role,13+race*10)&1,"native affordability rejects one resource below new price");
 *(U32*)0x544124=price;Check(!(Native(0x44aacc,1,role,13+race*10)&1),"native affordability accepts exact new price");
 }Check(!BuildingPriceText(0x8000001b),"other building labels unchanged");printf("PASS %d building prices, native affordability and tooltip checks\n",checks);return 0;}

