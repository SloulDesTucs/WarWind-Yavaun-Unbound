// Multiplayer Inns use the native visitor rolls, individual conditions and hire logic.
// Only campaign/scenario eligibility gates are bypassed in supported offline modes.
extern "C" __declspec(naked) void OriginalHeroAvailable(){__asm{
 push ebx
 push ecx
 push edx
 mov edx,eax
 push 0x4562ed
 ret
}}
static bool MultiplayerHeroesRunning(){return *(U32*)0x4b66ec==1&&*(U32*)0x612550==1;}
static int HeroInnRace(int type){if(type>=52&&type<=54)return 0;if(type>=55&&type<=57)return 2;if(type==58||type==59)return 3;if(type>=61&&type<=63)return 1;return -1;}
static bool HelperClanHasShaman(int owner){
 for(int id=1;id<2048;++id){U8*t=Thing(id);int ext=Word(t,2);
  if(t[1]==2&&t[0]==50&&t[24]==owner&&ext>0&&ext<255&&Word(Unit(id),0)==id&&Word(Unit(id),16)>0&&Unit(id)[21]!=2&&Unit(id)[21]!=3)return true;
 }return false;
}
// Jyo's hire branch must use the same sole individual condition as arrival.
// Do not query HeroInnAvailable here: the waiting visitor already reserves his
// unique identity and would be found by the global uniqueness check himself.
static int HelperHireCondition(int playerIndex){
 return playerIndex>=0&&playerIndex<8&&*(U8*)(0x544122+playerIndex*257)==3&&HelperClanHasShaman(playerIndex+1);
}
extern "C" __declspec(naked) void HelperHireEntry(){__asm{
 // Original Jyo-only branch begins with test bx,bx / je common_success.
 // Preserve the native explicit-bypass path used by neutral/scripted hires.
 test bx,bx
 jz helper_hire_accept
 pushfd
 pushad
 push edx
 call HelperHireCondition
 add esp,4
 test eax,eax
 jz helper_hire_reject
 popad
 popfd
 helper_hire_accept:
 push 0x456c4c
 ret
 helper_hire_reject:
 popad
 popfd
 xor eax,eax
 push 0x456c65
 ret
}}
// A human same-race clan gets first refusal on each unique hero. If every
// human clan of that race rejects the hero, computer Inns may recruit him.
static bool HumanHeroPriorityBlocks(int type,int computerPlayerIndex){
 int race=HeroInnRace(type);if(race<0||computerPlayerIndex<0||computerPlayerIndex>=8)return false;
 if(*(U8*)(0x544194+computerPlayerIndex*257)==4)return false;
 for(int p=0;p<8;++p){
  if(p==computerPlayerIndex||*(U8*)(0x544194+p*257)!=4||*(U8*)(0x544122+p*257)!=race)continue;
  if(!HeroRejectedBy(type,p))return true;
 }
 return false;
}
static int HeroInnAvailable(int type,int playerIndex=-1){
 if(playerIndex<0)playerIndex=(int)*(U8*)0x4b342c-1;
 // Inn offers follow the receiving clan, not the local human clan.
 if(playerIndex<0||playerIndex>=8||HeroInnRace(type)<0||HeroInnRace(type)!=*(U8*)(0x544122+playerIndex*257))return 0;
 if(HeroRejectedBy(type,playerIndex))return 0;
 if(type==59)return HelperClanHasShaman(playerIndex+1)&&!HumanHeroPriorityBlocks(type,playerIndex)&&Native(0x456274,type)==0; // Sole appearance prerequisite: living clan Shaman.
 if(!MultiplayerHeroesRunning())return Native((U32)OriginalHeroAvailable,type);
 // NagaRom and the three scenario-only records have no ordinary Inn selection case.
 if(type<52||type>63||type==60)return 0;
 // The original Haggus branch reuses the selector loop index on a failed
 // clan comparison. Screen that condition before entering it to avoid a loop.
 if(type==63&&playerIndex>=0&&playerIndex<8){
  U8*p=(U8*)(0x5440f8+playerIndex*257);if(*(U32*)(p+44)<1500)return 0;
  int losses=(short)Word(p,150)-(short)Word(p,152);
  for(int other=0;other<8;++other)if(other!=playerIndex){U8*q=(U8*)(0x5440f8+other*257);if(losses<(int)(short)Word(q,150)-(short)Word(q,152))return 0;}
 }
 return !HumanHeroPriorityBlocks(type,playerIndex)&&Native(0x456274,type)==0;
}
extern "C" __declspec(naked) void HeroInnAvailableEntry(){__asm{
 pushfd
 pushad
 push edi
 push eax
 call HeroInnAvailable
 add esp,8
 mov [esp+28],eax
 popad
 popfd
 ret
}}
extern "C" __declspec(naked) void HeroCampaignGateEntry(){__asm{
 cmp dword ptr [0x4b66ec],1
 jne original_hero_campaign_gate
 cmp dword ptr [0x612550],1
 jne original_hero_campaign_gate
 push 0x456565
 ret
 original_hero_campaign_gate:
 cmp byte ptr [0x4b342e],1
 push 0x456552
 ret
}}

// Run inside the native per-Inn arrival roll after owner, Inn and arrival checks.
// Only supplement preferences whose worker/mercenary split excludes heroes.
static int HelperRecruitCandidate(int player,int roll){
 if(player<1||player>8||roll<90||roll>=100||!HeroInnAvailable(59,player-1))return 0;
 int preference=*(int*)(0x4b6564+(player-1)*4);if(preference<0||preference>3)return 0;
 return *(int*)(0x4b6684+preference*8)>=100;
}
extern "C" __declspec(naked) void HelperRecruitEntry(){__asm{
 pushfd
 pushad
 push edx
 push esi
 call HelperRecruitCandidate
 add esp,8
 test eax,eax
 jz helper_native
 popad
 popfd
 pushad
 movzx eax,word ptr [ecx+2]
 mov edx,59
 mov ebx,esi
 mov ecx,0x456094
 call ecx
 popad
 push 0x4568f9
 ret
 helper_native:
 popad
 popfd
 mov eax,[esp]
 mov ebx,[esp+8]
 push 0x456840
 ret
}}
