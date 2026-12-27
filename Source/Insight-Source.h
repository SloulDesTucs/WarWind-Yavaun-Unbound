// Insight: a permanent random missing Bio-Upgrade for its own caster.
static bool InsightType(int type){return (type>=42&&type<=51)||(type>=58&&type<=60)||type==70;}
static bool InsightFormerZeroMana(int type){return type==43||type==44||type==45||type==46||type==48||type==49||type==60||type==70;}
static bool InsightActor(int id){
 if(id<1||id>=2048)return false;U8*t=Thing(id);int e=Word(t,2);
 return t[1]==2&&InsightType(t[0])&&t[0]!=43&&t[0]!=44&&e>0&&e<255&&Word(Unit(id),0)==id&&Word(Unit(id),16)>0&&Unit(id)[21]!=2&&Unit(id)[21]!=3&&!(Flags(t)&0x200020);
}
static U32 insightResearch;
static bool InsightResearched(int p){return p>=1&&p<=8&&((insightResearch&(1u<<p))||(*(U32*)(0x544188+(p-1)*257)&0x8000));}
static U32 insightCavalierRetry[2048];
static void InsightReset(){insightResearch=0;memset(insightCavalierRetry,0,sizeof(insightCavalierRetry));}
// Regenerative Touch queues native pulse event 0x13 while the target carries
// status 5. Shorten only that status' recurring pulse interval to one third.
static int RegenerativeTouchInterval(int id,int interval){
 if(interval<=2||id<1||id>=2048)return interval;U8*t=Thing(id);
 return t[1]==2&&t[27]==5?interval/3:interval;
}
extern "C" __declspec(naked) void RegenerativeTouchIntervalEntry(){__asm{
 pushfd
 pushad
 movzx edx,word ptr [edx*2+0x4b26b2]
 push edx
 movzx ecx,di
 push ecx
 call RegenerativeTouchInterval
 add esp,8
 mov dword ptr [esp+20],eax
 popad
 popfd
 mov eax,edi
 push 0x4398ae
 ret
}}
static void InsightCavalierLearn(int id){
 if(!InsightActor(id)||Thing(id)[0]!=45)return;int owner=Thing(id)[24];
 if(owner<1||owner>8||!InsightResearched(owner)||*(U8*)(0x544122+(owner-1)*257)!=3)return;
 U8*u=Unit(id);if((u[39]&4)||(u[35]&31)==31||u[21]!=0)return;
 // Throttle retries when the clan cannot yet afford the normal 100 R learning fee.
 U32 frame=*(U32*)0x542530;if(insightCavalierRetry[id]&&frame-insightCavalierRetry[id]<64)return;insightCavalierRetry[id]=frame?frame:1;
 // Herdmasters learn the unlocked self spell in the field for the normal 100 R fee.
 if(Native(0x421844,100,2500,owner))u[39]|=4;
}
static void InsightTick(){for(int id=1;id<2048;++id){U8*t=Thing(id);int ext=Word(t,2);if(t[1]==2&&ext>0&&ext<255&&Word(Unit(id),0)==id&&InsightType(t[0])&&t[0]!=45)Unit(id)[39]&=~16u;
 if(t[1]==2&&t[0]==40&&ext>0&&ext<255&&Word(Unit(id),0)==id&&Word(Unit(id),16)>0&&t[24]>=1&&t[24]<=8&&*(U8*)(0x544122+(t[24]-1)*257)==2&&!(Flags(t)&0x200020))Unit(id)[39]|=8;
 if(t[1]==2&&t[0]==30&&ext>0&&ext<255&&Word(Unit(id),0)==id&&Word(Unit(id),16)>0&&t[24]>=1&&t[24]<=8&&*(U8*)(0x544122+(t[24]-1)*257)==1&&!(Flags(t)&0x200020))Unit(id)[39]|=1;
 BoncaTameGrant(id);
 if(InsightActor(id)&&(Unit(id)[35]&31)==31)Unit(id)[39]&=~4u;
 InsightCavalierLearn(id);}}
