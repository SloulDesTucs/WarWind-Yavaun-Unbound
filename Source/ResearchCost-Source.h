// Native research charge: 0x48c08e..0x48c0ef.
// Each facility role has four racial U16 prices and a timer index (10 bytes).
static const char* ResearchCostText(U32 key){
 int label=-1;for(int race=0;race<4;++race)if(key==0x80000010u+race*75)label=race;
 if(label<0)return 0;
 int id=*(U16*)0x4b2640;if(id<1||id>=2048)return "Conduct research";U8*t=Thing(id);
 if(t[1]!=2||t[24]!=*(U8*)0x4b342c)return "Conduct research";
 int race=Native(0x42b3c0,id);if(race<0||race>3)return "Conduct research";
 int x=*(short*)(t+4),y=*(short*)(t+6);if((unsigned)x>=192||(unsigned)y>=192)return "Conduct research";
 // 0x44ae44 returns definition index +1, NOT the placed Thing ID.
 int definition=(U16)Native(0x44ae44,x,y);if(definition<1||definition>24)return "Conduct research";
 int role=*(U8*)(0x4b5e4c+(definition-1)*24);
 if(role<3||role>5)return "Conduct research";
 unsigned cost=*(U16*)(0x4b61ac+(role-3)*10+race*2);
 bool elemental=race==3&&t[0]==51&&role==5;bool insight=elemental&&!InsightResearched(t[24]);if(elemental)cost=insight?1250:1500;
 static char text[48];const char*prefix=insight?"Insight  ":elemental?"Elemental  ":"Conduct research  ";int n=0;while(prefix[n]){text[n]=prefix[n];++n;}
 char digits[10];int d=0;do{digits[d++]=(char)('0'+cost%10);cost/=10;}while(cost);
 while(d)text[n++]=digits[--d];text[n++]='R';text[n]=0;return text;
}
