using System;
using System.IO;
using System.Text;
using System.Linq;
using System.Collections.Generic;
using System.Globalization;

namespace WarWindReplayLab {
 public sealed class ReplayCausalContext {
  public uint Id,Frame,Callback,Ordinal,Family,Subject,Operation;
  public bool Paused,Valid=true;
  public string Problem="";
  public uint Generation,SubjectFrame;
  public int Owner=-1,Category=-1,Type=-1,X=-1,Y=-1,Hp=-1,Task=-1,Target=-1;
 }
 public sealed class ReplayCausalRow {
  public uint Kind,Frame,Actor,Action,Target,Tile,Context,Extra,EventIndex;
  public ReplayCausalContext Group;
  public string Problem="";
  public bool Joined {get{return Group!=null&&Group.Valid&&Problem.Length==0;}}
 }
 public sealed class ReplayCausalGate {
  public ReplayCausalRow Row,State;
  public int Player,Operation,Reason;
  public uint RelatedActor,Bank,Basic=UInt32.MaxValue,Scouts=UInt32.MaxValue,Army=UInt32.MaxValue,LeaseOperation=UInt32.MaxValue,Leader=UInt32.MaxValue;
  public string ReasonText="";
 }
 public sealed class ReplayCausalCase {
  public string Id="",Kind="",Confidence="",Title="",Evidence="",Limit="";
  // Exact primary observations supporting this case, not an inferred first..last interval.
  public List<uint> EvidenceGroups=new List<uint>(),EvidenceEvents=new List<uint>();
  public int Player,Actor;
  public uint Generation,FirstGroup,LastGroup,Frame,EndFrame,FirstCallback,LastCallback;
  public int Observations;
 }
 public sealed class ReplayCausalData {
  public bool Available,Complete;
  public List<ReplayCausalContext> Groups=new List<ReplayCausalContext>();
  public List<ReplayCausalRow> Rows=new List<ReplayCausalRow>();
  public List<ReplayCausalGate> Gates=new List<ReplayCausalGate>();
  public List<ReplayCausalCase> Cases=new List<ReplayCausalCase>();
  public List<ReplayCausalCase> AllCases=new List<ReplayCausalCase>();
  public List<string> Issues=new List<string>();
  public int InvalidGroups,OrphanRows,InvalidRows,UnknownFamilies,CaseCountBeforeLimit,OmittedCases;
  public uint FirstCallback,LastCallback;
  public bool CallbackCoverage;
 }
 public static class ReplayAiCausalReport {
  const uint Unknown=UInt32.MaxValue;
  sealed class Entity {public uint Generation,Frame;public int Owner,Category,Type,X,Y,Hp,Task,Target;}
  sealed class Run {public ReplayCausalContext First,Last;public int Player,Actor,Task,X,Y,Count;public uint Generation,Value,Total,EventIndex;public ReplayCausalCase CaseData;public List<ReplayCausalRow> Members=new List<ReplayCausalRow>();}
  static string N(object n){return Convert.ToString(n,CultureInfo.InvariantCulture);}
  static string Maybe(uint n){return n==Unknown?"unavailable":N(n);}
  static int Lo(uint n){return (int)(n&65535);}
  static int Hi(uint n){return (int)(n>>16);}
  static string XY(uint n){return n==Unknown?"unavailable":Lo(n)+","+Hi(n);}
  static string Progress(uint n){return Hi(n)==0||Lo(n)>Hi(n)?"unavailable / inconsistent native timer":"raw remaining/total available";}
  static string Family(uint n){switch(n){case 1:return "production gate";case 2:return "training approach";case 3:return "worker/resource";case 4:return "bank observation";case 5:return "canonical order";case 6:return "native production result";default:return "unknown family "+n;}}
  static string Reason(int n){switch(n){case 0:return "gate currently allows continuation";case 1:return "uncommitted basic-worker reserve (threshold depends on recorded build)";case 2:return "non-Tha'Roon scout composition limit";case 3:return "protected pending training assignment";case 4:return "supplemental planner bank below 1000";case 5:return "supplemental planner combat-unit cap";case 6:return "supplemental planner protected training assignment";case 7:return "supplemental planner basic-worker reserve";case 8:return "owned unit reserved by explicit ally request";case 9:return "Shama caster/warrior composition guard (policy depends on recorded build)";default:return "unknown gate reason "+n;}}
  static string RelatedRole(int reason){return reason==8?"ally-request unit":reason==3||reason==6?"held trainee":"context actor";}
  static string Operation(int op){return op==255?"supplemental planner (operation not selected)":"native operation "+op;}
  static string WorkerReason(uint n){switch(n){case 1:return "explicit cancellation state";case 3:return "worker reserved by another activity";case 4:return "active harvest protected";case 5:return "known depleted anchor";case 6:return "replacement resource selected";case 7:return "no replacement resource selected";case 8:return "delivery task preserved";case 10:return "idle worker given a gathering job";case 11:return "idle recovery found no eligible resource";case 12:return "known gathering job restarted";case 13:return "known job recovery found no eligible resource";case 14:return "AI gathering anchor is in allied headquarters resource district";case 15:return "AI worker redirected from a resource node already assigned to another worker";default:return "unknown helper reason "+n;}}
  static string Csv(params object[] vals){return String.Join(",",vals.Select(v=>"\""+N(v).Replace("\"","\"\"")+"\""));}
  static string Json(string s){var b=new StringBuilder("\"");foreach(char c in s??""){switch(c){case '\\':b.Append("\\\\");break;case '"':b.Append("\\\"");break;case '\r':b.Append("\\r");break;case '\n':b.Append("\\n");break;case '\t':b.Append("\\t");break;default:if(c<32)b.Append("\\u"+((int)c).ToString("x4"));else b.Append(c);break;}}return b.Append('"').ToString();}
  static string Clock(ReplayFile f,uint frame){return TimeSpan.FromSeconds((Math.Max(frame,f.InitialFrame)-f.InitialFrame)/16.0).ToString(@"hh\:mm\:ss");}
  static void Issue(ReplayCausalData d,string issue){if(d.Issues.Count<64)d.Issues.Add(issue);}
  static uint GroupId(ReplayCausalRow r){return r.Kind==1||r.Kind==2||r.Kind==18?(r.Group==null?0:r.Group.Id):r.Kind==26||r.Kind==27?r.Actor:r.Extra;}
  static uint ExpectedFamily(uint kind){return kind==26||kind==27?1u:kind==28?2u:kind==29||kind==30?3u:kind==31?4u:0u;}
  static int Player(ReplayCausalRow r){if(r.Kind==26)return (int)(r.Action&255);if(r.Kind==28)return (int)((r.Action>>8)&255);if(r.Kind==29)return (int)(r.Action&255);if(r.Kind==30)return (int)((r.Action>>8)&255);if(r.Kind==31)return (int)r.Actor;return 0;}
  static void AddEvidence(ReplayCausalCase c,ReplayCausalRow r){c.EvidenceEvents.Add(r.EventIndex);if(c.EvidenceGroups.Count==0||c.EvidenceGroups[c.EvidenceGroups.Count-1]!=r.Group.Id)c.EvidenceGroups.Add(r.Group.Id);}
  static ReplayCausalCase Case(string kind,string confidence,string title,ReplayCausalContext first,ReplayCausalContext last,int player,int actor,uint generation,int count,string evidence,string limit,IEnumerable<ReplayCausalRow> rows=null){var c=new ReplayCausalCase{Kind=kind,Confidence=confidence,Title=title,FirstGroup=first.Id,LastGroup=last.Id,Frame=first.Frame,EndFrame=last.Frame,FirstCallback=first.Callback,LastCallback=last.Callback,Player=player,Actor=actor,Generation=generation,Observations=count,Evidence=evidence,Limit=limit};if(rows!=null)foreach(var r in rows)AddEvidence(c,r);return c;}
  public static ReplayCausalData Analyze(ReplayFile f){
   if(f==null)throw new ArgumentNullException("f");if(f.Events==null||f.Events.Length%32!=0)throw new InvalidDataException("Invalid diagnostic event buffer.");
   var d=new ReplayCausalData{Available=f.Format>=7,Complete=f.Complete};if(!d.Available)return d;
   var contexts=new Dictionary<uint,ReplayCausalContext>();var entities=new Dictionary<int,Entity>();uint priorId=0,priorOrdinal=0,priorCallback=0;bool first=true;ReplayCausalContext adjacent=null;
   for(int i=0;i<f.Events.Length/32;i++){
    uint k=f.U(i,0),frame=f.U(i,1),a=f.U(i,2),v=f.U(i,3),target=f.U(i,4),tile=f.U(i,5),context=f.U(i,6),extra=f.U(i,7);
    if(adjacent!=null){bool matched=adjacent.Frame==frame&&a==adjacent.Subject&&((adjacent.Family==5&&(k==1||k==2)&&context==1&&v==adjacent.Operation)||(adjacent.Family==6&&k==18&&(v&65535)==adjacent.Operation));if(matched)d.Rows.Add(new ReplayCausalRow{Kind=k,Frame=frame,Actor=a,Action=v,Target=target,Tile=tile,Context=context,Extra=extra,EventIndex=(uint)i,Group=adjacent});else{adjacent.Valid=false;adjacent.Problem="matching adjacent order/native-result payload unavailable";}adjacent=null;}
    if(k==7&&a>0&&a<2048){if((v&1)==0)entities.Remove((int)a);else entities[(int)a]=new Entity{Owner=(int)(v>>24),Category=(int)((v>>16)&255),Type=(int)((v>>8)&255),X=Lo(tile),Y=Hi(tile),Hp=Lo(context),Task=Hi(context),Target=(int)target,Generation=extra,Frame=frame};}
    if(k==25){
     var g=new ReplayCausalContext{Id=a,Frame=frame,Callback=v,Ordinal=target,Family=tile&65535,Paused=(tile&0x10000)!=0,Subject=context,Operation=extra};
     if(g.Id==0){g.Valid=false;g.Problem="zero observation-group ID";}
     if(g.Ordinal!=(uint)i){g.Valid=false;g.Problem="event ordinal does not match serialized event index";}
     if(g.Family<1||g.Family>6){g.Valid=false;g.Problem="unknown causal family";d.UnknownFamilies++;}
     if((g.Family==1||g.Family==4||g.Family==6)&&(g.Subject<1||g.Subject>8)){g.Valid=false;g.Problem="invalid player subject";}
     if((g.Family==2||g.Family==3||g.Family==5)&&(g.Subject<1||g.Subject>=2048)){g.Valid=false;g.Problem="invalid unit subject";}
     if(!first&&(g.Id<=priorId||g.Ordinal<=priorOrdinal||g.Callback<priorCallback)){g.Valid=false;g.Problem="non-monotonic ID, event ordinal or work-callback counter";}
     if(!first&&g.Id>priorId&&g.Id-priorId>1)Issue(d,"Observation-group ID gap "+priorId+".."+g.Id+": omitted context evidence unavailable; intervening activity is unknown.");
     ReplayCausalContext old;if(contexts.TryGetValue(g.Id,out old)){old.Valid=false;old.Problem="duplicate observation-group ID";g.Valid=false;g.Problem="duplicate observation-group ID";}else contexts[g.Id]=g;
     if(g.Family==2||g.Family==3||g.Family==5){Entity e;if(entities.TryGetValue((int)g.Subject,out e)&&(e.Category==2||g.Family==5)){g.Generation=e.Generation;g.SubjectFrame=e.Frame;g.Owner=e.Owner;g.Category=e.Category;g.Type=e.Type;g.X=e.X;g.Y=e.Y;g.Hp=e.Hp;g.Task=e.Task;g.Target=e.Target;}}
     d.Groups.Add(g);if(g.Valid){if(!d.CallbackCoverage){d.FirstCallback=g.Callback;d.CallbackCoverage=true;}d.LastCallback=g.Callback;}
     if(g.Family==5||g.Family==6)adjacent=g;priorId=Math.Max(priorId,g.Id);priorOrdinal=Math.Max(priorOrdinal,g.Ordinal);priorCallback=Math.Max(priorCallback,g.Callback);first=false;continue;
    }
    if(k<26||k>31)continue;
    var r=new ReplayCausalRow{Kind=k,Frame=frame,Actor=a,Action=v,Target=target,Tile=tile,Context=context,Extra=extra,EventIndex=(uint)i};ReplayCausalContext group;
    if(!contexts.TryGetValue(GroupId(r),out group)){r.Problem="context not recorded before payload";}
    else{r.Group=group;if(group.Frame!=frame)r.Problem="payload/context frame mismatch";else if(group.Family!=ExpectedFamily(k))r.Problem="payload/context family mismatch";else if((k==28||k==29||k==30)&&group.Subject!=a)r.Problem="payload/context unit subject mismatch";else if(k==31&&group.Subject!=a)r.Problem="payload/context player subject mismatch";}
    if(k==26){int player=(int)(v&255),op=(int)((v>>8)&255),reason=(int)(v>>16);bool validOp=op<48||(op==255&&(reason==0||reason==4||reason==5||reason==6));if(player<1||player>8||!validOp||reason>8||target>=2048)r.Problem="invalid production-gate fields";else if(r.Group!=null&&(r.Group.Subject!=(uint)player||r.Group.Operation!=(uint)op))r.Problem="gate context does not match player/operation";}
    if(k==27&&((v!=Unknown&&v>=2048)||(target!=Unknown&&target>=2048)||(tile!=Unknown&&tile>=2048)||(context!=Unknown&&context>=48)||(extra!=Unknown&&extra>1)))r.Problem="invalid gate-state fields";
    if(k==28&&(v&255)>2)r.Problem="unknown approach subtype";
    if(k==29&&(v&255)<1||k==29&&(v&255)>8)r.Problem="invalid worker owner";
    if(k==30&&((v&255)>3||((v>>8)&255)<1||((v>>8)&255)>8||((v>>16)&255)>2))r.Problem="invalid resource observation fields";
    if(k==31&&(a<1||a>8||v>2||(v==0&&target!=tile)||(v==1&&(tile<=target||context!=tile-target))||(v==2&&(tile>=target||context!=target-tile))))r.Problem="invalid bank baseline/delta arithmetic";
    d.Rows.Add(r);
   }
   if(adjacent!=null){adjacent.Valid=false;adjacent.Problem="context ends without adjacent payload";}
   foreach(var pair in d.Rows.Where(r=>r.Group!=null).GroupBy(GroupId)){
    var rows=pair.ToList();if(rows.Count(r=>r.Kind==26)>1)foreach(var r in rows.Where(r=>r.Kind==26))r.Problem="duplicate gate decision payload";
    if(rows.Any(r=>r.Kind==27)&&!rows.Any(r=>r.Kind==26))foreach(var r in rows.Where(r=>r.Kind==27))r.Problem="gate state has no decision payload";
    if(rows.Count(r=>r.Kind==28&&(r.Action&255)==0)>1)foreach(var r in rows.Where(r=>r.Kind==28))r.Problem="duplicate approach base payload";
    if(rows.Count(r=>r.Kind==31)>1)foreach(var r in rows.Where(r=>r.Kind==31))r.Problem="duplicate bank payload";
   }
   d.InvalidGroups=d.Groups.Count(g=>!g.Valid);d.OrphanRows=d.Rows.Count(r=>r.Group==null);d.InvalidRows=d.Rows.Count(r=>!r.Joined);
   var validContexts=d.Groups.Where(g=>g.Valid).ToList();d.Available=validContexts.Count>0;d.CallbackCoverage=validContexts.Count>0;d.FirstCallback=d.CallbackCoverage?validContexts[0].Callback:0;d.LastCallback=d.CallbackCoverage?validContexts[validContexts.Count-1].Callback:0;
   var joinedPayloads=d.Rows.Where(r=>r.Joined).GroupBy(GroupId).ToDictionary(g=>g.Key,g=>g.ToList());foreach(var g in validContexts){List<ReplayCausalRow> payloads;if(!joinedPayloads.TryGetValue(g.Id,out payloads))payloads=new List<ReplayCausalRow>();if(payloads.Count==0)Issue(d,"Group "+g.Id+": payload unavailable; the observation may end mid-group. Missing timer/resource subtypes are not evidence of absent work or resources.");if(g.Family==2&&!payloads.Any(r=>r.Kind==28&&(r.Action&255)==0))Issue(d,"Group "+g.Id+": training approach base unavailable; no path, timer or occupancy conclusion is possible.");}
   foreach(var r in d.Rows.Where(r=>!r.Joined))Issue(d,"Kind "+r.Kind+" at tick "+r.Frame+": "+(r.Problem.Length>0?r.Problem:r.Group.Problem));
   foreach(var g in d.Groups.Where(g=>!g.Valid))Issue(d,"Context "+g.Id+": "+g.Problem);
   var gateStates=d.Rows.Where(r=>r.Kind==27&&r.Joined).GroupBy(GroupId).ToDictionary(g=>g.Key,g=>g.ToList());
   foreach(var r in d.Rows.Where(r=>r.Kind==26&&r.Joined)){
    var gate=new ReplayCausalGate{Row=r,Player=(int)(r.Action&255),Operation=(int)((r.Action>>8)&255),Reason=(int)(r.Action>>16),RelatedActor=r.Target,Bank=r.Tile};gate.ReasonText=Reason(gate.Reason);List<ReplayCausalRow> states;
    if(gateStates.TryGetValue(GroupId(r),out states)&&states.Count==1){var state=states[0];gate.State=state;gate.Basic=state.Action;gate.Scouts=state.Target;gate.Army=state.Tile;gate.LeaseOperation=state.Context;gate.Leader=state.Extra;}else Issue(d,"Gate group "+GroupId(r)+": state payload missing or duplicated; counts remain unavailable.");d.Gates.Add(gate);
   }
   BuildCases(f,d);return d;
  }
  static void AddBreak(Dictionary<int,List<uint>> breaks,int actor,uint index){if(actor<1||actor>=2048)return;List<uint> list;if(!breaks.TryGetValue(actor,out list)){list=new List<uint>();breaks[actor]=list;}if(list.Count==0||list[list.Count-1]!=index)list.Add(index);}
  static bool Broken(Dictionary<int,List<uint>> breaks,int actor,uint first,uint last){List<uint> list;if(!breaks.TryGetValue(actor,out list))return false;int n=list.BinarySearch(first);n=n<0?~n:n+1;return n<list.Count&&list[n]<last;}
  static void BuildCases(ReplayFile f,ReplayCausalData d){
   var trainingBreaks=new Dictionary<int,List<uint>>();var harvestBreaks=new Dictionary<int,List<uint>>();
   for(int i=0;i<f.Events.Length/32;i++){uint k=f.U(i,0),a=f.U(i,2),v=f.U(i,3),c=f.U(i,6);if(k==7){int task=(int)(c>>16);if((v&1)==0||task<25||task>28)AddBreak(trainingBreaks,(int)a,(uint)i);if((v&1)==0||(task!=7&&task!=8))AddBreak(harvestBreaks,(int)a,(uint)i);}if((k==1||k==2)&&c==1){AddBreak(trainingBreaks,(int)a,(uint)i);AddBreak(harvestBreaks,(int)a,(uint)i);}if(k==18&&((v>>8)&255)==2)AddBreak(trainingBreaks,(int)f.U(i,4),(uint)i);}
   foreach(var group in d.Gates.Where(g=>g.Reason>0).GroupBy(g=>g.Player+":"+g.Operation+":"+g.Reason)){
    var rows=group.ToList();var first=rows[0];var last=rows[rows.Count-1];d.Cases.Add(Case("production veto","Observed","Production withheld: "+first.ReasonText,first.Row.Group,last.Row.Group,first.Player,(int)last.RelatedActor,0,rows.Count,rows.Count+" recorded state observations for "+Operation(first.Operation)+". Last state: uncommitted basic workers "+Maybe(last.Basic)+", scouts "+Maybe(last.Scouts)+", combat units "+Maybe(last.Army)+", bank "+last.Bank+", related actor "+last.RelatedActor+" ("+RelatedRole(last.Reason)+"), held operation "+Maybe(last.LeaseOperation)+".","This is the mod's explicit production-gate reason. Transition-based observations are not the number of attempted orders, paid failures or the time continuously blocked. Other native planner refusal reasons remain outside this field.",rows.Select(x=>x.Row)));
   }
   foreach(var group in d.Rows.Where(r=>r.Joined&&r.Kind==18&&r.Target==0&&((r.Action>>8)&255)==1&&(r.Action>>16)==0).GroupBy(r=>r.Actor+":"+(r.Action&255))){var rows=group.ToList();if(rows.Count<3)continue;var first=rows[0];var last=rows[rows.Count-1];d.Cases.Add(Case("native eligibility gap","Observed","Native eligibility returned zero with no captured blocker",first.Group,last.Group,(int)last.Actor,0,0,rows.Count,rows.Count+" native eligibility result observations returned zero for operation "+(last.Action&255)+" while the necessary-condition flags were zero.","Zero necessary-condition flags do not establish that funds, reservations, facilities or a candidate were usable. The uninstrumented native branch remains unknown. This is not evidence of payment or a failed paid order.",rows));}
   foreach(var group in d.Rows.Where(r=>r.Joined&&r.Kind==18&&r.Target==0&&((r.Action>>8)&255)==2).GroupBy(r=>r.Actor+":"+(r.Action&255))){var rows=group.ToList();if(rows.Count<3)continue;var first=rows[0];var last=rows[rows.Count-1];d.Cases.Add(Case("native dispatch gap","Observed","Native dispatch returned no selected actor",first.Group,last.Group,(int)last.Actor,0,0,rows.Count,rows.Count+" native dispatch result observations had actor zero for operation "+(last.Action&255)+".","A dispatcher returning no actor does not identify why selection was rejected and does not prove a payment, an accepted order or a failed paid action. Group IDs identify observations, not persistent attempts.",rows));}
   var trainingRuns=new Dictionary<string,Run>();
   foreach(var r in d.Rows.Where(r=>r.Joined&&r.Kind==28&&(r.Action&255)==0)){
    var g=r.Group;int owner=Player(r),task=(int)((r.Action>>16)&255),flags=(int)(r.Action>>24);string key=r.Actor+":"+g.Generation;Run run;
    if(g.Generation==0||owner<1||owner>8||task<25||task>28||(flags&12)!=0||r.Tile==Unknown){trainingRuns.Remove(key);continue;}
    if(!trainingRuns.TryGetValue(key,out run)||run.Player!=owner||run.Task!=task||run.X!=Lo(r.Tile)||run.Y!=Hi(r.Tile)||g.Callback<=run.Last.Callback||Broken(trainingBreaks,(int)r.Actor,run.EventIndex,r.EventIndex)){run=new Run{First=g,Last=g,Player=owner,Actor=(int)r.Actor,Task=task,X=Lo(r.Tile),Y=Hi(r.Tile),Generation=g.Generation,Count=1,EventIndex=r.EventIndex};run.Members.Add(r);trainingRuns[key]=run;}else{run.Last=g;run.Count++;run.EventIndex=r.EventIndex;run.Members.Add(r);}
    if(run.Count>=3&&run.Last.Callback>=run.First.Callback&&run.Last.Callback-run.First.Callback>=480){var c=run.CaseData;if(c==null){c=Case("stationary training","Candidate","Repeated stationary training approach",run.First,run.Last,owner,run.Actor,run.Generation,run.Count,"","",run.Members);run.CaseData=c;d.Cases.Add(c);}else AddEvidence(c,r);c.LastGroup=g.Id;c.EndFrame=g.Frame;c.LastCallback=g.Callback;c.Observations=run.Count;c.Evidence=run.Count+" sampled approach observations retain position ("+run.X+", "+run.Y+") and training task "+task+" over "+(g.Callback-run.First.Callback)+" actual work callbacks. No active kind-12 timer/completion-pending bit was reported in this sequence.";c.Limit="Stationary observations do not prove an impassable route, blocked entrance, paid training or continuous inactivity. Nearby-occupant payloads are observations, not proven blockers. Native coordinate fields and path-presence flags do not identify a complete route. Callback counts are not converted into wall-clock seconds. Unobserved state between probes can differ.";}
   }
   foreach(var group in d.Rows.Where(r=>r.Joined&&r.Kind==30&&(r.Action&255)==0&&r.Context!=Unknown&&r.Tile!=Unknown&&((r.Action>>16)&255)>=1&&((r.Action>>16)&255)<=2&&(r.Action>>24&1)!=0&&(r.Action>>24&4)!=0&&(r.Action>>24&2)==0).GroupBy(r=>r.Actor+":"+r.Group.Generation+":"+((r.Action>>16)&255)+":"+r.Tile)){
    var rows=group.ToList();var first=rows[0];var last=rows[rows.Count-1];d.Cases.Add(Case("resource presence","Observed","Explicit gathering anchor does not match the expected resource",first.Group,last.Group,Player(last),(int)last.Actor,last.Group.Generation,rows.Count,rows.Count+" observations of resource kind "+((last.Action>>16)&255)+" at coordinate "+XY(last.Tile)+" report no matching resource. Last raw tile: "+(last.Context==Unknown?"unavailable":"0x"+last.Context.ToString("X8"))+".","This is resource presence at an explicitly recorded anchor, not a verified remaining-resource quantity. It does not prove the clan had vision of depletion, that the worker revisited it, or why the native gathering job stopped.",rows));
   }
   // Two distinct workers with active native harvest timers on one explicit,
   // visible node in the same simulation frame are direct contention evidence.
   // Do not merge merely nearby approach positions or unknown fallback anchors.
   foreach(var group in d.Rows.Where(r=>r.Joined&&r.Kind==30&&(r.Action&255)==1&&r.Tile!=Unknown&&r.Context!=Unknown&&((r.Action>>16)&255)>=1&&((r.Action>>16)&255)<=2&&(r.Action>>24&7)==7&&(r.Context>>16)>0)
    .GroupBy(r=>r.Frame+":"+Player(r)+":"+((r.Action>>16)&255)+":"+r.Tile)){
    var rows=group.GroupBy(r=>r.Actor+":"+r.Group.Generation).Select(g=>g.OrderBy(r=>r.EventIndex).First()).OrderBy(r=>r.Actor).ToList();if(rows.Count<2)continue;
    var first=rows[0];var last=rows[rows.Count-1];int owner=Player(first),kind=(int)((first.Action>>16)&255);
    d.Cases.Add(Case("worker resource contention","Observed","Multiple workers harvested the same resource node simultaneously",first.Group,last.Group,owner,(int)first.Actor,first.Group.Generation,rows.Count,
     rows.Count+" hired workers owned by P"+owner+" have active native harvest timers for resource kind "+kind+" at explicit node "+XY(first.Tile)+" in the same recorded simulation frame.",
     "This confirms simultaneous gathering assignments at one node; it does not quantify lost income or prove the node could only serve one worker. Repeated detections across frames show persistence. Inspect the matched worker identities and resource state before drawing efficiency conclusions.",rows));
   }
   // Catch the actionable collision one step earlier: a worker can be sent to
   // a tile while another worker already has a live harvest timer there. The
   // second worker may still be approaching, so this is an assignment overlap,
   // not a claim of simultaneous harvesting.
   var anchors=d.Rows.Where(r=>r.Joined&&r.Kind==30&&(r.Action&255)==2&&r.Tile!=Unknown&&((r.Action>>24)&1)!=0&&((r.Action>>16)&255)>=1&&((r.Action>>16)&255)<=2)
    .GroupBy(r=>r.Frame+":"+Player(r)+":"+((r.Action>>16)&255)).ToDictionary(g=>g.Key,g=>g.ToList());
   var activeHarvests=d.Rows.Where(r=>r.Joined&&r.Kind==30&&(r.Action&255)==1&&r.Tile!=Unknown&&r.Context!=Unknown&&((r.Action>>16)&255)>=1&&((r.Action>>16)&255)<=2&&(r.Context>>16)>0)
    .GroupBy(r=>r.Frame+":"+Player(r)+":"+((r.Action>>16)&255)).ToDictionary(g=>g.Key,g=>g.GroupBy(x=>x.Actor+":"+x.Group.Generation).Select(x=>x.First()).ToList());
   var overlapCases=new Dictionary<string,List<ReplayCausalRow>>();var overlapFrames=new Dictionary<string,HashSet<uint>>();var overlapMeta=new Dictionary<string,string>();
   foreach(var pair in anchors){List<ReplayCausalRow> timers;if(!activeHarvests.TryGetValue(pair.Key,out timers))continue;var assigned=pair.Value.GroupBy(r=>r.Actor+":"+r.Group.Generation).Select(g=>g.First()).ToList();
    foreach(var timer in timers)foreach(var order in assigned){if(timer.Actor==order.Actor&&timer.Group.Generation==order.Group.Generation)continue;int dx=Math.Abs(Lo(timer.Tile)-Lo(order.Tile)),dy=Math.Abs(Hi(timer.Tile)-Hi(order.Tile));if(dx>1||dy>1)continue;
     bool exact=dx==0&&dy==0;string firstIdentity=timer.Actor+"/g"+timer.Group.Generation,secondIdentity=order.Actor+"/g"+order.Group.Generation;string a=String.CompareOrdinal(firstIdentity,secondIdentity)<=0?firstIdentity:secondIdentity,b=String.CompareOrdinal(firstIdentity,secondIdentity)<=0?secondIdentity:firstIdentity;
     string key=Player(timer)+":"+((timer.Action>>16)&255)+":"+a+":"+b+":"+XY(timer.Tile)+":"+XY(order.Tile);List<ReplayCausalRow> rows;if(!overlapCases.TryGetValue(key,out rows)){rows=new List<ReplayCausalRow>();overlapCases[key]=rows;overlapFrames[key]=new HashSet<uint>();overlapMeta[key]=exact?"same tile":"neighboring tiles";}
     if(overlapFrames[key].Add(timer.Frame)){rows.Add(timer);rows.Add(order);overlapMeta[key]=exact?"same tile":"neighboring tiles";}
    }
   }
    foreach(var pair in overlapCases){var rows=pair.Value.OrderBy(r=>r.EventIndex).ToList();if(rows.Count<2)continue;var first=rows[0];var last=rows[rows.Count-1];string distance=overlapMeta[pair.Key],resource=((first.Action>>16)&255)==1?"wood":"crystal";d.Cases.Add(Case("worker resource assignment overlap","Observed","Worker assigned to a resource tile already being harvested",first.Group,last.Group,Player(first),(int)last.Actor,last.Group.Generation,overlapFrames[pair.Key].Count,
     "Across "+overlapFrames[pair.Key].Count+" sampled ticks, hired workers #"+rows.Where(r=>(r.Action&255)==2).Select(r=>r.Actor+"/g"+r.Group.Generation).Distinct().Aggregate((x,y)=>x+", "+y)+" had explicit "+resource+" assignments on the "+distance+" of a tile with another worker's active native harvest timer. The assignment and active timer were recorded at matching ticks.",
     "This confirms an overlapping explicit assignment while a native harvest timer was active. The assigned worker may have been travelling; it does not prove both workers harvested simultaneously or quantify lost income. Adjacent tiles may be separate native resource objects. Check the worker identities, order and timer payloads before changing strategy.",rows));
   }
   foreach(var group in d.Rows.Where(r=>r.Joined&&r.Kind==30&&(r.Action&255)==3&&(r.Target==5||r.Target==7||r.Target==11||r.Target==13||r.Target==15)).GroupBy(r=>r.Actor+":"+r.Group.Generation+":"+r.Target)){
    var rows=group.ToList();var first=rows[0];var last=rows[rows.Count-1];d.Cases.Add(Case("worker recovery","Observed","Recovery helper: "+WorkerReason(last.Target),first.Group,last.Group,Player(last),(int)last.Actor,last.Group.Generation,rows.Count,rows.Count+" recorded helper-branch observations; reason "+last.Target+". Last coordinate argument "+XY(last.Tile)+".","This names the recorded helper branch, not an unrecorded native refusal. No eligible replacement among the helper's checked candidates does not prove that the whole map lacks resources. Selection or an issued gathering order does not establish successful arrival, harvesting or delivery.",rows));
   }
   var harvestRuns=new Dictionary<string,Run>();
   foreach(var r in d.Rows.Where(r=>r.Joined&&(r.Kind==29||r.Kind==30))){
    var g=r.Group;if(g.Generation==0)continue;string actorKey=r.Actor+":"+g.Generation+":";
    if(r.Kind==29){int task=(int)((r.Action>>8)&255),flags=(int)(r.Action>>16);if((task!=7&&task!=8)||(flags&4)==0||(flags&16)!=0)foreach(string old in harvestRuns.Keys.Where(x=>x.StartsWith(actorKey,StringComparison.Ordinal)).ToArray())harvestRuns.Remove(old);continue;}
    if((r.Action&255)!=1)continue;string key=actorKey+((r.Action>>16)&255);Run run;uint remaining=r.Context&65535,total=r.Context>>16;
    if(total==0||remaining>total){harvestRuns.Remove(key);Issue(d,"Group "+g.Id+": harvest timer progress unavailable/inconsistent ("+remaining+"/"+total+"); raw values retained.");continue;}
    if(!harvestRuns.TryGetValue(key,out run)||run.Value!=remaining||run.Total!=total||run.X!=Lo(r.Tile)||run.Y!=Hi(r.Tile)||g.Callback<=run.Last.Callback||Broken(harvestBreaks,(int)r.Actor,run.EventIndex,r.EventIndex)){run=new Run{First=g,Last=g,Actor=(int)r.Actor,Player=Player(r),Generation=g.Generation,Value=remaining,Total=total,Count=1,EventIndex=r.EventIndex,X=Lo(r.Tile),Y=Hi(r.Tile)};run.Members.Add(r);harvestRuns[key]=run;}else{run.Last=g;run.Count++;run.EventIndex=r.EventIndex;run.Members.Add(r);}
    if(run.Count>=3&&g.Callback-run.First.Callback>=480){var c=run.CaseData;if(c==null){c=Case("harvest progress","Candidate","Repeated unchanged sampled harvest timer",run.First,g,run.Player,run.Actor,run.Generation,run.Count,"","",run.Members);run.CaseData=c;d.Cases.Add(c);}else AddEvidence(c,r);c.LastGroup=g.Id;c.EndFrame=g.Frame;c.LastCallback=g.Callback;c.Observations=run.Count;c.Evidence=run.Count+" sampled timer observations retain remaining/total "+remaining+"/"+total+" over "+(g.Callback-run.First.Callback)+" work callbacks.";c.Limit="Equal sampled timer values may represent separate repeated timer cycles. This does not prove zero harvesting or lost income. Cargo fields are raw native references/slots, not verified quantities; bank deltas are net observations. Inspect resource, worker and bank payloads together.";}
   }
   d.AllCases=d.Cases.OrderBy(c=>c.Frame).ThenBy(c=>c.Player).ThenBy(c=>c.Actor).ThenBy(c=>c.Kind,StringComparer.Ordinal).ThenBy(c=>c.Title,StringComparer.Ordinal).ThenBy(c=>c.FirstGroup).ThenBy(c=>c.LastGroup).ToList();for(int i=0;i<d.AllCases.Count;i++)d.AllCases[i].Id="causal-"+(i+1).ToString("D6",CultureInfo.InvariantCulture);d.CaseCountBeforeLimit=d.AllCases.Count;d.Cases=d.AllCases.GroupBy(c=>c.Kind).SelectMany(g=>g.OrderByDescending(c=>c.Observations).ThenBy(c=>c.Player).ThenBy(c=>c.Frame).Take(16)).OrderBy(c=>c.Confidence=="Observed"?0:1).ThenBy(c=>c.Player).ThenBy(c=>c.Frame).Take(128).ToList();d.OmittedCases=d.CaseCountBeforeLimit-d.Cases.Count;
  }
  static string Text(ReplayFile f,ReplayCausalData d){
   var s=new StringBuilder("AI CAUSAL DIAGNOSTICS\r\n\r\n");s.AppendLine("Recording complete: "+f.Complete+"; event format "+f.Format+".");
   if(!d.Available){s.AppendLine(f.Format<7?"Causal channels unavailable: this recording predates format 7. Missing production veto, approach, resource and bank-ledger fields are unavailable, not zero activity. Existing observation reports remain usable.":"Causal evidence unavailable: this format supports the channels, but no valid observation contexts were captured. This is unavailable evidence, not zero AI activity.");foreach(string issue in d.Issues)s.AppendLine(issue);return s.ToString();}
   s.AppendLine(d.Groups.Count+" observation contexts; "+d.Rows.Count+" payloads; "+d.InvalidGroups+" invalid contexts; "+d.InvalidRows+" unjoined/invalid payloads. "+(d.CallbackCoverage?"Recorded callback range "+d.FirstCallback+".."+d.LastCallback+".":"No valid callback coverage recorded."));
   s.AppendLine("Observation-group IDs join a context to its payloads; they are not persistent production-attempt IDs. Event ordinal preserves order during tactical pause. Work-callback spans do not equal game-clock or wall-clock seconds. Work probes can include human and computer clans; their presence does not establish an autonomous AI choice. No new diagnostic data feeds AI decisions.");
   if(!f.Complete)s.AppendLine("Incomplete/recovery recording: the tail and final outcomes may be absent.");
   if(d.Groups.Count==0)s.AppendLine("Format supports causal diagnostics but no contexts were captured. Do not interpret empty channels as successful or inactive AI.");
   s.AppendLine("\r\nPRODUCTION GATE OBSERVATIONS");foreach(var group in d.Gates.GroupBy(g=>g.Player+":"+g.Operation+":"+g.Reason)){var last=group.Last();s.AppendLine("P"+last.Player+" "+Operation(last.Operation)+": "+last.ReasonText+"; recorded transitions "+group.Count()+"; last group "+last.Row.Group.Id+"; basics "+Maybe(last.Basic)+", scouts "+Maybe(last.Scouts)+", army "+Maybe(last.Army)+", bank "+last.Bank+".");}
   s.AppendLine("These are changed-state observations, not counts of failed or paid attempts. An allowed transition does not confirm later native dispatch.");
   s.AppendLine("\r\nWORKER RECOVERY BRANCHES");foreach(var group in d.Rows.Where(r=>r.Joined&&r.Kind==30&&(r.Action&255)==3).GroupBy(r=>Player(r)+":"+r.Target)){var last=group.Last();s.AppendLine("P"+Player(last)+": "+WorkerReason(last.Target)+"; "+group.Count()+" changed-state observations; last group "+last.Group.Id+".");}
   s.AppendLine("\r\nBANK OBSERVATIONS");foreach(var group in d.Rows.Where(r=>r.Joined&&r.Kind==31).GroupBy(r=>r.Actor)){
    long up=0,down=0;uint prior=0;bool have=false,continuous=true;foreach(var r in group){if(r.Action==0){if(have)continuous=false;prior=r.Tile;have=true;continue;}if(!have||r.Target!=prior)continuous=false;if(r.Action==1)up+=r.Context;else if(r.Action==2)down+=r.Context;prior=r.Tile;have=true;}s.AppendLine("P"+group.Key+": "+group.Count()+" baseline/change observations; positive net intervals "+up+", negative net intervals "+down+"; last observed bank "+prior+"; sequence "+(continuous?"continuous across captured baselines/deltas":"incomplete or discontinuous")+".");}
   s.AppendLine("Bank increases/decreases are sampled NET changes, not a classified income/spending ledger. Multiple payments, deliveries or scripts may occur between observations. No payment source is invented.");
   s.AppendLine("\r\nFOCUSED CASES");s.AppendLine(d.Cases.Count+" focused case summaries; "+d.OmittedCases+" omitted from this text by the per-kind/list limit. All "+d.AllCases.Count+" cases and exact primary evidence references remain in -ai-cases.json and -ai-case-index.csv. Detailed causal CSV rows remain available.");foreach(var c in d.Cases){s.AppendLine("["+c.Confidence+"] "+c.Id+" P"+c.Player+" "+Clock(f,c.Frame)+" - "+c.Title+" | groups "+c.FirstGroup+".."+c.LastGroup+" | callbacks "+c.FirstCallback+".."+c.LastCallback);s.AppendLine("Evidence: "+c.Evidence);s.AppendLine("Limit: "+c.Limit);}
   s.AppendLine("\r\nCOVERAGE / INTERPRETATION");foreach(string issue in d.Issues)s.AppendLine(issue);s.AppendLine("Resource tile values remain raw. Remaining resource quantities and cargo amounts are not decoded. Timer total zero or remaining above total is unavailable/inconsistent progress, not failed work. A nearby unit is not automatically a blocker; a missing path pointer is not a native path failure. Cases are fact bundles for focused tests, not executable saves, complete RNG state or deterministic replay.");return s.ToString();
  }
  static void ContextColumns(StreamWriter w,ReplayCausalRow r,string fields){var g=r.Joined?r.Group:null;w.WriteLine(Csv(r.Kind,r.Frame,g==null?"unavailable":N(g.Id),g==null?"unavailable":N(g.Callback),g==null?"unavailable":N(g.Ordinal),r.EventIndex,g==null?"unavailable":Family(g.Family),g==null?"unavailable":N(g.Subject),g==null?"unavailable":N(g.Operation),g==null?"unavailable":N(g.Paused),g==null?"unavailable":N(g.Generation),r.Actor,r.Action,r.Target,r.Tile,r.Context,r.Extra,r.Joined?"joined":"unjoined",r.Problem.Length>0?r.Problem:r.Group!=null&&!r.Group.Valid?r.Group.Problem:"",fields));}
  static string Bit(uint flags,uint bit){return (flags&bit)!=0?"true":"false";}
  static object Coordinate(uint packed,bool x){return packed==Unknown?(object)"unavailable":x?Lo(packed):Hi(packed);}
  static void WriteWorkTables(ReplayCausalData d,string stem){
   using(var w=new StreamWriter(stem+"-ai-observation-contexts.csv",false,Encoding.UTF8)){
    w.WriteLine("group_id,tick,work_callbacks,event_ordinal,family_code,family,subject,operation,paused,valid,problem,last_entity_generation,last_entity_tick,last_entity_owner,last_entity_category,last_entity_type,last_entity_x,last_entity_y,last_entity_hp,last_entity_task,last_entity_target");
    foreach(var g in d.Groups)w.WriteLine(Csv(g.Id,g.Frame,g.Callback,g.Ordinal,g.Family,Family(g.Family),g.Subject,g.Operation,g.Paused,g.Valid,g.Problem,g.Generation==0?"unavailable":N(g.Generation),g.Generation==0?"unavailable":N(g.SubjectFrame),g.Owner<0?"unavailable":N(g.Owner),g.Category<0?"unavailable":N(g.Category),g.Type<0?"unavailable":N(g.Type),g.X<0?"unavailable":N(g.X),g.Y<0?"unavailable":N(g.Y),g.Hp<0?"unavailable":N(g.Hp),g.Task<0?"unavailable":N(g.Task),g.Target<0?"unavailable":N(g.Target)));
   }
   using(var w=new StreamWriter(stem+"-ai-training-approaches.csv",false,Encoding.UTF8)){
    w.WriteLine("tick,group_id,work_callbacks,event_ordinal,trainee,trainee_generation,subtype,payload_owner,payload_task,flags_raw,target_or_occupant,position_x,position_y,coordinate_argument_x,coordinate_argument_y,coordinate_source,path_word4_present,path_word8_present,active_training_timer,training_completion_pending,next_path_step,remaining_ticks,total_ticks,timer_progress,occupant_identity_raw,interpretation");
    foreach(var r in d.Rows.Where(r=>r.Joined&&r.Kind==28)){
     int sub=(int)(r.Action&255);uint flags=r.Action>>24;
     w.WriteLine(Csv(r.Frame,r.Group.Id,r.Group.Callback,r.Group.Ordinal,r.Actor,r.Group.Generation==0?"unavailable":N(r.Group.Generation),sub,Player(r),(r.Action>>16)&255,flags,r.Target,sub==2?"unavailable":Coordinate(r.Tile,true),sub==2?"unavailable":Coordinate(r.Tile,false),sub==0?Coordinate(r.Context,true):"unavailable",sub==0?Coordinate(r.Context,false):"unavailable",sub==0?((flags&64)!=0?"recorded training order":"native Unit+12/+14 fields"):"unavailable",sub==0?Bit(flags,1):"unavailable",sub==0?Bit(flags,2):"unavailable",sub==0?Bit(flags,4):"unavailable",sub==0?Bit(flags,8):"unavailable","unavailable",sub==2?N(r.Tile&65535):"unavailable",sub==2?N(r.Tile>>16):"unavailable",sub==2?Progress(r.Tile):"unavailable",sub==1?"0x"+r.Context.ToString("X8"):"unavailable",sub==1?"nearby occupant; not proven blocker":sub==2?"native timer observation":"coordinate/path-presence observation; not path-result proof"));
    }
   }
   using(var w=new StreamWriter(stem+"-ai-worker-probes.csv",false,Encoding.UTF8)){
    w.WriteLine("tick,group_id,work_callbacks,event_ordinal,worker,generation,owner,task,position_x,position_y,current_target,flags_raw,path_word4_present,path_word8_present,active_harvest_timer,native_object_flag2,harvest_completion_pending,cargo22_raw,cargo24_raw,cargo_amount");
    foreach(var r in d.Rows.Where(r=>r.Joined&&r.Kind==29)){uint flags=r.Action>>16;w.WriteLine(Csv(r.Frame,r.Group.Id,r.Group.Callback,r.Group.Ordinal,r.Actor,r.Group.Generation==0?"unavailable":N(r.Group.Generation),Player(r),(r.Action>>8)&255,Coordinate(r.Tile,true),Coordinate(r.Tile,false),r.Target,flags,Bit(flags,1),Bit(flags,2),Bit(flags,4),Bit(flags,8),Bit(flags,16),r.Context&65535,r.Context>>16,"unavailable; raw references/slots are not quantities"));}
   }
   using(var w=new StreamWriter(stem+"-ai-resource-probes.csv",false,Encoding.UTF8)){
    w.WriteLine("tick,group_id,work_callbacks,event_ordinal,worker,generation,owner,subtype,resource_kind,flags_raw,target_or_reason,coordinate_x,coordinate_y,explicit_anchor,expected_resource_present,coordinate_valid,approach_only_fallback,remaining_quantity,raw_tile,remaining_timer_ticks,total_timer_ticks,timer_progress,helper_reason");
    foreach(var r in d.Rows.Where(r=>r.Joined&&r.Kind==30)){uint sub=r.Action&255,flags=r.Action>>24;w.WriteLine(Csv(r.Frame,r.Group.Id,r.Group.Callback,r.Group.Ordinal,r.Actor,r.Group.Generation==0?"unavailable":N(r.Group.Generation),Player(r),sub,(r.Action>>16)&255,flags,r.Target,Coordinate(r.Tile,true),Coordinate(r.Tile,false),Bit(flags,1),sub==0&&r.Context!=Unknown&&r.Tile!=Unknown&&(flags&4)!=0?Bit(flags,2):"unavailable",Bit(flags,4),Bit(flags,8),"unavailable",sub==0&&r.Context!=Unknown?"0x"+r.Context.ToString("X8"):"unavailable",sub==1?N(r.Context&65535):"unavailable",sub==1?N(r.Context>>16):"unavailable",sub==1?Progress(r.Context):"unavailable",sub==3?WorkerReason(r.Target):"unavailable"));}
   }
   using(var w=new StreamWriter(stem+"-ai-order-provenance.csv",false,Encoding.UTF8)){
    w.WriteLine("tick,group_id,work_callbacks,event_ordinal,event_kind,actor,actor_generation,last_entity_tick,owner,action,target_argument,tile_argument,context,flags_raw,mod_issued,issued_during_pause,interpretation");
    foreach(var r in d.Rows.Where(r=>r.Joined&&(r.Kind==1||r.Kind==2)))w.WriteLine(Csv(r.Frame,r.Group.Id,r.Group.Callback,r.Group.Ordinal,r.Kind,r.Actor,r.Group.Generation==0?"unavailable":N(r.Group.Generation),r.Group.Generation==0?"unavailable":N(r.Group.SubjectFrame),r.Group.Owner<0?"unavailable":N(r.Group.Owner),r.Action,r.Target,r.Tile,r.Context,r.Extra,(r.Extra&1)!=0,(r.Extra&2)!=0,"adjacent canonical order; issuance does not prove native acceptance or effect"));
   }
   using(var w=new StreamWriter(stem+"-ai-native-production-context.csv",false,Encoding.UTF8)){
    w.WriteLine("tick,group_id,work_callbacks,event_ordinal,player,operation,stage,native_result_or_selected_actor,necessary_condition_flags,missing_prerequisite_mask,bank,listed_native_price,interpretation");
    foreach(var r in d.Rows.Where(r=>r.Joined&&r.Kind==18))w.WriteLine(Csv(r.Frame,r.Group.Id,r.Group.Callback,r.Group.Ordinal,r.Actor,r.Action&255,(r.Action>>8)&255,r.Target,r.Action>>16,"0x"+r.Tile.ToString("X8"),r.Context,Maybe(r.Extra),"native observed result; necessary-condition probes do not reveal every native refusal branch, reservation or payment"));
   }
  }
  static string SubjectJson(ReplayCausalContext g){if(g==null||g.Generation==0)return "null";return "{\"last_observed_tick\":"+g.SubjectFrame+",\"generation\":"+g.Generation+",\"owner\":"+g.Owner+",\"category\":"+g.Category+",\"type\":"+g.Type+",\"x\":"+g.X+",\"y\":"+g.Y+",\"hp\":"+g.Hp+",\"task\":"+g.Task+",\"target\":"+g.Target+"}";}
  public static void Write(ReplayFile f,string stem){Write(f,stem,Analyze(f));}
  public static void Write(ReplayFile f,string stem,ReplayCausalData d){
   if(f==null)throw new ArgumentNullException("f");if(d==null)throw new ArgumentNullException("d");WriteWorkTables(d,stem);string text=Text(f,d);File.WriteAllText(stem+"-ai-causal-report.txt",text,Encoding.UTF8);File.WriteAllText(stem+"-ai-causal-report.html","<!doctype html><meta charset=\"utf-8\"><title>AI causal diagnostics</title><style>body{font:15px Segoe UI,Arial;background:#25221c;color:#e7e0c0;padding:24px}pre{white-space:pre-wrap}</style><h1>AI causal diagnostics</h1><pre>"+System.Security.SecurityElement.Escape(text)+"</pre>",Encoding.UTF8);
   using(var w=new StreamWriter(stem+"-ai-causal.csv",false,Encoding.UTF8)){w.WriteLine("kind,tick,group_id,work_callbacks,event_ordinal,payload_event_index,family,subject,operation,paused,subject_generation,actor_raw,action_raw,target_raw,tile_raw,context_raw,extra_raw,join_state,coverage_problem,decoded_fields");foreach(var r in d.Rows){string decoded=r.Kind==1||r.Kind==2?"canonical action="+r.Action+"; issuance is not acceptance":r.Kind==18?"native operation="+(r.Action&255)+"; stage="+((r.Action>>8)&255)+"; result="+r.Target+"; remaining native branch unknown":r.Kind==26?"player="+(r.Action&255)+"; operation="+((r.Action>>8)&255)+"; reason="+Reason((int)(r.Action>>16)):r.Kind==27?"basic="+Maybe(r.Action)+"; scouts="+Maybe(r.Target)+"; army="+Maybe(r.Tile)+"; lease_operation="+Maybe(r.Context)+"; leader="+Maybe(r.Extra):r.Kind==28?"subtype="+(r.Action&255)+"; payload_owner="+((r.Action>>8)&255)+"; task="+((r.Action>>16)&255)+"; flags="+(r.Action>>24)+"; tile="+XY(r.Tile):r.Kind==29?"owner="+(r.Action&255)+"; task="+((r.Action>>8)&255)+"; flags="+(r.Action>>16)+"; position="+XY(r.Tile)+"; cargo22_raw="+(r.Context&65535)+"; cargo24_raw="+(r.Context>>16):r.Kind==30?"subtype="+(r.Action&255)+"; owner="+((r.Action>>8)&255)+"; resource_kind="+((r.Action>>16)&255)+"; flags="+(r.Action>>24)+"; coordinate="+XY(r.Tile):"player="+r.Actor+"; observation="+(r.Action==0?"baseline":r.Action==1?"net increase":"net decrease")+"; old_bank="+r.Target+"; new_bank="+r.Tile+"; absolute_net_delta="+r.Context;ContextColumns(w,r,decoded);}}
   using(var w=new StreamWriter(stem+"-ai-production-gates.csv",false,Encoding.UTF8)){w.WriteLine("tick,group_id,work_callbacks,event_ordinal,player,operation,operation_scope,reason_code,reason,bank,uncommitted_basic_workers,scouts,combat_units,related_actor,related_actor_role,lease_operation,leader_state,state_payload_present");foreach(var g in d.Gates)w.WriteLine(Csv(g.Row.Frame,g.Row.Group.Id,g.Row.Group.Callback,g.Row.Group.Ordinal,g.Player,g.Operation,Operation(g.Operation),g.Reason,g.ReasonText,g.Bank,Maybe(g.Basic),Maybe(g.Scouts),Maybe(g.Army),g.RelatedActor,RelatedRole(g.Reason),Maybe(g.LeaseOperation),Maybe(g.Leader),g.State!=null));}
   using(var w=new StreamWriter(stem+"-ai-bank-ledger.csv",false,Encoding.UTF8)){w.WriteLine("tick,group_id,work_callbacks,event_ordinal,player,observation,old_bank,new_bank,net_delta,source");foreach(var r in d.Rows.Where(r=>r.Kind==31&&r.Joined))w.WriteLine(Csv(r.Frame,r.Group.Id,r.Group.Callback,r.Group.Ordinal,r.Actor,r.Action==0?"baseline":r.Action==1?"net increase":"net decrease",r.Target,r.Tile,r.Action==0?"unavailable":N((long)r.Tile-r.Target),"unattributed sampled net change"));}
   var shown=new HashSet<ReplayCausalCase>(d.Cases);
   using(var w=new StreamWriter(stem+"-ai-case-index.csv",false,Encoding.UTF8)){w.WriteLine("recording_sha256,case_id,shown_in_focused_text,kind,confidence,player,actor,generation,first_tick,last_tick,first_callback,last_callback,observations,primary_evidence_group_ids,primary_evidence_event_indices,title,evidence,limits");foreach(var c in d.AllCases)w.WriteLine(Csv(String.IsNullOrEmpty(f.SourceSha256)?"unavailable":f.SourceSha256,c.Id,shown.Contains(c),c.Kind,c.Confidence,c.Player,c.Actor,c.Generation,c.Frame,c.EndFrame,c.FirstCallback,c.LastCallback,c.Observations,String.Join(";",c.EvidenceGroups),String.Join(";",c.EvidenceEvents),c.Title,c.Evidence,c.Limit));}
   var json=new StringBuilder("{\n\"schema\":2,\"recording_format\":"+f.Format+",\"complete\":"+(f.Complete?"true":"false")+",\"causal_channels_available\":"+(d.Available?"true":"false")+",\"recording_sha256\":"+Json(String.IsNullOrEmpty(f.SourceSha256)?"unavailable":f.SourceSha256)+",\"recording_event_count\":"+(f.Events.Length/32)+",\"engine_hash\":"+Json(f.Engine)+",\"launcher_hash\":"+Json(f.Build)+",\"starting_save_hash\":"+Json(f.CheckpointHash)+",\"limits\":"+Json("Observation groups are not persistent attempts. Cases contain recorded facts, not executable world state or complete causal proof. Case IDs are deterministic within this recording and report algorithm. Primary evidence event indices are exact zero-based serialized event ordinals; primary evidence group IDs identify the matching contexts. First/last bounds do not imply membership of intervening groups or events. First-group payloads are a preview capped at 16; exact primary references and the full causal CSV remain complete.")+",\"case_count_before_limit\":"+d.CaseCountBeforeLimit+",\"focused_case_count\":"+d.Cases.Count+",\"focused_case_summaries_omitted\":"+d.OmittedCases+",\"exported_case_count\":"+d.AllCases.Count+",\"case_summaries_omitted\":0,\"cases\":[\n");
   var firstContexts=d.Groups.Where(g=>g.Valid).GroupBy(g=>g.Id).ToDictionary(g=>g.Key,g=>g.First());var groupRows=d.Rows.Where(r=>r.Joined).GroupBy(r=>r.Group.Id).ToDictionary(g=>g.Key,g=>g.ToList());
   for(int n=0;n<d.AllCases.Count;n++){var c=d.AllCases[n];if(n>0)json.Append(",\n");ReplayCausalContext first;firstContexts.TryGetValue(c.FirstGroup,out first);json.Append("{\"case_id\":"+Json(c.Id)+",\"shown_in_focused_text\":"+(shown.Contains(c)?"true":"false")+",\"kind\":"+Json(c.Kind)+",\"confidence\":"+Json(c.Confidence)+",\"title\":"+Json(c.Title)+",\"player\":"+c.Player+",\"actor\":"+c.Actor+",\"generation\":"+c.Generation+",\"first_group\":"+c.FirstGroup+",\"last_group\":"+c.LastGroup+",\"first_tick\":"+c.Frame+",\"last_tick\":"+c.EndFrame+",\"first_callback\":"+c.FirstCallback+",\"last_callback\":"+c.LastCallback+",\"observations\":"+c.Observations+",\"primary_evidence_group_ids\":["+String.Join(",",c.EvidenceGroups)+"],\"primary_evidence_event_indices\":["+String.Join(",",c.EvidenceEvents)+"],\"first_subject_state\":"+SubjectJson(first)+",\"evidence\":"+Json(c.Evidence)+",\"limits\":"+Json(c.Limit)+",\"first_group_payloads\":[");List<ReplayCausalRow> rows;if(!groupRows.TryGetValue(c.FirstGroup,out rows))rows=new List<ReplayCausalRow>();for(int i=0;i<Math.Min(16,rows.Count);i++){if(i>0)json.Append(',');var r=rows[i];json.Append('[').Append(r.Kind).Append(',').Append(r.Frame).Append(',').Append(r.Actor).Append(',').Append(r.Action).Append(',').Append(r.Target).Append(',').Append(r.Tile).Append(',').Append(r.Context).Append(',').Append(r.Extra).Append(']');}json.Append("],\"first_group_payload_count\":").Append(rows.Count).Append(",\"first_group_payloads_omitted\":").Append(Math.Max(0,rows.Count-16)).Append("}");}
   json.Append("\n]}\n");File.WriteAllText(stem+"-ai-cases.json",json.ToString(),Encoding.UTF8);
  }
 }
}
