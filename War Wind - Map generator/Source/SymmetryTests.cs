using System;using System.IO;using System.Linq;using System.Drawing;using System.Reflection;using System.Windows.Forms;using WarWindMaps;
class SymmetryTests {
 static int checks,maps;static void Check(bool value,string message){checks++;if(!value)throw new Exception(message);}
 [STAThread]static int Main(string[] args){try{
 string game=args[0],folder=args[1];Directory.CreateDirectory(folder);
 for(int mode=1;mode<=8;mode++)foreach(int size in new[]{96,144,192})foreach(int players in new[]{2,4,6,8}){
 var s=new Settings{Seed="symmetry-test",SymmetryMode=mode,Natural=false,Rotate=true,Players=players,Size=size};var r=Generator.Make(game,s);
 for(int c=0;c<9216;c++)foreach(int t in Generator.Orbit(c,s))Check(r.Land[c]==r.Land[t],"land orbit");
 foreach(Point start in r.Starts)foreach(int kind in new[]{0,1})Check(r.Resources.Where((p,i)=>r.ResourceTypes[i]==kind).Count(p=>(p.X-start.X)*(p.X-start.X)+(p.Y-start.Y)*(p.Y-start.Y)<=196)>=(kind==0?8:3),"starter resources mode="+mode+" size="+size+" players="+players+" start="+start+" kind="+kind);
 Check(r.Coverage>=84.6&&r.Coverage<=85.1,"coverage mode="+mode+" size="+size+" players="+players+" actual="+r.Coverage);Generator.Export(r,Path.Combine(folder,"map"+maps));maps++;
 }
 // Vary terrain, water, corners, seeds and mines beyond the default matrix.
 for(int mode=1;mode<=8;mode++)foreach(int terrain in new[]{3,5,7})foreach(int land in new[]{70,95}){
 var s=new Settings{Seed="mixed-"+mode+"-"+terrain+"-"+land,SymmetryMode=mode,Natural=false,Rotate=true,Players=4,Size=144,Terrain=terrain,Land=land,Corners=true,LandmineDensity=35};Result r=null;for(int attempt=0;attempt<5;attempt++){try{r=Generator.Make(game,s);break;}catch(InvalidDataException e){if(attempt==4)throw;Console.WriteLine("Rejected unsafe seed: "+s.Seed+": "+e.Message);s.Seed+="-retry";}}Generator.Export(r,Path.Combine(folder,"map"+maps));maps++;
 }
 Console.WriteLine("PASS "+checks+" symmetry checks across "+maps+" exported maps.");return 0;
 }catch(Exception e){Console.WriteLine(e);return 1;}}
}


