using System;
using System.IO;
using System.Text;
using System.Linq;
using System.Collections.Generic;
using System.Globalization;
using System.Security.Cryptography;

namespace WarWindReplayLab {
 public sealed class ReplayAiBriefReference {
  public string Report="",Key="";
  public uint? EventOrdinal,Group,Frame,ActorGeneration;
 }
 public sealed class ReplayAiBriefItem {
  public string Id="",Kind="",Confidence="",Title="",Evidence="",Counterevidence="",NextCheck="",Limit="",PriorityReason="";
  public int Priority,Player,Actor;
  public uint Frame,EndFrame;
  public uint? Generation,MaximumSupportingCallbackGap;
  public List<ReplayAiBriefReference> References=new List<ReplayAiBriefReference>();
 }
 public sealed class ReplayAiBriefProduction {
  public int Player,Operation,AssignedJourneys,TimerObserved,Completed,WithoutTimer,TimerOutcomeUnconfirmed,Stopped,Replaced,IdentityUnconfirmed,ClockGap;
  public string OperationName="";
  public bool TrainingTracked;
  public int? EligibleObservations,RejectedObservations,DispatchAssignments,NoActorObservations;
  public uint? BankStart,BankEnd,BankPeak;
  public List<string> GateReasons=new List<string>();
  public SortedDictionary<string,int> Statuses=new SortedDictionary<string,int>(StringComparer.Ordinal);
 }
 // Offline triage of recorded evidence. No embedded path is opened and no result
 // is fed back into native AI policy. Priority means review order, not causation.
 public sealed class ReplayAiInvestigationBrief {
  public const string AnalysisRevision="ai-investigation-brief-1";
  public const int TextItemLimit=24;
  public List<ReplayAiBriefItem> Items=new List<ReplayAiBriefItem>();
  public List<ReplayAiBriefProduction> Production=new List<ReplayAiBriefProduction>();
  public List<string> Coverage=new List<string>();
  public string RecordingSha256,EventBufferSha256,EngineHash,LauncherHash,StartingSaveHash;
  public int Format,EventCount,ExcludedHumanCases,UnknownControlCases,ExcludedHumanJourneys,UnknownControlJourneys,OmittedItems;
  public bool Complete;
  public uint InitialFrame,StopFrame;
  sealed class Control {public uint Frame,Flags,Ordinal;}
  Dictionary<int,List<Control>> controls=new Dictionary<int,List<Control>>();
  uint local;
  static string N(object n){return Convert.ToString(n,CultureInfo.InvariantCulture);}
  static string Hash(byte[] bytes){using(var s=SHA256.Create())return BitConverter.ToString(s.ComputeHash(bytes)).Replace("-","");}
  static string HashOrNull(string value){return value!=null&&value.Length==64&&value.All(c=>Uri.IsHexDigit(c))?value.ToUpperInvariant():null;}
  static uint? Known(uint value){return value==0?(uint?)null:value;}
  static string JsonString(string value){if(value==null)return "null";var b=new StringBuilder("\"");foreach(char c in value){switch(c){case '\\':b.Append("\\\\");break;case '"':b.Append("\\\"");break;case '\r':b.Append("\\r");break;case '\n':b.Append("\\n");break;case '\t':b.Append("\\t");break;default:if(c<32)b.Append("\\u"+((int)c).ToString("x4"));else b.Append(c);break;}}return b.Append('"').ToString();}
  static string Number(uint? value){return value.HasValue?N(value.Value):"null";}
  static string Csv(params object[] values){return String.Join(",",values.Select(v=>"\""+(v==null?"":N(v)).Replace("\"","\"\"")+"\""));}
  static string SourceName(string stem,string suffix){return String.IsNullOrEmpty(stem)?"<recording>"+suffix:Path.GetFileName(stem)+suffix;}
  string ControlAt(int player,uint first,uint last,uint? firstOrdinal=null,uint? lastOrdinal=null){
   if(player==(int)local)return "human";
   List<Control> rows;if(player<1||player>8||!controls.TryGetValue(player,out rows))return "unknown";
   Control prior=null;foreach(var row in rows){if(firstOrdinal.HasValue?row.Ordinal<firstOrdinal.Value:row.Frame<first)prior=row;else break;}
   if(prior==null)return "unknown";
   bool ai=(prior.Flags&8)!=0&&(prior.Flags&0x14)==0;
   foreach(var row in rows.Where(q=>firstOrdinal.HasValue?(q.Ordinal>=firstOrdinal.Value&&(!lastOrdinal.HasValue||q.Ordinal<=lastOrdinal.Value)):(q.Frame>=first&&q.Frame<=last))){bool next=(row.Flags&8)!=0&&(row.Flags&0x14)==0;if(next!=ai)return "unknown";}
   return ai?"computer":"human";
  }
  bool Include(int player,uint first,uint last,bool journey,uint? firstOrdinal=null,uint? lastOrdinal=null){string c=ControlAt(player,first,last,firstOrdinal,lastOrdinal);if(c=="computer")return true;if(journey){if(c=="human")ExcludedHumanJourneys++;else UnknownControlJourneys++;}else{if(c=="human")ExcludedHumanCases++;else UnknownControlCases++;}return false;}
  void Add(ReplayAiBriefItem item,string stableKey){item.Id="AI-"+Hash(Encoding.UTF8.GetBytes(EventBufferSha256+"|"+stableKey)).Substring(0,16);if(!Items.Any(q=>q.Id==item.Id))Items.Add(item);}
  static string Next(string kind){
   if(kind=="stationary training"||kind=="Training trips")return "Inspect the exact trainee generation, destination and entrance occupancy. Check for a later matching native training timer or completed class change before changing pathfinding or production policy.";
   if(kind=="harvest progress")return "Inspect the complete timer sequence and gathering/delivery orders for this worker generation. Equal sampled values may be separate cycles; establish a linked delivery before diagnosing lost income.";
   if(kind=="resource presence"||kind=="worker recovery")return "Trace the recorded recovery reason, replacement order and later worker position together. A depleted anchor or no helper candidate does not establish that the whole map has no usable resources.";
   if(kind=="native eligibility gap"||kind=="native dispatch gap")return "Inspect the historical native selection/refusal branch for this operation. The captured necessary-condition fields do not reveal every reservation, source-unit or site rejection.";
   if(kind=="production veto")return "Check whether the observed reserve, cap or held assignment later changes and whether native dispatch resumes. Review the policy reason before increasing production priorities.";
   if(kind=="Friendly targeting")return "Inspect the exact attack order, attacker/target generations, diplomacy and later measured damage. Establish whether this is an inappropriate target, permitted effect or an order with no observed effect.";
   if(kind=="Spells"||kind=="Spell repetition")return "Check learned spell, mana, valid targets and actual effect evidence. A spell order is not successful casting and an absent order is not proof that no spell effect occurred.";
   return "Open the referenced evidence at this tick and verify the recorded identity, outcome and missing channels before selecting an AI change.";
  }
  static int Priority(string kind,string confidence){if(kind=="Friendly targeting"&&confidence=="Observed")return 1;if(kind=="stationary training"||kind=="harvest progress"||kind=="Training trips"||kind=="Spell repetition")return 2;if(kind=="production veto"||kind=="native eligibility gap"||kind=="native dispatch gap"||kind=="Production")return 3;return 4;}
  static string PriorityReason(int priority){return priority==1?"Measured friendly-target outcome merits first review; it does not itself establish intent or a policy defect.":priority==2?"Repeated work or command evidence merits focused inspection; repeated orders alone do not prove successful effects or a defect.":priority==3?"A recorded production constraint or unknown selection branch can explain a bottleneck; it is not a failed-payment count.":"Context for investigation; no causal defect or strategic impact is inferred from this observation alone.";}
  static string JourneyCounter(ReplayAiAnalysis review,int player,int actor,uint? generation,uint first,uint last,int? operation=null){
   if(!generation.HasValue)return "No generation-qualified training outcome can be joined to this item.";
   var matches=review.Journeys.Where(j=>j.Player==player&&j.Actor==actor&&j.Generation==generation.Value&&j.AssignedFrame<=last&&j.EndFrame>=first).ToList();
   if(operation.HasValue)matches=matches.Where(j=>j.Operation==operation.Value).ToList();
   string qualifier=operation.HasValue?"Matching requested operation":"Same-generation journey (operation equivalence unconfirmed)";
   var completed=matches.Where(j=>j.Completed).OrderBy(j=>j.EndFrame).FirstOrDefault();
   if(completed!=null)return qualifier+" later completed "+completed.OperationName+" at tick "+completed.EndFrame+". This supports a delay investigation, not a claim of permanent training failure.";
   var timed=matches.Where(j=>j.TimerSeen).OrderBy(j=>j.TimerFrame).FirstOrDefault();
   if(timed!=null)return qualifier+" had a training timer observed at tick "+timed.TimerFrame+"; final completion remains "+timed.Status+". An unstarted-training claim would be too strong.";
   return "No matching completed training journey is available in the captured interval. Missing outcomes do not prove failure, especially at an incomplete recording tail.";
  }
  void Causal(ReplayAiAnalysis review,ReplayCausalData causal){
   var cases=causal.AllCases.Count>0?causal.AllCases:causal.Cases;
   var byEvent=causal.Rows.Where(r=>r.Joined).GroupBy(r=>r.EventIndex).ToDictionary(g=>g.Key,g=>g.First());
   foreach(var c in cases){uint? firstOrdinal=c.EvidenceEvents.Count>0?(uint?)c.EvidenceEvents.Min():null,lastOrdinal=c.EvidenceEvents.Count>0?(uint?)c.EvidenceEvents.Max():null;if(firstOrdinal.HasValue&&(lastOrdinal.Value>=EventCount||firstOrdinal.Value>=EventCount)){UnknownControlCases++;continue;}if(!Include(c.Player,c.Frame,c.EndFrame,false,firstOrdinal,lastOrdinal))continue;
    var item=new ReplayAiBriefItem{Kind=c.Kind,Confidence=c.Confidence,Title=c.Title,Evidence=c.Evidence,Limit=c.Limit,Player=c.Player,Actor=c.Actor,Generation=Known(c.Generation),Frame=c.Frame,EndFrame=c.EndFrame,Priority=Priority(c.Kind,c.Confidence),NextCheck=Next(c.Kind)};
    item.PriorityReason=PriorityReason(item.Priority);
    item.Counterevidence="No independently linked disconfirming outcome is established by this case. Its interpretation limits still apply.";
    item.References.Add(new ReplayAiBriefReference{Report="-ai-case-index.csv",Key="case_id="+c.Id,Group=Known(c.FirstGroup),Frame=c.Frame,ActorGeneration=item.Generation});
    var support=new List<ReplayCausalRow>();foreach(uint ordinal in c.EvidenceEvents.Distinct()){
     ReplayCausalRow row;bool known=byEvent.TryGetValue(ordinal,out row);if(known)support.Add(row);
     item.References.Add(new ReplayAiBriefReference{Report="-ai-causal.csv",Key="case_id="+c.Id+"; payload_event_index="+ordinal,EventOrdinal=ordinal,Group=known?(uint?)row.Group.Id:null,Frame=known?(uint?)row.Frame:null,ActorGeneration=item.Generation});
    }
    support=support.OrderBy(r=>r.EventIndex).ToList();if(c.Kind=="stationary training"){var primary=support.FirstOrDefault(r=>r.Kind==28&&(r.Action&255)==0);int task=primary==null?-1:(int)((primary.Action>>16)&255);int? op=task==26?12:task==27?14:task==28?16:(int?)null;item.Counterevidence=JourneyCounter(review,c.Player,c.Actor,item.Generation,c.Frame,c.EndFrame,op);}
    uint? max=null;for(int n=1;n<support.Count;n++)if(support[n].Group.Callback>=support[n-1].Group.Callback){uint gap=support[n].Group.Callback-support[n-1].Group.Callback;if(!max.HasValue||gap>max.Value)max=gap;}item.MaximumSupportingCallbackGap=max;
    if(c.EvidenceEvents.Count==0)item.Limit+=" Exact primary event membership was unavailable; first/last bounds are not treated as evidence membership.";
    Add(item,"causal|"+c.Id+"|"+c.Kind+"|"+c.Player+"|"+c.Actor+"|"+c.Generation+"|"+c.FirstGroup+"|"+c.LastGroup);
   }
  }
  void Overview(ReplayAiAnalysis review){
   foreach(var incident in review.Incidents){if(!Include(incident.Player,incident.Frame,incident.EndFrame,false))continue;
    var item=new ReplayAiBriefItem{Kind="Friendly targeting",Confidence=incident.HpDamage>0?"Observed":"Candidate",Title=incident.Summary,Evidence=incident.Evidence,Limit=incident.Limit,Player=incident.Player,Actor=incident.Actor,Generation=Known(incident.ActorGeneration),Frame=incident.Frame,EndFrame=incident.EndFrame,Counterevidence=incident.HpDamage>0?"Measured HP reduction is linked by the incident analyser; it does not establish intent, preventable loss or a final kill.":"No measured HP reduction was associated with this order sequence. The order may have had no observed harmful effect.",NextCheck=Next("Friendly targeting")};
    item.Priority=Priority(item.Kind,item.Confidence);item.PriorityReason=PriorityReason(item.Priority);
    item.References.Add(new ReplayAiBriefReference{Report="-ai-incidents.csv",Key="player="+incident.Player+"; actor="+incident.Actor+"; actor_generation="+incident.ActorGeneration+"; target="+incident.Target+"; target_generation="+incident.TargetGeneration+"; start_tick="+incident.Frame,Frame=incident.Frame,ActorGeneration=item.Generation});
    Add(item,"incident|"+incident.Player+"|"+incident.Actor+"|"+incident.ActorGeneration+"|"+incident.Target+"|"+incident.TargetGeneration+"|"+incident.Frame);
   }
   foreach(var finding in review.AllFindings.Concat(review.Findings).Distinct()){if(finding.Severity=="Coverage")continue;if(!Include(finding.Player,finding.Frame,finding.EndFrame,false))continue;
    // Existing incident and causal work cases are more precisely addressable.
    bool duplicate=Items.Any(i=>i.Player==finding.Player&&i.Actor==finding.Actor&&i.Generation.HasValue&&finding.ActorGeneration>0&&i.Generation.Value==finding.ActorGeneration&&i.Frame<=finding.EndFrame&&i.EndFrame>=finding.Frame&&((finding.Category=="Friendly targeting"&&i.Kind=="Friendly targeting")||(finding.Category=="Training trips"&&i.Kind=="stationary training")));
    if(duplicate)continue;
    var item=new ReplayAiBriefItem{Kind=finding.Category,Confidence=finding.Severity,Title=finding.Title,Evidence=finding.Evidence,Limit=finding.Limit,Player=finding.Player,Actor=finding.Actor,Generation=Known(finding.ActorGeneration),Frame=finding.Frame,EndFrame=finding.EndFrame,Priority=Priority(finding.Category,finding.Severity),NextCheck=Next(finding.Category)};item.PriorityReason=PriorityReason(item.Priority);
    item.Counterevidence=finding.Category=="Training trips"?JourneyCounter(review,finding.Player,finding.Actor,item.Generation,finding.Frame,finding.EndFrame):"No independent disconfirming outcome is joined here. Read the bounded evidence and limits before concluding a defect.";
    item.References.Add(new ReplayAiBriefReference{Report="-ai-review.csv",Key="player="+finding.Player+"; actor="+finding.Actor+"; start_tick="+finding.Frame+"; title="+finding.Title,Frame=finding.Frame,ActorGeneration=item.Generation});
    if(finding.Category=="Spell repetition"){
     item.References.Add(new ReplayAiBriefReference{Report="-ai-spell-repetition.csv",Key="player="+finding.Player+"; actor="+finding.Actor+"; actor_generation="+finding.ActorGeneration+"; spell="+finding.Target,Frame=finding.Frame,ActorGeneration=item.Generation});
     foreach(var order in review.SpellOrders.Where(o=>o.Player==finding.Player&&o.Actor==finding.Actor&&o.ActorGeneration==finding.ActorGeneration&&o.Spell==finding.Target&&o.Frame>=finding.Frame&&o.Frame<=finding.EndFrame&&o.IsAi&&o.ControlKnown&&o.IsHired&&o.HiredKnown&&o.Kind=="Spell cast order"))item.References.Add(new ReplayAiBriefReference{Report="-ai-spell-orders.csv",Key="event_ordinal="+order.EventOrdinal,EventOrdinal=order.EventOrdinal,Frame=order.Frame,ActorGeneration=order.ActorGeneration});
    }
    Add(item,"review|"+finding.Category+"|"+finding.Player+"|"+finding.Actor+"|"+finding.ActorGeneration+"|"+finding.Frame+"|"+finding.EndFrame+"|"+finding.Target+"|"+finding.TargetGeneration+"|"+finding.Title+"|"+finding.Evidence);
   }
  }
  public static ReplayAiInvestigationBrief Build(ReplayFile f,ReplayAiAnalysis review,ReplayCausalData causal,string recordingSha256=null){
   if(f==null||review==null||causal==null)throw new ArgumentNullException(f==null?"f":review==null?"review":"causal");if(f.Events==null||f.Events.Length%32!=0)throw new InvalidDataException("Invalid event buffer.");
   var b=new ReplayAiInvestigationBrief{RecordingSha256=HashOrNull(recordingSha256)??HashOrNull(f.SourceSha256),EventBufferSha256=Hash(f.Events),EngineHash=f.Engine,LauncherHash=f.Build,StartingSaveHash=f.CheckpointHash,Format=f.Format,EventCount=f.Events.Length/32,Complete=f.Complete,InitialFrame=f.InitialFrame,StopFrame=f.StopFrame,local=f.Player};
   for(int i=0;i<b.EventCount;i++)if(f.U(i,0)==10&&f.U(i,2)>0&&f.U(i,2)<=8){int p=(int)f.U(i,2);List<Control> rows;if(!b.controls.TryGetValue(p,out rows)){rows=new List<Control>();b.controls[p]=rows;}rows.Add(new Control{Frame=f.U(i,1),Flags=f.U(i,4),Ordinal=(uint)i});}
   b.Coverage.Add("Priority is an investigation review order, not proof of an AI defect, strategic impact or causation. Confidence retains the originating analyser's observed/candidate distinction.");
   b.Coverage.Add("Only cases with computer control recorded before their primary event ordinals, with no recorded control change across the interval, enter AI triage. For findings without exact ordinals, only prior-frame control can establish classification. Local/human cases are excluded; missing or mixed control stays unknown and is counted separately. These exclusion counts are source case rows, not distinct incidents.");
   b.Coverage.Add(f.Complete?"Recorder acknowledged completion; observation coverage and final outcomes can still be incomplete.":"Recording is incomplete/recovery. Tail and final outcomes can be missing; unresolved journeys are not failed training.");
   b.Coverage.Add("Simulation ticks, observation ordinals and work callbacks are different clocks. Maximum supporting callback gap describes spacing between matching probes, never continuously blocked time or seconds.");
   b.Coverage.Add("Training totals use the full journey list, grouped by operation. They are observed assignments, timer observations and correlated class changes; eligibility checks are not a denominator or a conversion rate. Native operation observations are separate from journeys; sampled clan banks are contextual and not simultaneous payment/funds evidence for every rejection. Unsupported or mixed-control operation counters remain unavailable.");
   b.Coverage.Add("Review generated findings "+review.AllFindings.Count+"; focused findings "+review.Findings.Count+"; focused findings omitted "+review.OmittedFindings+". Full generated findings are included in triage. "+(causal.Available&&causal.CaseCountBeforeLimit==causal.AllCases.Count?"Causal triage consumes all "+causal.AllCases.Count+" cases before the source case-summary cap; focused cases "+causal.Cases.Count+", omitted from focused text "+causal.OmittedCases+".":"Untruncated causal cases were unavailable; source summaries supplied "+causal.Cases.Count+" cases and omitted "+causal.OmittedCases+"."));
   b.Coverage.Add("Causal contexts: "+causal.Groups.Count+"; invalid contexts "+causal.InvalidGroups+"; invalid/unjoined payloads "+causal.InvalidRows+"; orphan payloads "+causal.OrphanRows+". "+(causal.Available?"Causal channel observations are present.":"Causal channels are unavailable; empty channels never mean zero AI activity."));
   if(!String.IsNullOrEmpty(review.CoverageText))b.Coverage.Add(review.CoverageText);
   foreach(string issue in causal.Issues.Take(12))b.Coverage.Add(issue);
   b.Causal(review,causal);b.Overview(review);
   var nativeIndices=Enumerable.Range(0,b.EventCount).Where(i=>f.U(i,0)==18).ToList();
   var assignments=nativeIndices.Where(i=>((f.U(i,3)>>8)&255)==2&&f.U(i,4)>0).GroupBy(i=>f.U(i,2)+":"+(f.U(i,3)&255)+":"+f.U(i,4)+":"+f.U(i,1)).ToDictionary(g=>g.Key,g=>g.ToList());
   var journeys=new List<ReplayAiTrainingJourney>();foreach(var j in review.Journeys){List<int> matching;uint? ordinal=null;if(assignments.TryGetValue(j.Player+":"+j.Operation+":"+j.Actor+":"+j.AssignedFrame,out matching))ordinal=(uint)matching.Min();if(b.Include(j.Player,j.AssignedFrame,j.EndFrame,true,ordinal,ordinal.HasValue?(uint?)LastOrdinalAt(f,j.EndFrame):null))journeys.Add(j);}
   var operations=review.Operations.ToDictionary(o=>o.Player+":"+o.Operation,o=>o);var nativeGroups=nativeIndices.GroupBy(i=>f.U(i,2)+":"+(f.U(i,3)&255)).ToDictionary(g=>g.Key,g=>g.ToList());
   var keys=new HashSet<string>(journeys.Select(j=>j.Player+":"+j.Operation));foreach(var pair in operations){List<int> indices;if(nativeGroups.TryGetValue(pair.Key,out indices)&&indices.Any(i=>b.ControlAt(pair.Value.Player,f.U(i,1),f.U(i,1),(uint)i,(uint)i)=="computer"))keys.Add(pair.Key);}
   foreach(string key in keys){var parts=key.Split(':');int player=Int32.Parse(parts[0],CultureInfo.InvariantCulture),operation=Int32.Parse(parts[1],CultureInfo.InvariantCulture);var g=journeys.Where(j=>j.Player==player&&j.Operation==operation).ToList();
    var p=new ReplayAiBriefProduction{Player=player,Operation=operation,OperationName=ReplayAiAnalysis.OperationName(operation),TrainingTracked=f.Format>=6&&operation>=11&&operation<=17,AssignedJourneys=g.Count,TimerObserved=g.Count(j=>j.TimerSeen),Completed=g.Count(j=>j.Completed),WithoutTimer=g.Count(j=>!j.TimerSeen&&!j.Completed),TimerOutcomeUnconfirmed=g.Count(j=>j.TimerSeen&&!j.Completed),Stopped=g.Count(j=>j.Status.StartsWith("Stop",StringComparison.Ordinal)),Replaced=g.Count(j=>j.Status.IndexOf("replaced",StringComparison.OrdinalIgnoreCase)>=0),IdentityUnconfirmed=g.Count(j=>j.Generation==0||j.Status.IndexOf("identity",StringComparison.OrdinalIgnoreCase)>=0||j.Status.StartsWith("Class changed",StringComparison.Ordinal)),ClockGap=g.Count(j=>j.ClockGap)};
    List<int> native;ReplayAiOperation op;if(f.Format>=6&&nativeGroups.TryGetValue(key,out native)&&native.Count>0&&native.All(i=>b.ControlAt(player,f.U(i,1),f.U(i,1),(uint)i,(uint)i)=="computer")&&operations.TryGetValue(key,out op)){p.EligibleObservations=op.Accepted;p.RejectedObservations=op.Rejected;p.DispatchAssignments=op.Assigned;p.NoActorObservations=op.NoActor;}
    var bankRows=Enumerable.Range(0,b.EventCount).Where(i=>f.U(i,0)==4&&f.U(i,2)==player).ToList();var bank=review.Players.FirstOrDefault(q=>q.Player==player&&q.BankKnown);if(bank!=null&&bankRows.Count>0&&bankRows.All(i=>b.ControlAt(player,f.U(i,1),f.U(i,1),(uint)i,(uint)i)=="computer")){p.BankStart=bank.StartCredits;p.BankEnd=bank.EndCredits;p.BankPeak=bank.PeakCredits;}
    p.GateReasons=causal.Gates.Where(q=>q.Player==player&&q.Operation==operation&&q.Reason>0&&q.Row!=null&&q.Row.Joined&&b.ControlAt(player,q.Row.Frame,q.Row.Frame,q.Row.EventIndex,q.Row.EventIndex)=="computer").GroupBy(q=>q.ReasonText).OrderByDescending(q=>q.Count()).ThenBy(q=>q.Key,StringComparer.Ordinal).Take(3).Select(q=>q.Key+": "+q.Count()+" changed-state observations").ToList();
    foreach(var j in g){int n;p.Statuses.TryGetValue(j.Status,out n);p.Statuses[j.Status]=n+1;}b.Production.Add(p);
   }
   b.Production=b.Production.OrderBy(p=>p.Player).ThenBy(p=>p.Operation).ToList();
   b.Items=b.Items.OrderBy(i=>i.Priority).ThenBy(i=>i.Confidence=="Observed"?0:1).ThenBy(i=>i.Player).ThenBy(i=>i.Frame).ThenBy(i=>i.Id,StringComparer.Ordinal).ToList();b.OmittedItems=b.Items.Count-b.SummaryItems().Count;return b;
  }
  static uint LastOrdinalAt(ReplayFile f,uint frame){int lo=0,hi=f.Events.Length/32;while(lo<hi){int mid=lo+(hi-lo)/2;if(f.U(mid,1)<=frame)lo=mid+1;else hi=mid;}return lo>0?(uint)(lo-1):0;}
  static string Metric(object value){return value==null?"unavailable":N(value);}
  static string TrainingNumber(ReplayAiBriefProduction p,int value){return p.TrainingTracked?N(value):"null";}
  static string TrainingText(ReplayAiBriefProduction p){return !p.TrainingTracked?"training outcomes are not tracked for this operation.":"training journeys "+p.AssignedJourneys+", matching timers "+p.TimerObserved+", completed class changes "+p.Completed+", without observed timer "+p.WithoutTimer+", timer seen / outcome unconfirmed "+p.TimerOutcomeUnconfirmed+", Stop closures "+p.Stopped+", replacements "+p.Replaced+", identity-unconfirmed closures "+p.IdentityUnconfirmed+", clock-gap journeys "+p.ClockGap+". Counters overlap; no conversion percentage.";}

