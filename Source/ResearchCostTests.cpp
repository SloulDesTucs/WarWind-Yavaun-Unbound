#include <windows.h>
#include <cstdio>
#include <cstring>
typedef unsigned char U8;typedef unsigned short U16;typedef unsigned U32;
static U8*Thing(int id){return(U8*)(0x5044a0+id*124);}static int race,site=2;
static int Native(U32 fn,int,int=0){return fn==0x42b3c0?race:site;}
#include "ResearchCost-Source.h"
int main(){if(VirtualAlloc((void*)0x400000,0x250000,0x3000,PAGE_READWRITE)!=(void*)0x400000)return 77;
 *(U16*)0x4b2640=1;*(U8*)0x4b342c=1;Thing(1)[1]=2;Thing(1)[24]=1;Thing(2)[1]=1;
 unsigned checks=0;for(int role=3;role<=5;++role)for(race=0;race<4;++race){site=role+1;*(U8*)(0x4b5e4c+role*24)=role;unsigned price=1000+role*100+race;*(U16*)(0x4b61ac+(role-3)*10+race*2)=price;char want[48];sprintf(want,"Conduct research  %uR",price);if(strcmp(ResearchCostText(0x80000010+race*75),want))return 1;++checks;}
 if(ResearchCostText(0x80000011))return 1;++checks;site=0;if(strcmp(ResearchCostText(0x80000010),"Conduct research"))return 1;++checks;site=25;if(strcmp(ResearchCostText(0x80000010),"Conduct research"))return 1;++checks;site=4;Thing(1)[24]=2;if(strcmp(ResearchCostText(0x80000010),"Conduct research"))return 1;++checks;printf("PASS %u research price checks\n",checks);}
