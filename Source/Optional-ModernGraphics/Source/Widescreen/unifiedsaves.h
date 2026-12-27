#pragma once
#include <windows.h>
#include <stdio.h>
#include <stdint.h>
#include <string.h>
namespace cmdpause_saves {
struct Info{int kind=-1,clan=0;char name[32]={};};
inline Info Inspect(const char* path){Info info;FILE*f=fopen(path,"rb");if(!f)return info;
 fseek(f,0,SEEK_END);long total=ftell(f);rewind(f);char magic[6];uint32_t version=0;
 if(total<10||total>64*1024*1024||fread(magic,1,6,f)!=6||memcmp(magic,"WARSAV",6)||fread(&version,4,1,f)!=1||version!=1){fclose(f);return info;}
 const uint32_t sizes[]={1,1,2,2,124,120,7,40,4,4,9,4,4,257,2,2,4,1,1,1,1,1,1,4,4};
 const uint32_t counts[]={8,8,9216,36864,2048,255,200,100,1,1,750,1,1,12,1,1,1,1,1,1,1,1,1,1,1};
 int block=0,kind=-1,clan=0;long names=0;
 while(ftell(f)<total){uint32_t size,count;if(block>=100000||total-ftell(f)<8||fread(&size,4,1,f)!=1||fread(&count,4,1,f)!=1){fclose(f);return info;}long start=ftell(f);
  // Yavaun Unbound appends objective/wave metadata after the native blocks. These
  // headers are magic/version, not an ordinary size/count allocation.
  if(block>=25&&(size==0x474f5743u||size==0x534c5743u)){
   int words=size==0x474f5743u?(count==1?5:0):count==1?10:count==2?11:count==3?12:count==4?25:count==5?291:count==6?300:0;
   if(!words||total-start!=(words-2)*4){fclose(f);return info;}
   uint32_t sum=(2166136261u^size)*16777619u;sum=(sum^count)*16777619u;
   for(int i=2;i<words-1;++i){uint32_t value;if(fread(&value,4,1,f)!=1){fclose(f);return info;}sum=(sum^value)*16777619u;}
   uint32_t check;if(fread(&check,4,1,f)!=1||check!=sum){fclose(f);return info;}break;
  }
  if(block>=25&&size==1&&count==20){
   uint32_t values[5];if(total-start<20||fread(values,4,5,f)!=5){fclose(f);return info;}
   uint32_t sum=2166136261u;for(int i=0;i<4;++i)sum=(sum^values[i])*16777619u;
   if(values[0]!=0x434f5743u||values[1]!=1||values[4]!=sum){fclose(f);return info;}
   unsigned mask=0;for(int i=0;i<8;++i){unsigned colour=((i<4?values[2]:values[3])>>((i%4)*8))&255;
    if(colour>7||(mask&(1u<<colour))){fclose(f);return info;}mask|=1u<<colour;}
   ++block;continue;
  }
  uint64_t bytes=(uint64_t)size*count;
  if(bytes>(uint64_t)(total-start)||(block<25&&(size!=sizes[block]||count!=counts[block]))){fclose(f);return info;}
  if(block==13)names=start;if(block==21)clan=fgetc(f);if(block==24)fread(&kind,4,1,f);fseek(f,start+(long)bytes,SEEK_SET);++block;
 }
 if(block>=25&&(kind==0||kind==1)&&clan>=1&&clan<=8){info.kind=kind;info.clan=clan;fseek(f,names+(clan-1)*257,SEEK_SET);fread(info.name,1,31,f);info.name[31]=0;}
 fclose(f);return info;
}
inline void PrepareOffline(const Info&info){
 *(BYTE*)0x650000=0;
 if(info.kind!=1)return;
 *(DWORD*)0x612550=1;*(DWORD*)0x61254c=1;*(DWORD*)0x61255c=0;
 for(int i=0;i<8;++i)*(DWORD*)(0x61a15a+i*14)=i==info.clan-1?0:0xfd;
 *(BYTE*)0x612564=1;*(DWORD*)0x612565=0;memset((void*)0x612569,0,56);memcpy((void*)0x612569,info.name,31);
}
}
