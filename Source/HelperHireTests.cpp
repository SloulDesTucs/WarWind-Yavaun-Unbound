#include <windows.h>
#include <stdio.h>
#include <string.h>
#include <vector>
typedef unsigned char U8;typedef unsigned short U16;typedef unsigned U32;
static U8*Thing(int id){return(U8*)(0x5044a0+id*124);}static U16&Word(U8*p,int n){return*(U16*)(p+n);}static U8*Unit(int id){return(U8*)(0x4ea7a0+Word(Thing(id),2)*120);}
static int Native(U32 fn,int a=0,int d=0,int b=0,int c=0){int out;__asm{pushad
 mov eax,a
 mov edx,d
 mov ebx,b
 mov ecx,c
 call fn
 mov out,eax
 popad}return out;}
static bool HeroRejectedBy(int,int){return false;}
#include "MultiplayerHeroes-Source.h"
static int checks;static void Check(bool ok,const char*n){++checks;if(!ok){printf("FAIL %s\n",n);ExitProcess(1);}}
static void LoadEnd(const char*path){FILE*f=fopen(path,"rb");Check(f!=0,"ending save available");char sig[10];Check(fread(sig,1,10,f)==10,"read save header");for(int block=0;block<=13;++block){U32 w,n;Check(fread(&w,4,1,f)==1&&fread(&n,4,1,f)==1&&w&&n&&w<=64000000/n,"read valid block header");size_t size=w*n;std::vector<U8> data(size);Check(fread(data.data(),1,size,f)==size,"read complete save block");if(block==4){Check(size==2048*124,"Thing record length");memcpy((void*)0x5044a0,data.data(),size);}if(block==5){Check(size==255*120,"Unit extension record length");memcpy((void*)0x4ea7a0,data.data(),size);}if(block==13){Check(size>=8*257,"clan record length");memcpy((void*)0x5440f8,data.data(),8*257);}}fclose(f);}
static void Setup(int owner,int population,int type=59){memset((void*)0x5044a0,0,2048*124);memset((void*)0x4ea7a0,0,255*120);memset((void*)0x5440f8,0,8*257);Thing(1)[0]=type;Thing(1)[1]=2;Thing(1)[24]=owner;Word(Thing(1),2)=1;Word(Unit(1),0)=1;Word(Unit(1),16)=70;Thing(2)[0]=50;Thing(2)[1]=2;Thing(2)[24]=owner;Word(Thing(2),2)=2;Word(Unit(2),0)=2;Word(Unit(2),16)=55;U8*c=(U8*)(0x5440f8+(owner-1)*257);c[42]=3;Word(c,152)=population;*(U32*)(c+44)=10000;}
static LONG CALLBACK Crash(EXCEPTION_POINTERS*p){printf("Fault %08lx at %08lx\n",p->ExceptionRecord->ExceptionCode,p->ContextRecord->Eip);fflush(stdout);ExitProcess(4);}
int main(int argc,char**argv){AddVectoredExceptionHandler(1,Crash);if(VirtualAlloc((void*)0x400000,0x270000,0x3000,PAGE_EXECUTE_READWRITE)!=(void*)0x400000)return 77;FILE*f=fopen("work/shared-native-image.bin","rb");Check(f!=0,"native image available");Check(fread((void*)0x400000,1,0x260000,f)>0x200000,"mapped original native image");fclose(f);const U8 original[5]={0x66,0x85,0xdb,0x74,0x15};Check(!memcmp((void*)0x456c32,original,5),"hook original bytes match supported game");
 LoadEnd(argc>1?argv[1]:"work/recording-20261029-202930/s1-end.NSV");Check(Thing(176)[0]==59&&!(Thing(176)[16]&0x80),"saved Jyo is the unhired visitor");Check(*(U32*)0x544124==45300&&*(U16*)0x544190==12,"ending save reproduces funded twelve-unit clan");Check(Native(0x4569fc,176,1,1)==0,"original hire handler rejects Jyo at saved population");*(U16*)0x544190=9;Check(Native(0x4569fc,176,1,1)==1,"original handler accepts Jyo below old population cap");*(U16*)0x544190=12;
 *(U8*)0x456c32=0xe9;*(U32*)0x456c33=(U32)HelperHireEntry-0x456c37;
 Check(Native(0x4569fc,176,1,1)==1,"corrected native hire handler accepts actual saved Jyo");Check(*(U32*)0x544124==45300,"Jyo zero-cost native hire check does not debit bank");
 for(int owner=1;owner<=8;++owner){for(int population:{0,9,10,12,99}){Setup(owner,population);Check(Native(0x4569fc,1,owner,1)==1,"Shaman-qualified Jyo ignores legacy population limit in every player slot");}Setup(owner,12);Thing(2)[0]=51;Check(Native(0x4569fc,1,owner,1)==0,"Guru alone does not satisfy Shaman-only hire rule");Thing(2)[0]=50;Word(Unit(2),16)=0;Check(Native(0x4569fc,1,owner,1)==0,"dead Shaman cannot qualify hire");Word(Unit(2),16)=55;Thing(2)[24]=owner==8?1:owner+1;Check(Native(0x4569fc,1,owner,1)==0,"other clan Shaman cannot qualify hire");Check(Native(0x4569fc,1,owner,0)==1,"native explicit bypass is preserved");}
 Setup(1,12,52);*(U32*)0x544124=10000;int answer=Native(0x4569fc,1,1,1);U32 paidBank=*(U32*)0x544124;memcpy((void*)0x456c32,original,5);Setup(1,12,52);int nativeAnswer=Native(0x4569fc,1,1,1);Check(answer==nativeAnswer&&answer==1&&paidBank==*(U32*)0x544124&&paidBank==9000,"other hero hire branch keeps its native payment");
 Check(!HelperHireCondition(-1)&&!HelperHireCondition(8),"invalid receiving clans rejected safely");Setup(1,12);*(U8*)0x544122=2;Check(!HelperHireCondition(0),"racial qualification matches appearance rule");
 printf("PASS %d native Jyo hire checks, including reproduction and correction using the supplied ending save. Full in-game Hire interaction remains to be confirmed.\n",checks);return 0;
}
