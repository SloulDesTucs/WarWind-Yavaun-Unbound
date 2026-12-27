// Hotkey-only Guard (0xb0) and Patrol (0xb1); no native command-mask entries.
struct TacticPlan{U16 actor,ext,target,targetExt;U8 owner,type,mode,leg,targetType,targetCategory;Point start,end,last;U32 retry,followUntil;};
static TacticPlan tacticPlans[255];static int tacticMode;static bool tacticLeft,tacticRight,tacticHeld[2];
static void TacticsMode(int mode){tacticMode=mode;*(U32*)0x652064=mode;}
static void TacticsReset(){memset(tacticPlans,0,sizeof(tacticPlans));tacticLeft=tacticRight=false;tacticHeld[0]=tacticHeld[1]=false;TacticsMode(0);}
static bool TacticsActor(int id){if(id<1||id>=2048)return false;U8*t=Thing(id);int e=Word(t,2);return t[1]==2&&t[0]<=70&&t[24]>=1&&t[24]<=8&&e>0&&e<255&&Word(Unit(id),0)==id&&Word(Unit(id),16)>0&&Unit(id)[21]!=2&&Unit(id)[21]!=3&&!(Flags(t)&0x200020)&&Inside(Pos(id));}
static bool TacticsTarget(const TacticPlan&j){int id=j.target;if(id<1||id>=2048)return false;U8*t=Thing(id);if(t[0]!=j.targetType||t[1]!=j.targetCategory||Word(t,2)!=j.targetExt||!GoalAllied(j.owner,t[24])||!Inside(Pos(id)))return false;return t[1]!=2||TacticsActor(id);}
static void TacticsNewOrder(int id){if(id>0&&id<2048){int e=Word(Thing(id),2);if(e>0&&e<255&&tacticPlans[e].actor==id)tacticPlans[e]=TacticPlan{};}}
static bool TacticsAssign(int id,int mode,int target,Point end){
 if(!TacticsActor(id)||Thing(id)[24]!=*(U8*)0x4b342c||mode<1||mode>2||!Inside(end))return false;
 TacticPlan j={};j.actor=id;j.ext=Word(Thing(id),2);j.owner=Thing(id)[24];j.type=Thing(id)[0];j.mode=mode;j.start=Pos(id);j.end=end;
 if(mode==1&&target){if(target==id||target<1||target>=2048||!GoalAllied(j.owner,Thing(target)[24])||(Thing(target)[1]!=1&&Thing(target)[1]!=2&&Thing(target)[1]!=3))return false;
  j.target=target;j.targetExt=Word(Thing(target),2);j.targetType=Thing(target)[0];j.targetCategory=Thing(target)[1];j.last=Pos(target);if(!TacticsTarget(j))return false;j.end=j.last;
 }TacticsReplaceExisting(id);tacticPlans[j.ext]=j;return true;
}
static bool TacticsManaged(int id){if(id<1||id>=2048)return false;int e=Word(Thing(id),2);return e>0&&e<255&&tacticPlans[e].actor==id&&TacticsActor(id);}
static int TacticsThreat(int id,Point anchor){int best=0x7fffffff,chosen=0,range=Unit(id)[28];for(int t=1;t<2048;++t)if(TacticsActor(t)&&!GoalAllied(Thing(id)[24],Thing(t)[24])&&GoalSpotted(Thing(id)[24],t)&&Near(Pos(id),Pos(t),range)&&Near(anchor,Pos(t),range)){int d=Distance(Pos(id),Pos(t));if(d<best){best=d;chosen=t;}}return chosen;}
static void TacticsIssue(int id,int command,Point p,int target=0){
 // Record executable native orders, with automation suppressed during playback.
 int tile=p.y*192+p.x;bool prior=internalOrder;internalOrder=false;ReplayObserve(1,id,command,target,tile);internalOrder=true;
 __asm{pushad
 push tile
 mov eax,1
 mov edx,id
 mov ebx,command
 mov ecx,target
 call OriginalAction
 popad}
 internalOrder=prior;
}
static void TacticsTick(U32 frame){
 if(!Eligible()||*(U8*)0x650000||WallReplayPlayback())return;
 for(int e=1;e<255;++e){TacticPlan&j=tacticPlans[e];int id=j.actor;if(!id)continue;
  if(!TacticsActor(id)||Word(Thing(id),2)!=e||Thing(id)[24]!=j.owner||Thing(id)[0]!=j.type){j=TacticPlan{};continue;}
  if(j.retry&&frame>=j.retry&&frame-j.retry<8)continue;j.retry=frame;
  int task=Unit(id)[21];if(task>=0x13)continue;Point destination=j.leg?j.start:j.end;
  if(j.mode==1){
   if(j.target){if(!TacticsTarget(j)){j=TacticPlan{};continue;}destination=Pos(j.target);bool moving=Distance(destination,j.last)!=0;if(moving)j.followUntil=frame+16;j.last=destination;j.end=destination;
    if(moving||frame<j.followUntil||(Thing(j.target)[1]==2&&Unit(j.target)[21]==1)){
     if(!Near(Pos(id),destination,2)||task>1)TacticsIssue(id,1,destination);continue;
    }
   }else destination=j.end;
  }
  int threat=TacticsThreat(id,j.mode==1?destination:Pos(id));
  if(threat){if(task==0||Word(Unit(id),2)!=threat)TacticsIssue(id,1,Pos(threat),threat);continue;}
  if(j.mode==2&&Near(Pos(id),destination,1)){j.leg^=1;destination=j.leg?j.start:j.end;}
  int radius=j.mode==1?2:1;
  if(!Near(Pos(id),destination,radius)){if(task==0||!Near(Point{(short)Word(Unit(id),12),(short)Word(Unit(id),14)},destination,1))TacticsIssue(id,1,destination);}
  else if(j.mode==1&&task!=0)TacticsIssue(id,0x59,Pos(id));
 }
}
static int TacticsCommand(int context,int id,int action,int target,int tile){
 if(action!=0xb0&&action!=0xb1)return -1;if(!context||!Eligible())return 1;
 TacticsAssign(id,action==0xb0?1:2,target,Point{(short)(tile%192),(short)(tile/192)});return 1;
}
static bool TacticsHasSelection(){int n=0;for(int id=*(U16*)0x4b2640;id>0&&id<2048&&n++<2048;id=Word(Thing(id),69))if(TacticsActor(id)&&Thing(id)[24]==*(U8*)0x4b342c)return true;return false;}
static int TacticsInput(int message,int key){
 if(tacticMode&&!*(U32*)0x652064)TacticsMode(0);
 if(WallReplayPlayback()){TacticsMode(0);return 0;}
 if(message==8||message==0x1c&&!key){TacticsMode(0);tacticLeft=tacticRight=false;return 0;}
 bool mission=WallMission();if(!mission){TacticsMode(0);return 0;}
 if(message==0x100||message==0x101){int mapped=key; // Screen-dispatch hotkey hook has already translated this key.
  if(mapped==115&&!*(U8*)0x5440da){if(message==0x101)groupNumbersHeld=false;else if(!groupNumbersHeld){groupNumbersVisible=!groupNumbersVisible;groupNumbersHeld=true;}return 1;}
  if(mapped==113||mapped==114){int k=mapped-113;if(message==0x101){tacticHeld[k]=false;return 1;}
   if(!tacticHeld[k]&&!*(U8*)0x5440da&&!*(U8*)0x4b276c&&!*(U8*)0x4b276d&&TacticsHasSelection()){TacticsMode(k+1);WallLeavePlacement();}tacticHeld[k]=true;return !*(U8*)0x5440da;
  }if(message==0x100&&key==27&&tacticMode){TacticsMode(0);return 1;}
 if(message==0x100&&tacticMode&&key!=32&&key!=16&&key!=17&&key!=18&&(key<37||key>40))TacticsMode(0);
 }
 if(message==0x202&&tacticLeft){tacticLeft=false;return 1;}if(message==0x205&&tacticRight){tacticRight=false;return 1;}
 if(!tacticMode)return 0;
 if(message==0x204){TacticsMode(0);tacticRight=true;return 1;}
 if(message==0x201||message==0x203){Point p;if(!WallMouse(&p)){TacticsMode(0);return 0;}tacticLeft=true;
  int target=0;if(tacticMode==1){target=(U16)Native(0x422598,*(short*)0x4c2c25,*(short*)0x4c2c27,0);if(target>=2048)return 1;if(target&&(!GoalAllied(*(U8*)0x4b342c,Thing(target)[24])))return 1;}
  int mode=tacticMode,n=0;for(int id=*(U16*)0x4b2640;id>0&&id<2048&&n++<2048;){int next=Word(Thing(id),69);if(TacticsActor(id)&&Thing(id)[24]==*(U8*)0x4b342c){int action=mode==1?0xb0:0xb1,tile=p.y*192+p.x;ReplayObserve(1,id,action,target,tile);TacticsAssign(id,mode,target,p);}id=next;}TacticsMode(0);return 1;
 }return 0;
}
