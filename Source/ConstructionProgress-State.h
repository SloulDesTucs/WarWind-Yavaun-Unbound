#pragma once
// Native construction (0x42ec0a) ends when 0x44c028 reaches maximum HP.
// Repair calls at 0x42f077 do not start a construction indicator.
struct ConstructionProgressWatch {int id,owner,type;bool active;};
static ConstructionProgressWatch constructionProgress[200];
static void ResetConstructionProgress(){memset(constructionProgress,0,sizeof(constructionProgress));}
static void ConstructionProgressOnWork(int id,int site,int amount){
 if(site!=0x42ec0f||id<1||id>=2048||amount<=0)return;U8*t=Thing(id);int ext=Word(t,2);
 if(t[1]!=1||t[0]>=24||ext<1||ext>=200)return;U8*b=(U8*)(0x503f28+ext*7);
 if(Word(b,0)!=id)return;unsigned maximum=*(U16*)(0x4b5e4d+t[0]*24),hp=Word(b,2);if(!maximum)return;
 constructionProgress[ext]={id,t[24],t[0],hp<maximum&&(unsigned)amount<maximum-hp};
}
static bool ConstructionProgressValue(U8*t,int*fill){
 if(t<Thing(1)||t>=Thing(2048)||((U32)(t-Thing(0))%124)||t[1]!=1||t[0]>=24||t[24]!=*(U8*)0x4b342c||!t[24])return false;
 int id=(t-Thing(0))/124,ext=Word(t,2);if(ext<1||ext>=200)return false;
 ConstructionProgressWatch&w=constructionProgress[ext];U8*b=(U8*)(0x503f28+ext*7);
 if(Word(b,0)!=id||(*(U32*)(t+16)&0x200020))return false;
 unsigned maximum=*(U16*)(0x4b5e4d+t[0]*24),hp=Word(b,2);
 if(!maximum||hp>=maximum){w.active=false;return false;}
 if(!w.active||w.id!=id||w.owner!=t[24]||w.type!=t[0]){
  // Relearn work already in progress after loading, including while paused.
  // Native construction schedules kind 5; repair uses a different callback.
  int count=*(int*)0x4b3ae4;if(count<0||count>750)return false;bool found=false;
  for(int n=1;n<=count;++n){U8*r=(U8*)(0x5425b8+n*9);if(r[7]!=5)continue;int actor=Word(r,0)&0x7ff;
   if(!Worker(actor)||Thing(actor)[24]!=t[24]||Word(Unit(actor),2)!=id||Unit(actor)[21]<11||Unit(actor)[21]>18)continue;
   found=true;break;
  }
  if(!found)return false;w={id,t[24],t[0],true};
 }
 *fill=(hp*48+maximum/2)/maximum;return true;
}
