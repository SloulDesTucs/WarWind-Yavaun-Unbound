using System;using System.IO;using System.Text;using System.Linq;using System.Collections.Generic;using System.Globalization;
namespace WarWindReplayLab {
 public static class ReplayAiBaseAssault {
  sealed class Entity {public int Id,Owner,Type,Category,Hp,Task,Target,X,Y;public uint Generation,Tick;}
  sealed class Episode {public int Player,Actor,Type,Enemy,Base,StartX,StartY,X,Y,Samples,Idle,Move,Attack,Spell,Other,Orders,Helper,Native,Switches,Damage,Lethal,BuildingsDestroyed,Received,DeathRecorded,Visible,Reachable,Probes,NoVisible,Ignored,Regroup,Travel;public uint Generation,Start,End,Ordinal;public int LastTarget;public bool Gap;}
  static string Csv(params object[] a){return String.Join(",",a.Select(v=>"\""+Convert.ToString(v,CultureInfo.InvariantCulture).Replace("\"","\"\"")+"\""));}
  static int Distance(Entity a,Entity b){int x=a.X-b.X,y=a.Y-b.Y;return x*x+y*y;}
  static bool Army(Entity e){if(e.Category!=2||e.Type<12||e.Type>70||e.Hp<=0)return false;if(e.Type<52){int role=(e.Type-12)%10;return role>=3;}return true;}
  static bool Enemy(int p,int q,uint[] masks,bool[] known){return p!=q&&p>=1&&p<=8&&q>=1&&q<=8&&known[p]&&known[q]&&!((masks[p]&(1u<<(q-1)))!=0&&(masks[q]&(1u<<(p-1)))!=0);}
  static string Time(ReplayFile f,uint t){return TimeSpan.FromSeconds((Math.Max(t,f.InitialFrame)-f.InitialFrame)/16.0).ToString(@"hh\:mm\:ss");}
  public static void Write(ReplayFile f,ReplayAiAnalysis review,string stem){
   var entities=new Dictionary<int,Entity>();var active=new Dictionary<int,Episode>();var episodes=new List<Episode>();var hired=new Dictionary<int,uint>();var masks=new uint[9];var known=new bool[9];var ai=new bool[9];var decisions=new Dictionary<int,int>();var baseProbes=new Dictionary<int,uint>();
   var candidates=new StringBuilder("tick,event_ordinal,player,actor,actor_extension,target,target_extension,rejection_reason,actor_x,actor_y,target_x,target_y,limits\r\n");
   var orders=new StringBuilder("tick,event_ordinal,player,actor,generation,action,previous_target,new_target,destination_tile,origin,last_helper_reason,limits\r\n");
   var timeline=new StringBuilder("tick,event_ordinal,player,actor,generation,enemy_base_owner,base_anchor,x,y,task,target,activity,last_helper_reason,limits\r\n");
   Action<int> close=id=>{Episode e;if(active.TryGetValue(id,out e)){episodes.Add(e);active.Remove(id);}};
   int probes=0,choices=0;uint lastFull=0;bool pendingGap=false;
   for(int i=0;i<f.Events.Length/32;i++){
    uint k=f.U(i,0),tick=f.U(i,1),a=f.U(i,2),d=f.U(i,3),v=f.U(i,4),tile=f.U(i,5),c=f.U(i,6),x=f.U(i,7);
    if(k==10&&a>=1&&a<=8){known[a]=true;masks[a]=d;ai[a]=a!=f.Player&&(v&8)!=0&&(v&0x14)==0;}
    if(k==17&&tick>tile&&d>=c&&tick-tile>d-c+64)pendingGap=true;
    if(k==23){if(d==2)hired[(int)a]=x;else hired.Remove((int)a);}
    if(k==7){if((d&1)==0){entities.Remove((int)a);continue;}entities[(int)a]=new Entity{Id=(int)a,Owner=(int)(d>>24),Type=(int)((d>>8)&255),Category=(int)((d>>16)&255),Hp=(int)(c&65535),Task=(int)(c>>16),Target=(int)v,X=(int)(tile&65535),Y=(int)(tile>>16),Generation=x,Tick=tick};}
    if(k==13&&a>0)decisions[(int)a]=(int)d;
    Episode ep;
    if((k==1||k==2)&&c==1&&active.TryGetValue((int)a,out ep)){
     Entity en;if(entities.TryGetValue((int)a,out en)&&en.Generation==ep.Generation&&en.Owner==ep.Player){int reason;decisions.TryGetValue((int)a,out reason);orders.AppendLine(Csv(tick,i,ep.Player,a,ep.Generation,d,ep.LastTarget,v,tile,(x&1)!=0?"mod helper":"native or other source",reason,"canonical order attempt; not acceptance; helper reason may be stale; explicit player request origin not separately certified"));ep.Orders++;if((x&1)!=0)ep.Helper++;else ep.Native++;if(v>0&&ep.LastTarget>0&&v!=ep.LastTarget)ep.Switches++;ep.LastTarget=(int)v;}
    }
    if(k==8&&(x&0x80000000u)==0&&active.TryGetValue((int)a,out ep)){
     int source=(int)((c>>16)&255),victim=(int)((x>>16)&255),before=(int)(v&65535),after=(int)(v>>16);
     Entity en;if(source==ep.Player&&Enemy(source,victim,masks,known)&&entities.TryGetValue((int)a,out en)&&en.Generation==ep.Generation&&before>after){ep.Damage+=before-after;if(after==0){ep.Lethal++;if(((x>>8)&255)==1)ep.BuildingsDestroyed++;}}
    }
    if(k==8&&(x&0x80000000u)==0&&active.TryGetValue((int)d,out ep)){
     Entity en;int before=(int)(v&65535),after=(int)(v>>16);
     if(((x>>16)&255)==ep.Player&&before>after&&entities.TryGetValue((int)d,out en)&&en.Generation==ep.Generation){ep.Received+=before-after;if(after==0)ep.DeathRecorded++;}
    }
    if(k==33){choices++;int reason=(int)((d>>8)&255);string why=reason==0?"visible and reachable":reason==1?"invalid flags":reason==2?"wrong level":reason==3?"not visible to this AI":reason==4?"not detected":"visible but no reachable attack position";
     candidates.AppendLine(Csv(tick,i,d&255,a,x,v,d>>16,why,c&65535,c>>16,tile&65535,tile>>16,"instantaneous native checks; first 16 nearby candidates logged; extension is not persistent replay generation"));
    }
    if(k==32){probes++;baseProbes[(int)a]=tick;if(active.TryGetValue((int)a,out ep)&&ep.Player==(int)(d&255)&&entities.ContainsKey((int)a)&&entities[(int)a].Generation==ep.Generation){ep.Probes++;ep.Visible+=(int)(x&65535);ep.Reachable+=(int)(x>>16);if((x&65535)==0)ep.NoVisible++;if((x>>16)>0&&((d>>8)&255)==0)ep.Ignored++;}}
    if(k!=12||a!=2)continue;
    bool gap=pendingGap||(lastFull!=0&&(tick<lastFull||tick-lastFull>16*8));pendingGap=false;lastFull=tick;
    var present=new HashSet<int>();
    foreach(var en in entities.Values.Where(e=>e.Owner>=1&&e.Owner<=8&&ai[e.Owner]&&Army(e)&&hired.ContainsKey(e.Id)&&hired[e.Id]==e.Generation&&e.Tick==tick)){
     Entity nearest=null;int best=20*20+1;
     foreach(var b in entities.Values.Where(e=>e.Category==1&&e.Hp>0&&e.Tick==tick&&Enemy(en.Owner,e.Owner,masks,known))){int distance=Distance(en,b);if(distance<best){best=distance;nearest=b;}}
     if(nearest==null)continue;present.Add(en.Id);
     if(active.TryGetValue(en.Id,out ep)&&(ep.Generation!=en.Generation||ep.Player!=en.Owner||ep.Enemy!=nearest.Owner)){close(en.Id);ep=null;}
     if(!active.TryGetValue(en.Id,out ep)){ep=new Episode{Player=en.Owner,Actor=en.Id,Type=en.Type,Enemy=nearest.Owner,Base=nearest.Id,Generation=en.Generation,Start=tick,End=tick,StartX=en.X,StartY=en.Y,X=en.X,Y=en.Y,Ordinal=(uint)i,LastTarget=en.Target};active[en.Id]=ep;}
     ep.Gap|=gap;ep.End=tick;ep.Samples++;ep.Travel+=Math.Abs(en.X-ep.X)+Math.Abs(en.Y-ep.Y);ep.X=en.X;ep.Y=en.Y;
     int reason;decisions.TryGetValue(en.Id,out reason);string activity;
     Entity target;bool hostile=en.Target>0&&entities.TryGetValue(en.Target,out target)&&Enemy(en.Owner,target.Owner,masks,known);
     if(en.Task==0){ep.Idle++;activity="idle task observed";}
     else if(en.Task==1&&hostile){ep.Attack++;activity="enemy-target attack task (damage unconfirmed)";}
     else if(en.Task==1){ep.Move++;if(reason==4)ep.Regroup++;activity=reason==4?"movement; last helper reason regroup/recovery":"movement without observed enemy target";}
     else if(en.Task>=50&&en.Task<=69){ep.Spell++;activity="spell task";}
     else{ep.Other++;activity="other native task";}
     timeline.AppendLine(Csv(tick,i,en.Owner,en.Id,en.Generation,nearest.Owner,nearest.Id,en.X,en.Y,en.Task,en.Target,activity,reason,"sampled state; helper reason may be stale; proximity is not proof of visibility or base entry intention"));
    }
    foreach(int id in active.Keys.Where(id=>!present.Contains(id)).ToArray())close(id);
   }
   foreach(int id in active.Keys.ToArray())close(id);
   var text=new StringBuilder("ENEMY BASE ASSAULT REPORT\r\n");text.AppendLine("Recording SHA256: "+f.SourceSha256+"; complete: "+f.Complete+"; format: "+f.Format+".");
   text.AppendLine("All known computer players. Base proximity means within 20 tiles of an enemy building in a full world snapshot, independent of local fog. It does not establish that the attacker could see the base. Episodes join actor/generation and enemy owner; changing the nearest building does not start a new episode. Only confirmed hired identities are included. Scouts are included as reconnaissance may enter a base.");
   text.AppendLine("Activity counts are observations, not measured time spent. Missing samples, disappearance and gaps do not prove retreat or death. Orders are attempts. Damage is attributed only while a matching recorded identity has an open episode. Unit counts and damage are not a complete battle simulation.");
   text.AppendLine("New target checks: "+probes+" actor probes; "+choices+" candidate checks. "+(probes==0?"This older recording has no per-actor visibility/reachability probes; ignored valid targets cannot be established.":"Probes run at most every eight simulation seconds per actor near an enemy base. Candidate details are capped at 16 per probe; summary counts include all nearby candidates. Reachability is an instantaneous native path check, not proof an attack succeeded."));
   var csv=new StringBuilder("player,actor,generation,unit_type,enemy_owner,base_anchor,start_tick,end_tick,start_time,end_time,first_event_ordinal,samples,idle_samples,movement_samples,enemy_target_samples,spell_samples,other_samples,orders,helper_orders,native_orders,target_switches,enemy_hp_damage,lethal_outcomes,buildings_destroyed,hp_damage_received,recorded_lethal_outcomes_received,travel_manhattan,probes,visible_candidate_observations,reachable_candidate_observations,no_visible_probes,idle_with_reachable_probes,clock_gap,candidate_issue\r\n");
   foreach(var player in review.Players.Where(p=>p.IsAi)){
    var list=episodes.Where(e=>e.Player==player.Player).ToList();text.AppendLine("\r\nP"+player.Player+" "+player.Race+": "+list.Count+" sampled episodes, "+list.Select(e=>e.Actor+":"+e.Generation).Distinct().Count()+" unit identities, "+list.Sum(e=>e.Damage)+" enemy HP damage during open episodes; "+list.Sum(e=>e.Idle)+" idle and "+list.Sum(e=>e.Move)+" movement observations.");
    foreach(var e in list.OrderBy(q=>q.Start)){
     string issue=e.Ignored>0?"idle with reachable enemy observed":e.Switches>=4?"frequent target switching":e.Samples>=4&&e.Damage==0&&(e.Idle+e.Move)*2>=e.Samples?"movement/idle near base without attributed damage":e.Attack>=4&&e.Damage==0?"enemy-target tasks without attributed damage":"none flagged";
     text.AppendLine("  "+Time(f,e.Start)+".."+Time(f,e.End)+" #"+e.Actor+"/g"+e.Generation+" type "+e.Type+" near P"+e.Enemy+" base #"+e.Base+": samples "+e.Samples+", idle/move/attack/spell "+e.Idle+"/"+e.Move+"/"+e.Attack+"/"+e.Spell+", damage "+e.Damage+", orders helper/native "+e.Helper+"/"+e.Native+", target switches "+e.Switches+". Candidate: "+issue+(e.Gap?"; clock gap overlaps":"")+".");
     csv.AppendLine(Csv(e.Player,e.Actor,e.Generation,e.Type,e.Enemy,e.Base,e.Start,e.End,Time(f,e.Start),Time(f,e.End),e.Ordinal,e.Samples,e.Idle,e.Move,e.Attack,e.Spell,e.Other,e.Orders,e.Helper,e.Native,e.Switches,e.Damage,e.Lethal,e.BuildingsDestroyed,e.Received,e.DeathRecorded,e.Travel,e.Probes,e.Visible,e.Reachable,e.NoVisible,e.Ignored,e.Gap,issue));
    }
   }
   File.WriteAllText(stem+"-ai-base-assaults.txt",text.ToString(),Encoding.UTF8);File.WriteAllText(stem+"-ai-base-assaults.csv",csv.ToString(),Encoding.UTF8);File.WriteAllText(stem+"-ai-base-timeline.csv",timeline.ToString(),Encoding.UTF8);File.WriteAllText(stem+"-ai-base-target-checks.csv",candidates.ToString(),Encoding.UTF8);File.WriteAllText(stem+"-ai-base-orders.csv",orders.ToString(),Encoding.UTF8);
  }
 }
}