static unsigned InsightLearning(unsigned mask,int site,int id,U8*clan){
 if(!clan||clan[42]!=3)return mask;
 mask&=~(0x40000u|0x100u); // Summoning is unavailable to Shama'Li.
 // Raising base mana must not open unrelated spells formerly gated by zero mana.
 if(id>0&&id<2048&&InsightFormerZeroMana(Thing(id)[0]))mask&=~(0x10000u|0x20000u|0x80u|0x100u);
 if(clan[65]&&clan[124]&&InsightActor(id)&&Thing(id)[24]>=1&&Thing(id)[24]<=8&&clan==(U8*)(0x5440f8+(Thing(id)[24]-1)*257)&&!(Unit(id)[39]&4)&&(Unit(id)[35]&31)!=31){
  if(InsightResearched(Thing(id)[24]))mask|=0x40000;
 }
 return mask;
}
static unsigned InsightIcon(unsigned resource,unsigned frame){
 if(resource!=0x800100cau)return frame;
 if(frame==118||frame==119)return frame+4;
 int selected=*(U16*)0x4b274c;
 if((frame==122||frame==123)&&selected>0&&selected<2048&&Thing(selected)[0]==45){
  return frame==122?BoncaSpellIconFrameA:BoncaSpellIconFrameB;
 }
 return frame;
}
static void InsightFinish(int id){
 if(InsightActor(id)&&Unit(id)[21]==67){
  Native(0x42b344,id,0); // Native idle order also clears the queued cast action.
  Word(Unit(id),2)=0;
  *(U32*)(Unit(id)+35)&=~(0x1000u|0x80000u);
 }
}
static int InsightEffect(int id){
 id=(U16)id;
 if(!InsightActor(id)||!(Unit(id)[39]&4)){InsightFinish(id);return 0;}
 U8*u=Unit(id);unsigned missing=(~u[35])&31;
 if(u[18]<20||!missing){InsightFinish(id);return 0;} // No charge when every body part is already upgraded.
 unsigned count=0;for(unsigned bit=1;bit<=16;bit<<=1)if(missing&bit)++count;
 unsigned pick=(unsigned)Native(0x49a7cc)%count,chosen=0;
 for(unsigned bit=1;bit<=16;bit<<=1)if(missing&bit){if(!pick--){chosen=bit;break;}}
 u[18]-=20;u[35]|=(U8)chosen;
 if((u[35]&31)==31)u[39]&=~4u; // Remove exhausted Insight from native spell menus.
 // Match native body-upgrade completion and initialization; preserve all unrelated state.
 if(chosen==1)++u[26];
 if(chosen==2)++u[30];
 if(chosen==4)u[28]+=4;
 if(chosen==8){++u[27];u[29]=u[29]>2?u[29]-2:0;}
 if(chosen==16)u[29]+=2;
 if(Flags(Thing(id))&1)*(U32*)0x4b264c|=4;
 Native(0x47c264,(int)Thing(id),0,0x800201da,0);
 InsightFinish(id);
 // Zero also requests completion on non-immediate dispatcher paths.
 return 0;
}
// Learning uses the ordinary individual spell fee; research has its own payment.
static int InsightPrice(int spell,int id){return -1;}
extern "C" __declspec(naked) void InsightPriceEntry(){__asm{
 pushfd
 pushad
 push edx
 push eax
 call InsightPrice
 add esp,8
 cmp eax,-1
 je nativePrice
 mov dword ptr [esp+28],eax
 popad
 popfd
 ret
 nativePrice:
 popad
 popfd
 push ebx
 mov ebx,edx
 xor edx,edx
 mov dx,ax
 push 0x4516ec
 ret
}}
#ifndef INSIGHT_FIXTURE
extern "C" __declspec(naked) void InsightEffectEntry(){__asm{
 pushfd
 pushad
 push eax
 call InsightEffect
 add esp,4
 mov dword ptr [esp+28],eax
 popad
 popfd
 ret
}}
extern "C" __declspec(naked) void OriginalInsightLearning(){__asm{
 push ecx
 push esi
 push edi
 push ebp
 sub esp,0x10
 push 0x45567b
 ret
}}
extern "C" __declspec(naked) void InsightLearningEntry(){__asm{
 push ebx
 push edx
 push eax
 call OriginalInsightLearning
 pushfd
 pushad
 mov ebp,esp
 push dword ptr [ebp+44]
 push dword ptr [ebp+40]
 push dword ptr [ebp+36]
 push dword ptr [ebp+28]
 call InsightLearning
 add esp,16
 mov dword ptr [esp+28],eax
 popad
 popfd
 lea esp,[esp+12]
 ret
}}
extern "C" __declspec(naked) void InsightIconEntry(){__asm{
 pushfd
 pushad
 push edx
 push eax
 call InsightIcon
 add esp,8
 mov [esp+20],eax
 popad
 unchanged:
 popfd
 push esi
 push edi
 push -1
 push 0
 push 0x413a9e
 ret
}}
#endif

