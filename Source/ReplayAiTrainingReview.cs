using System;using System.Linq;using System.Collections.Generic;using System.Globalization;
namespace WarWindReplayLab {
 public sealed class ReplayAiTrainingJourney {
  public int Player,Operation,Actor,Site,Samples,StationarySamples,X,Y;
  public uint Generation,SiteGeneration,SiteFrame,AssignedFrame,TimerFrame,TimerEndFrame,EndFrame,StationaryFrame,StationaryEndFrame;
  public bool TimerSeen,Completed,ClockGap;
  public string OperationName="",Status="",Evidence="",Limit="";
 }
 public static class ReplayAiTrainingReview {
  sealed class Entity {public int Owner,Category,Type,Hp,Task,Target,X,Y;public uint Generation;}
  sealed class Pending {public ReplayAiTrainingJourney Row;public bool IdentityKnown,Ended,Closed,Stop,AiKnown,IsAi;public int Type,LastX,LastY,RunSamples;public uint LastSample,RunFrame;}
  sealed class Gap {public uint First,Last;}
  static int Role(int type){return type>=12&&type<=51?(type-12)%10+1:0;}
  static int Task(int op){return op==12?26:op==14?27:op==16?28:op>=11&&op<=17?25:0;}
  static int Expected(int op){switch(op){case 11:return 3;case 12:return 5;case 13:return 6;case 14:return 7;case 15:return 8;case 16:return 9;case 17:return 10;default:return 0;}}
  static bool Same(Pending p,Entity e){return p.IdentityKnown&&e!=null&&e.Category==2&&e.Owner==p.Row.Player&&e.Generation==p.Row.Generation&&e.Type==p.Type;}
  static void Close(Pending p,uint frame,string status){if(p.Closed)return;p.Closed=true;p.Row.EndFrame=Math.Max(p.Row.AssignedFrame,frame);p.Row.Status=status;}
  static void Site(Pending p,int id,Dictionary<int,Entity> entities,uint frame){Entity e;if(id>0&&entities.TryGetValue(id,out e)&&e.Owner==p.Row.Player&&e.Category==1&&e.Hp>0){if(p.Row.Site!=id||p.Row.SiteGeneration!=e.Generation)p.Row.SiteFrame=frame;p.Row.Site=id;p.Row.SiteGeneration=e.Generation;}}
  static void Observe(Pending p,Entity e,uint frame,Dictionary<int,Entity> entities){
   if(p.Closed||!Same(p,e))return;p.Row.X=e.X;p.Row.Y=e.Y;if(e.Task==Task(p.Row.Operation))Site(p,e.Target,entities,frame);
   if(p.Row.TimerSeen||frame==p.LastSample)return;
   p.LastSample=frame;p.Row.Samples++;
   if(e.Task!=Task(p.Row.Operation)){p.RunSamples=0;p.RunFrame=frame;p.LastX=e.X;p.LastY=e.Y;return;}
   if(p.RunSamples>0&&p.LastX==e.X&&p.LastY==e.Y){p.RunSamples++;}else{p.RunSamples=1;p.RunFrame=frame;p.LastX=e.X;p.LastY=e.Y;}
   if(p.RunSamples>p.Row.StationarySamples){p.Row.StationarySamples=p.RunSamples;p.Row.StationaryFrame=p.RunFrame;p.Row.StationaryEndFrame=frame;}
  }
  public static List<ReplayAiTrainingJourney> Analyze(ReplayFile f){
   if(f==null)throw new ArgumentNullException("f");var result=new List<ReplayAiTrainingJourney>();if(f.Format<6)return result;
   var entities=new Dictionary<int,Entity>();var pending=new Dictionary<int,Pending>();var all=new List<Pending>();var controls=new uint[9];var controlKnown=new bool[9];var gaps=new List<Gap>();
   HashSet<int> full=null;int fullEvents=0;uint fullFrame=0;bool fullValid=false;uint previousFrame=UInt32.MaxValue;
   for(int i=0;i<f.Events.Length/32;i++){
    uint k=f.U(i,0),t=f.U(i,1),a=f.U(i,2),d=f.U(i,3),v=f.U(i,4),tile=f.U(i,5),c=f.U(i,6),x=f.U(i,7);
    if(t!=previousFrame){foreach(var q in pending.Values)if(!q.Closed&&q.Ended&&t>=q.Row.TimerEndFrame&&t-q.Row.TimerEndFrame>128)Close(q,q.Row.TimerEndFrame,"Timer ended; class-change handoff unconfirmed");previousFrame=t;}
    if(k==10&&a>=1&&a<=8){controls[a]=v;controlKnown[a]=true;}
    if(k==17&&tile>=f.InitialFrame&&d>=c&&t>tile&&t-tile>d-c+64)gaps.Add(new Gap{First=tile,Last=t});
    if(k==12){if(a==1){full=new HashSet<int>();fullEvents=0;fullFrame=t;fullValid=true;}else if(a==2){
     if(full!=null&&fullValid&&fullFrame==t&&(uint)fullEvents==d&&(uint)full.Count==d){foreach(int id in entities.Keys.Where(id=>!full.Contains(id)).ToArray()){Pending q;if(pending.TryGetValue(id,out q))Close(q,t,"No longer observed in full snapshot");entities.Remove(id);}}
     full=null;
    }}
    if(k==7&&a>0&&a<2048){int id=(int)a;if(full!=null){full.Add(id);fullEvents++;if(fullFrame!=t)fullValid=false;}
     Pending q;pending.TryGetValue(id,out q);Entity old;entities.TryGetValue(id,out old);
     if((d&1)==0){if(q!=null)Close(q,t,"Identity no longer observed");entities.Remove(id);continue;}
     var e=new Entity{Owner=(int)(d>>24),Category=(int)((d>>16)&255),Type=(int)((d>>8)&255),Hp=(int)(c&65535),Task=(int)(c>>16),Target=(int)v,X=(int)(tile&65535),Y=(int)(tile>>16),Generation=x};
     if(q!=null&&!q.Closed&&q.IdentityKnown){
      if(Same(q,old)&&e.Owner==q.Row.Player&&old.Type!=e.Type){
       if(q.Row.TimerSeen&&!q.Stop&&e.Category==2&&e.Hp>0&&e.Generation==q.Row.Generation+1&&Role(e.Type)==Expected(q.Row.Operation)&&(!q.Ended||(t>=q.Row.TimerEndFrame&&t-q.Row.TimerEndFrame<=128))){q.Row.Completed=true;Close(q,t,"Completed class change observed");}
       else Close(q,t,"Class changed; requested outcome unconfirmed");
      }else if(!Same(q,e)){Close(q,t,"Owner or identity changed");}
      else if(q.Ended&&e.Task!=Task(q.Row.Operation)){Close(q,t,"Timer ended; different task observed");}
     }
     entities[id]=e;if(q!=null)Observe(q,e,t,entities);
    }
    if(k==18&&a>=1&&a<=8&&((d>>8)&255)==2){int actor=(int)v,op=(int)(d&255);if(actor<=0||actor>=2048)continue;Pending prior;pending.TryGetValue(actor,out prior);Entity e;entities.TryGetValue(actor,out e);
     if(prior!=null&&!prior.Closed){if(op==prior.Row.Operation&&Same(prior,e)&&prior.Row.Player==(int)a)continue;Close(prior,t,prior.Row.TimerSeen?"Assignment replaced after timer observation":"Assignment replaced before timer observation");}
     if(Expected(op)==0||a==f.Player||(controlKnown[a]&&((controls[a]&8)==0||(controls[a]&0x14)!=0)))continue;
     bool identity=e!=null&&e.Category==2&&e.Owner==(int)a&&e.Hp>0;
     var row=new ReplayAiTrainingJourney{Player=(int)a,Operation=op,Actor=actor,Generation=identity?e.Generation:0,AssignedFrame=t,EndFrame=t,OperationName=ReplayAiAnalysis.OperationName(op),Status="Assigned; no timer observed",X=identity?e.X:0,Y=identity?e.Y:0};
     var q=new Pending{Row=row,IdentityKnown=identity,Type=identity?e.Type:-1,AiKnown=controlKnown[a],IsAi=controlKnown[a]&&(controls[a]&8)!=0&&(controls[a]&0x14)==0};pending[actor]=q;all.Add(q);result.Add(row);if(identity)Observe(q,e,t,entities);
    }
    if((k==1||k==2)&&d==0x59){Pending q;if(pending.TryGetValue((int)a,out q)&&!q.Closed){q.Stop=true;Close(q,t,"Stop issued; outcome unconfirmed");}}
    if(k==11&&x==12){Pending q;Entity e;if(pending.TryGetValue((int)a,out q)&&!q.Closed&&entities.TryGetValue((int)a,out e)&&Same(q,e)&&d==(uint)Task(q.Row.Operation)){
     if(q.Ended){Close(q,t,"Fresh timer observed after previous timer end");}
     else{if(!q.Row.TimerSeen){q.Row.TimerSeen=true;q.Row.TimerFrame=t;q.Row.Status="Training timer observed; outcome unconfirmed";}Site(q,(int)v,entities,t);}
    }}
    if(k==22&&d==12){Pending q;Entity e;if(pending.TryGetValue((int)a,out q)&&!q.Closed&&q.Row.TimerSeen&&entities.TryGetValue((int)a,out e)&&Same(q,e)&&q.Row.Generation==x&&((v>>16)&255)==(uint)e.Owner&&((v>>8)&255)==(uint)e.Category&&(v&255)==(uint)e.Type){q.Row.TimerEndFrame=t;if(!q.Stop&&tile==(uint)Task(q.Row.Operation)){q.Ended=true;q.Row.Status="Timer ended; awaiting class-change observation";}else Close(q,t,"Timer ended; matching training task unavailable");}}
   }
   foreach(var q in all){if(!q.Closed){q.Row.EndFrame=f.StopFrame;q.Row.Status=q.Row.TimerSeen?"Training observed; outcome unconfirmed at end":"Assigned; no timer observed at end";}
    var row=q.Row;row.ClockGap=gaps.Any(g=>g.First<=row.EndFrame&&g.Last>=row.AssignedFrame);
    row.Evidence="Native "+row.OperationName+" assigned to object #"+row.Actor+(q.IdentityKnown?" (generation "+row.Generation+")":" (identity unavailable)")+". "+(row.TimerSeen?"Matching training timer observed at tick "+row.TimerFrame+". ":"No matching training timer observed. ")+(row.Completed?"Expected class change at generation +1 observed. ":"")+row.Samples+" identity-matched approach observations; longest same-position training-task sequence: "+row.StationarySamples+" observations"+(row.StationarySamples>0?" across "+((row.StationaryEndFrame-row.StationaryFrame)/16.0).ToString("0.0",CultureInfo.InvariantCulture)+" game-clock seconds":"")+". Last matched position ("+row.X+", "+row.Y+"). "+(row.Site>0?"Recorded owned worksite #"+row.Site+" (first observed at tick "+row.SiteFrame+").":"No owned worksite identity captured.");
    row.Limit="Assignments and orders are observations, not proof of payment, acceptance, a blocked path or continuous inactivity. A missing timer/outcome is unconfirmed, not failed training. Disappearance does not establish death. "+(!q.AiKnown?"Clan control type was not recorded. ":"")+(row.ClockGap?"A clock discontinuity overlaps this journey; elapsed active time is uncertain. ":"")+"Completion requires the assigned identity, expected class and next generation; timer-end handoff is bounded to eight game-clock seconds.";
   }
   return result;
  }
  public static void Apply(ReplayFile f,ReplayAiAnalysis analysis){
   analysis.Journeys=Analyze(f);
   foreach(var row in analysis.Journeys.Where(q=>q.StationarySamples>=3&&q.StationaryEndFrame>=q.StationaryFrame&&q.StationaryEndFrame-q.StationaryFrame>=480).GroupBy(q=>q.Player).SelectMany(g=>g.OrderByDescending(q=>q.StationaryEndFrame-q.StationaryFrame).Take(5))){
    var player=analysis.Players.FirstOrDefault(p=>p.Player==row.Player);if(player==null||!player.IsAi)continue;
    analysis.Findings.Add(new ReplayAiFinding{Player=row.Player,Actor=row.Actor,ActorGeneration=row.Generation,Target=row.SiteFrame<=row.StationaryFrame?row.Site:0,TargetGeneration=row.SiteFrame<=row.StationaryFrame?row.SiteGeneration:0,Frame=row.StationaryFrame,EndFrame=row.StationaryEndFrame,Category="Training trips",Severity="Candidate",Title=row.TimerSeen?"Stationary approach before a later training timer":"Stationary training approach without an observed timer",Evidence=row.Evidence+" Outcome: "+row.Status+".",Limit=row.Limit});
   }
  }
 }
}
