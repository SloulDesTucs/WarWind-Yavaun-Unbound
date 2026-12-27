using System;using System.IO;using System.Linq;using WarWindMaps;
class WaterFormationTests{
 static int maps,checks;static void Check(bool v,string m){checks++;if(!v)throw new Exception(m);}
 static void Make(string game,string folder,int flags,int size,int players,int symmetry,int land){
 var s=new Settings{Seed="formation-"+flags+"-"+size+"-"+players+"-"+symmetry+"-"+land,WaterFormations=flags,Size=size,Players=players,SymmetryMode=symmetry,Rotate=true,Natural=false,Land=land};
 Result r=null;for(int attempt=0;attempt<4;attempt++){try{r=Generator.Make(game,s);break;}catch(InvalidDataException e){if(attempt==3)throw;Console.WriteLine("Rejected unsafe seed: "+s.Seed+": "+e.Message);s.Seed+="-retry";}}
 Check(Math.Abs(r.Coverage-land)<.6,"land coverage "+s.Seed+" actual="+r.Coverage);
 int lo=(96-size/2)/2,hi=95-lo;
 if(symmetry==0&&land==85){if(flags==2){Check(Enumerable.Range(lo,hi-lo+1).Any(x=>!r.Land[lo*96+x]),"vertical top endpoint");Check(Enumerable.Range(lo,hi-lo+1).Any(x=>!r.Land[hi*96+x]),"vertical bottom endpoint");}if(flags==4){Check(Enumerable.Range(lo,hi-lo+1).Any(y=>!r.Land[y*96+lo]),"horizontal left endpoint");Check(Enumerable.Range(lo,hi-lo+1).Any(y=>!r.Land[y*96+hi]),"horizontal right endpoint");}}
 if(Generator.OpenRivers(s)){Generator.Validate(r,false);maps++;return;}Generator.Export(r,Path.Combine(folder,"map"+maps));Check(File.ReadAllText(Path.Combine(folder,"map"+maps,s.Id+".WSC")).Contains("WaterFormations="+flags),"formation metadata");maps++;
 }
 static int Main(string[]args){try{
 foreach(int flags in new[]{1,2,4,8,16})foreach(int size in new[]{96,144,192})foreach(int players in new[]{2,4,6,8})Make(args[0],args[1],flags,size,players,0,85);
 foreach(int flags in new[]{1,2,4,8,16})foreach(int sym in new[]{1,2,5,7})Make(args[0],args[1],flags,192,4,sym,85);
 foreach(int flags in new[]{1,2,4,8,16})foreach(int land in new[]{70,95})Make(args[0],args[1],flags,144,4,0,land);
 Console.WriteLine("PASS "+checks+" water formation checks across "+maps+" maps.");return 0;
 }catch(Exception e){Console.WriteLine(e);return 1;}}
}