  List<ReplayAiBriefItem> SummaryItems(){return Items.GroupBy(i=>i.Player+":"+i.Kind).SelectMany(g=>g.Take(3)).OrderBy(i=>i.Priority).ThenBy(i=>i.Confidence=="Observed"?0:1).ThenBy(i=>i.Player).ThenBy(i=>i.Frame).ThenBy(i=>i.Id,StringComparer.Ordinal).Take(TextItemLimit).ToList();}
  public string Text(string stem=null){
   var s=new StringBuilder("AI INVESTIGATION BRIEF\r\n\r\n");s.AppendLine("Analysis revision: "+AnalysisRevision);s.AppendLine("Recording SHA256: "+(RecordingSha256??"unavailable (in-memory input or missing input-file provenance)"));s.AppendLine("Event-buffer SHA256 (distinct from recording file): "+EventBufferSha256);s.AppendLine("Format "+Format+"; recorder complete "+Complete+"; ticks "+InitialFrame+".."+StopFrame+"; "+EventCount+" events.");s.AppendLine("Engine: "+EngineHash+"; launcher: "+LauncherHash+"; starting-save hash: "+StartingSaveHash);s.AppendLine();
   s.AppendLine("PRIORITIZED INVESTIGATION ITEMS");s.AppendLine(Items.Count+" total; "+SummaryItems().Count+" shown here (at most 3 per clan/kind and "+TextItemLimit+" total). JSON and CSV retain all ranked items; "+OmittedItems+" omitted from this text view.");
   foreach(var item in SummaryItems()){s.AppendLine();s.AppendLine(item.Id+" | priority "+item.Priority+" | "+item.Confidence+" | P"+item.Player+" | ticks "+item.Frame+".."+item.EndFrame+" | "+item.Title);s.AppendLine("Review reason: "+item.PriorityReason);s.AppendLine("Recorded evidence: "+item.Evidence);s.AppendLine("Counterevidence / qualification: "+item.Counterevidence);s.AppendLine("Next check: "+item.NextCheck);s.AppendLine("Limits: "+item.Limit);if(item.MaximumSupportingCallbackGap.HasValue)s.AppendLine("Largest spacing between matching supporting probes: "+item.MaximumSupportingCallbackGap.Value+" work callbacks (not continuous inactivity).");foreach(var r in item.References.Take(4))s.AppendLine("Reference: "+SourceName(stem,r.Report)+" | "+r.Key+" | payload event index "+(r.EventOrdinal.HasValue?N(r.EventOrdinal.Value):"unavailable")+" | group "+(r.Group.HasValue?N(r.Group.Value):"unavailable")+" | generation "+(r.ActorGeneration.HasValue?N(r.ActorGeneration.Value):"unavailable"));if(item.References.Count>4)s.AppendLine("Additional exact references in JSON/CSV: "+(item.References.Count-4)+".");}
   s.AppendLine("FACTUAL PRODUCTION / TRAINING OUTCOMES (full journey list, computer control only)");foreach(var p in Production){s.AppendLine("P"+p.Player+" "+p.OperationName+": native eligible/rejected/assigned/no-actor observations "+Metric(p.EligibleObservations)+" / "+Metric(p.RejectedObservations)+" / "+Metric(p.DispatchAssignments)+" / "+Metric(p.NoActorObservations)+"; "+TrainingText(p));s.AppendLine("  Clan bank start/end/peak (sampled, not linked to every rejection): "+Metric(p.BankStart)+" / "+Metric(p.BankEnd)+" / "+Metric(p.BankPeak)+". Recorded gates: "+(p.GateReasons.Count>0?String.Join("; ",p.GateReasons):"unavailable / none captured for this operation")+".");}if(Production.Count==0)s.AppendLine("No computer-classified training journeys available; this does not establish zero training.");s.AppendLine();
   s.AppendLine();s.AppendLine("COVERAGE AND EXCLUSIONS");s.AppendLine("Excluded local/human case rows: "+ExcludedHumanCases+"; unknown/mixed-control case rows: "+UnknownControlCases+". Excluded local/human journeys: "+ExcludedHumanJourneys+"; unknown/mixed-control journeys: "+UnknownControlJourneys+".");foreach(string c in Coverage)s.AppendLine(c);return s.ToString();
  }
  public string Json(string stem=null){
   var s=new StringBuilder("{\n\"schema\":1,\"analysis_revision\":"+JsonString(AnalysisRevision)+",\"recording_sha256\":"+JsonString(RecordingSha256)+",\"event_buffer_sha256\":"+JsonString(EventBufferSha256)+",\"recording_format\":"+Format+",\"recorder_complete\":"+(Complete?"true":"false")+",\"initial_tick\":"+InitialFrame+",\"stop_tick\":"+StopFrame+",\"event_count\":"+EventCount+",\"engine_hash\":"+JsonString(EngineHash)+",\"launcher_hash\":"+JsonString(LauncherHash)+",\"starting_save_hash\":"+JsonString(StartingSaveHash)+",\"excluded_human_cases\":"+ExcludedHumanCases+",\"unknown_control_cases\":"+UnknownControlCases+",\"excluded_human_journeys\":"+ExcludedHumanJourneys+",\"unknown_control_journeys\":"+UnknownControlJourneys+",\"text_items_omitted\":"+OmittedItems+",\"coverage\":[");
   s.Append(String.Join(",",Coverage.Select(JsonString))).Append("],\n\"production\":[");for(int n=0;n<Production.Count;n++){if(n>0)s.Append(',');var p=Production[n];s.Append("{\"player\":"+p.Player+",\"operation\":"+p.Operation+",\"native_eligible_observations\":"+(p.EligibleObservations.HasValue?N(p.EligibleObservations.Value):"null")+",\"native_rejected_observations\":"+(p.RejectedObservations.HasValue?N(p.RejectedObservations.Value):"null")+",\"native_assigned_observations\":"+(p.DispatchAssignments.HasValue?N(p.DispatchAssignments.Value):"null")+",\"native_no_actor_observations\":"+(p.NoActorObservations.HasValue?N(p.NoActorObservations.Value):"null")+",\"sampled_bank_start\":"+Number(p.BankStart)+",\"sampled_bank_end\":"+Number(p.BankEnd)+",\"sampled_bank_peak\":"+Number(p.BankPeak)+",\"gate_reason_observations\":["+String.Join(",",p.GateReasons.Select(JsonString))+"],\"operation_name\":"+JsonString(p.OperationName)+",\"training_journey_channel_available\":"+(p.TrainingTracked?"true":"false")+",\"assigned_journeys\":"+TrainingNumber(p,p.AssignedJourneys)+",\"timer_observed\":"+TrainingNumber(p,p.TimerObserved)+",\"completed\":"+TrainingNumber(p,p.Completed)+",\"without_observed_timer\":"+TrainingNumber(p,p.WithoutTimer)+",\"timer_outcome_unconfirmed\":"+TrainingNumber(p,p.TimerOutcomeUnconfirmed)+",\"stopped\":"+TrainingNumber(p,p.Stopped)+",\"replaced\":"+TrainingNumber(p,p.Replaced)+",\"identity_unconfirmed\":"+TrainingNumber(p,p.IdentityUnconfirmed)+",\"clock_gap\":"+TrainingNumber(p,p.ClockGap)+",\"statuses\":{");s.Append(String.Join(",",p.Statuses.Select(q=>JsonString(q.Key)+":"+q.Value)));s.Append("}}");}s.Append("],\n\"items\":[\n");
   for(int n=0;n<Items.Count;n++){if(n>0)s.Append(",\n");var i=Items[n];s.Append("{\"id\":"+JsonString(i.Id)+",\"priority\":"+i.Priority+",\"priority_reason\":"+JsonString(i.PriorityReason)+",\"confidence\":"+JsonString(i.Confidence)+",\"kind\":"+JsonString(i.Kind)+",\"title\":"+JsonString(i.Title)+",\"player\":"+i.Player+",\"actor\":"+(i.Actor>0?N(i.Actor):"null")+",\"actor_generation\":"+Number(i.Generation)+",\"first_tick\":"+i.Frame+",\"last_tick\":"+i.EndFrame+",\"maximum_supporting_callback_gap\":"+Number(i.MaximumSupportingCallbackGap)+",\"evidence\":"+JsonString(i.Evidence)+",\"counterevidence\":"+JsonString(i.Counterevidence)+",\"next_check\":"+JsonString(i.NextCheck)+",\"limits\":"+JsonString(i.Limit)+",\"references\":[");for(int j=0;j<i.References.Count;j++){if(j>0)s.Append(',');var r=i.References[j];s.Append("{\"report\":"+JsonString(SourceName(stem,r.Report))+",\"key\":"+JsonString(r.Key)+",\"payload_event_index\":"+Number(r.EventOrdinal)+",\"group_id\":"+Number(r.Group)+",\"tick\":"+Number(r.Frame)+",\"actor_generation\":"+Number(r.ActorGeneration)+"}");}s.Append("]}");}
   return s.Append("\n]}\n").ToString();
  }
  public void Write(string stem){
   string text=Text(stem);File.WriteAllText(stem+"-ai-investigation-brief.txt",text,Encoding.UTF8);File.WriteAllText(stem+"-ai-investigation-brief.html","<!doctype html><meta charset=\"utf-8\"><title>AI investigation brief</title><style>body{font:15px Segoe UI,Arial;background:#25221c;color:#e7e0c0;padding:24px}pre{white-space:pre-wrap}</style><h1>AI investigation brief</h1><pre>"+System.Security.SecurityElement.Escape(text)+"</pre>",Encoding.UTF8);File.WriteAllText(stem+"-ai-investigation-brief.json",Json(stem),Encoding.UTF8);
   using(var w=new StreamWriter(stem+"-ai-investigation-brief.csv",false,Encoding.UTF8)){w.WriteLine("id,priority,priority_reason,confidence,kind,player,actor,actor_generation,first_tick,last_tick,title,recorded_evidence,counterevidence,next_check,limits,maximum_supporting_callback_gap,references");foreach(var i in Items)w.WriteLine(Csv(i.Id,i.Priority,i.PriorityReason,i.Confidence,i.Kind,i.Player,i.Actor>0?(object)i.Actor:null,i.Generation,i.Frame,i.EndFrame,i.Title,i.Evidence,i.Counterevidence,i.NextCheck,i.Limit,i.MaximumSupportingCallbackGap,String.Join(" | ",i.References.Select(r=>SourceName(stem,r.Report)+"; "+r.Key+"; group="+(r.Group.HasValue?N(r.Group.Value):"unavailable")+"; payload_event_index="+(r.EventOrdinal.HasValue?N(r.EventOrdinal.Value):"unavailable")))));}
  }
 }
}

