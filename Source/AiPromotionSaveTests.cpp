#include <windows.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "VehicleGather-Source.cpp"
static int checks;
static void Check(bool v,const char*m){++checks;if(!v){printf("FAIL %s\n",m);ExitProcess(1);}}
static LONG WINAPI Crash(EXCEPTION_POINTERS*p){printf("CRASH %08lx address=%08lx checks=%d\n",p->ContextRecord->Eip,(unsigned long)p->ExceptionRecord->ExceptionInformation[1],checks);ExitProcess(1);return 0;}
static Point allocatedPoint;
static U32 actionActor,actionCode,actionTarget,actionTile,actionCalls;
extern "C" __declspec(naked) void AllocatePointFixture(){__asm{lea eax,allocatedPoint
 ret}}
extern "C" __declspec(naked) void ActionFixture(){__asm{
 mov actionActor,edx
 mov actionCode,ebx
 mov actionTarget,ecx
 mov eax,[esp+4]
 mov actionTile,eax
 inc actionCalls
 ret 4
}}
static void Jump(U32 at,U32 target){*(U8*)at=0xe9;*(U32*)(at+1)=target-at-5;}
static void Call(U32 at,U32 target){*(U8*)at=0xe8;*(U32*)(at+1)=target-at-5;}
static void Image(const char*name){FILE*f=fopen(name,"rb");Check(f!=0,"native executable readable");fseek(f,0,SEEK_END);int n=ftell(f);rewind(f);U8*raw=(U8*)malloc(n);Check(fread(raw,1,n,f)==(U32)n,"native executable loaded");fclose(f);IMAGE_NT_HEADERS32*pe=(IMAGE_NT_HEADERS32*)(raw+*(U32*)(raw+60));Check(pe->OptionalHeader.ImageBase==0x400000,"expected native address layout");memcpy((void*)0x400000,raw,pe->OptionalHeader.SizeOfHeaders);IMAGE_SECTION_HEADER*s=IMAGE_FIRST_SECTION(pe);for(int i=0;i<pe->FileHeader.NumberOfSections;++i)if(s[i].PointerToRawData)memcpy((void*)(0x400000+s[i].VirtualAddress),raw+s[i].PointerToRawData,s[i].SizeOfRawData);free(raw);}
static void Save(const char*name){FILE*f=fopen(name,"rb");Check(f!=0,"ending save readable");fseek(f,0,SEEK_END);int n=ftell(f);rewind(f);U8*b=(U8*)malloc(n);Check(fread(b,1,n,f)==(U32)n,"ending save loaded read-only");fclose(f);U32 off=10;for(int k=0;k<=13;++k){U32 w=*(U32*)(b+off),count=*(U32*)(b+off+4);off+=8;Check(off+w*count<=(U32)n,"save block bounds");void*d=k==3?(void*)0x4f1f28:k==4?(void*)0x5044a0:k==5?(void*)0x4ea7a0:k==6?(void*)0x503f28:k==7?(void*)0x4e9800:k==13?(void*)0x5440f8:0;if(d)memcpy(d,b+off,w*count);off+=w*count;}free(b);}
int main(int argc,char**argv){if(argc!=3)return 2;AddVectoredExceptionHandler(1,Crash);if(VirtualAlloc((void*)0x400000,0x270000,0x3000,PAGE_EXECUTE_READWRITE)!=(void*)0x400000)return 77;Image(argv[1]);Save(argv[2]);goalEnabled=true;goalPlayers=255;goalMode=0;lastStandEnabled=false;*(U32*)0x4b66ec=1;*(U32*)0x612550=1;*(U8*)0x4b342c=1;
 Check(AiPlayer(2)&&*(U8*)(0x544122+257)==3,"actual P2 is eligible computer Shama clan");Check(*(U32*)0x4b79a0==4,"unmodified native metadata still asks for Guild House");U32 bank=*(U32*)(0x544124+257);
 int old=Native(0x474888,2,9,4),fixed=Native((U32)AiPromotionFacilityEntry,2,9,4);printf("Original selector=%d; corrected selector=%d type=%d task=%d bank=%u\n",old,fixed,fixed?Thing(fixed)[0]:0,fixed?Unit(fixed)[21]:0,bank);
 Check(old==0,"actual saved Shama clan reproduces missing-facility selection failure");Check(fixed>0&&fixed<2048&&Thing(fixed)[0]==50&&Thing(fixed)[24]==2,"actual native selector can choose a saved Shaman through Temple routing");Check(*(U32*)(0x544124+257)==bank&&*(U32*)0x4b79a0==4,"selection does not charge money or alter global facility metadata");

 Jump(0x41056c,(U32)AllocatePointFixture);
 int temple=0;for(int id=1;id<2048;++id)if(AiBuilding(id)&&Thing(id)[24]==2&&Thing(id)[0]==23)temple=id;
 Check(temple!=0,"actual end-save Temple exists for native destination lookup");
 Check(Native(0x474a58,2,4)==0,"original native destination lookup reproduces missing Guild House");
 int destination=Native((U32)AiPromotionSiteEntry,2,4);
 Check(destination==(int)&allocatedPoint&&allocatedPoint.x==Pos(temple).x&&allocatedPoint.y==Pos(temple).y,"routed native destination lookup returns actual saved Temple coordinates");
 Call(0x475527,(U32)AiPromotionFacilityEntry);Call(0x475597,(U32)AiPromotionSiteEntry);Jump(0x48a684,(U32)ActionFixture);
 Native(0x474cb4,2,17);
 Check(actionCalls==1&&actionActor==(U32)fixed&&actionCode==129&&actionTarget==0,"full native elite-caster queue reaches actual action129 with selected Shaman");
 Point requested={(short)(actionTile%192),(short)(actionTile/192)};
 printf("Full queue actor=%u action=%u destination=(%d,%d), Temple origin=(%d,%d)\n",actionActor,actionCode,requested.x,requested.y,Pos(temple).x,Pos(temple).y);
 Check(requested.x==Pos(temple).x+1&&requested.y==Pos(temple).y+1,"full queue requests Temple interior rather than invalid or top-left coordinates");
 Check(*(U16*)(0x587b54+2*0x7628+17*11)==fixed,"full native queue records exact selected promotion actor");
 Check(*(U32*)(0x544124+257)==bank&&*(U32*)0x4b79a0==4,"destination and queue setup do not mint credits or mutate facility metadata");
 goalEnabled=false;Check(Native((U32)AiPromotionSiteEntry,2,4)==0,"campaign/unsupported destination retains original facility requirement");Check(Native((U32)AiPromotionFacilityEntry,2,9,4)==0,"campaign/unsupported context retains original facility requirement");goalEnabled=true;*(U8*)0x4b342c=2;Check(Native((U32)AiPromotionSiteEntry,2,4)==0,"local human destination remains native");Check(Native((U32)AiPromotionFacilityEntry,2,9,4)==0,"local human remains outside computer facility routing");
 printf("PASS %d actual-save native promotion selector/destination/queue checks. Only4-byteallocator and action boundary are substituted; no paid training or live game was run.\n",checks);return 0;}
