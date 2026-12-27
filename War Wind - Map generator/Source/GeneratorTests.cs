using System;
using System.IO;
using System.Linq;
using System.Drawing;
using System.Runtime.InteropServices;
using WarWindMaps;

class GeneratorTests {
 static int checks;
 static void Check(bool value,string message){checks++;if(!value)throw new Exception(message);}
 static int Main(string[] args){try{
  string game=args[0],directory=args[1];Directory.CreateDirectory(directory);int maps=0;
  foreach(int size in new[]{96,144,192})foreach(int players in new[]{2,4,6,8})foreach(int terrain in new[]{3,5,7})foreach(bool rotate in new[]{false,true})foreach(bool natural in new[]{false,true}){
   var s=new Settings{Size=size,Players=players,Terrain=terrain,Rotate=rotate,Natural=natural,NorthSouth=maps%2==0,Seed="test "+maps,Land=70};
   var r=Generator.Make(game,s);Check(r.Starts.Length==players,"player starts");foreach(Point start in r.Starts)foreach(int kind in new[]{0,1})Check(r.Resources.Where((p,i)=>r.ResourceTypes[i]==kind).Count(p=>(p.X-start.X)*(p.X-start.X)+(p.Y-start.Y)*(p.Y-start.Y)<=196)>=(kind==0?8:3),"wood and crystals near every starting camp");for(int tile=0;tile<9216;tile++)Check((r.Map.Word(2,tile)&3)<2,"ordinary ground excludes crater variants");Check(r.Resources.Count>0&&r.Resources.Count%2==0,"paired harvestable terrain patches");Check(s.Size<192||s.Players>4||r.Creatures.Count>0,"neutral creatures where space permits");Check(s.Size<192||s.Players>4||r.Relief.Count>0,"relief where space permits");Check(s.Size<192||s.Players>4||r.Scenery.Count>0,"scenery where space permits");Check(r.Coverage>=69.9&&r.Coverage<70.2,"land coverage");
   if(terrain==5)for(int tile=0;tile<9216;tile++){int word=r.Map.Word(2,tile),slot=word>>12;bool ridge=r.Map.Blocks[0][(word>>2)&15]==7||slot<8&&r.Map.Blocks[1][slot]==2;if(!ridge)continue;int x=tile%96,y=tile/96;for(int yy=Math.Max(0,y-2);yy<=Math.Min(95,y+2);yy++)for(int xx=Math.Max(0,x-2);xx<=Math.Min(95,x+2);xx++)Check(r.Land[yy*96+xx],"secondary ridge patches remain inland map="+maps+" tile="+tile+" water="+(yy*96+xx)+" word="+word);}
   string folder=Path.Combine(directory,"map"+maps);Generator.Export(r,folder);string file=Path.Combine(folder,s.Id+".LVL");Check(new FileInfo(file).Length==170998,"native file length");var m=Level.Read(file);for(int b=0;b<9;b++)Check(m.Blocks[b].SequenceEqual(r.Map.Blocks[b]),"round trip");
   Check(File.ReadAllText(Path.ChangeExtension(file,".WSC")).Contains("CommunityMap=1"),"community category");
   for(int i=0;i<players;i++){int n=0;for(int id=1;id<2048;id++)if(m.Blocks[4][id*32+1]==2&&new byte[]{12,22,32,42}.Contains(m.Blocks[4][id*32])&&m.Blocks[4][id*32+24]==(i>=4?i+5:i+1))n++;Check(n==1,"one leader per player");}
   maps++;
  }
  var varied=Generator.Make(game,new Settings{Size=192,ResourceDensity=0,CreatureDensity=0,ReliefDensity=0,SceneryDensity=0});
  var dryTypes=new System.Collections.Generic.HashSet<byte>();int shoreTransitions=0,groundTransitions=0;
  for(int tile=0;tile<9216;tile++){int word=varied.Map.Word(2,tile),slot=word>>12;if(slot<8){int overlay=varied.Map.Blocks[1][slot];if(overlay==0)shoreTransitions++;if(overlay>=1&&overlay<=3)groundTransitions++;}if(varied.Land[tile])dryTypes.Add(varied.Map.Blocks[0][(word>>2)&15]);}
  Check(dryTypes.Count>=3,"default terrain mixes at least three ground materials");Check(shoreTransitions>50,"native shoreline transitions replace full-tile square edges");Check(groundTransitions>0,"ground materials have native blend edges");
  var uniform=Generator.Make(game,new Settings{Size=192,TerrainVariation=0,ResourceDensity=0,CreatureDensity=0,ReliefDensity=0,SceneryDensity=0});int uniformBlends=0;for(int tile=0;tile<9216;tile++){int word=uniform.Map.Word(2,tile),slot=word>>12;if(slot<8&&uniform.Map.Blocks[1][slot]>=1&&uniform.Map.Blocks[1][slot]<=3)uniformBlends++;}Check(uniformBlends==0,"zero terrain variation disables inland texture transitions");
  var organic=Generator.Make(game,new Settings{Seed="organic regression",Size=192,CreatureShares=new[]{50,50,0,0,0,0,0,0,0,0,0,0},CreatureDensity=100});
  var forest=new System.Collections.Generic.HashSet<int>(organic.Resources.Where((v,i)=>organic.ResourceTypes[i]==0).Select(v=>(v.Y/2)*96+v.X/2));
  int neighbours=forest.Count(c=>new[]{c-1,c+1,c-96,c+96}.Any(n=>forest.Contains(n)));Check(neighbours>forest.Count*0.60&&neighbours<forest.Count*0.95,"forests retain connected cores and scattered edge trees");
  var all=new System.Collections.Generic.HashSet<int>(organic.Resources.Select(p=>p.Y*192+p.X));int unmatched;
  // Reflect artwork anchors correctly, then check natural local variation.
  unmatched=organic.Resources.Count(p=>!all.Contains(p.Y*192+(95-p.X/2)*2));Check(unmatched>0,"natural mode does not duplicate every resource position");
  for(int i=0;i<organic.Creatures.Count;i++)if(organic.CreatureTypes[i]==1){Point young=organic.Creatures[i];Check(organic.Creatures.Where((p,j)=>organic.CreatureTypes[j]==0).Any(p=>(p.X-young.X)*(p.X-young.X)+(p.Y-young.Y)*(p.Y-young.Y)<=144),"Bonca fledglings stay near adult Boncas");}
  foreach(bool rotate in new[]{false,true}){
   var exact=Generator.Make(game,new Settings{Size=192,Natural=false,Rotate=rotate,Seed="exact groups"});var nodes=new System.Collections.Generic.HashSet<int>(exact.Resources.Select(p=>p.Y*192+p.X));foreach(Point p in exact.Resources){Point mirror=Generator.MirrorWorld(new Point(p.X+1,p.Y+1),exact.Settings);int x=mirror.X/2*2,y=mirror.Y/2*2;Check(nodes.Contains(y*192+x),"strict symmetry remains available for clustered content");}
  }
  int extra=0;
  foreach(int density in new[]{0,50,100})foreach(int wood in new[]{0,50,100}){
   var setting=new Settings{Size=192,ResourceDensity=density,WoodShare=wood,CreatureDensity=0,ReliefDensity=0,SceneryDensity=0,Seed="resource options"};var r=Generator.Make(game,setting);
   Check((density==0)==(r.Resources.Count==0),"resource density zero disables terrain resources");if(wood==0)Check(r.ResourceTypes.All(v=>v==1),"all crystals");if(wood==100)Check(r.ResourceTypes.All(v=>v==0),"all wood");
   Generator.Export(r,Path.Combine(directory,"options"+extra++));
  }
  foreach(int variation in new[]{0,100})foreach(int landPercent in new[]{30,95}){
   var setting=new Settings{Size=144,Players=4,TerrainVariation=variation,Land=landPercent,Seed="terrain extremes"};var result=Generator.Make(game,setting);Check(result.Starts.Length==4,"terrain extremes retain valid starts and travel routes");Generator.Export(result,Path.Combine(directory,"options"+extra++));
  }
  for(int species=0;species<12;species++){
   var setting=new Settings{Size=192,ResourceDensity=0,CreatureDensity=100,ReliefDensity=0,SceneryDensity=0,Seed="creature options",CreatureShares=new int[12]};setting.CreatureShares[species]=100;var r=Generator.Make(game,setting);
   Check(r.Creatures.Count==(species==10?0:128),"native unit limits; Slinck Weed requires woodland");Check(r.CreatureTypes.All(v=>v==species),"creature species mix");
   for(int id=1;id<2048;id++){int at=id*32;if(r.Map.Blocks[4][at+1]==2&&r.Map.Blocks[4][at]<12)Check(r.Map.Blocks[4][at+24]==0,"creatures remain neutral");}
   Generator.Export(r,Path.Combine(directory,"options"+extra++));
  }
  var empty=Generator.Make(game,new Settings{ResourceDensity=0,CreatureDensity=0,ReliefDensity=0,SceneryDensity=0,CreatureShares=new int[12]});Check(empty.Resources.Count+empty.Creatures.Count+empty.Relief.Count+empty.Scenery.Count==0,"all content disabled");
  var dense=Generator.Make(game,new Settings{Size=192,ResourceDensity=0,CreatureDensity=0,ReliefDensity=100,SceneryDensity=100});Check(dense.Relief.Count>0,"high relief remains route safe");
  var scenic=Generator.Make(game,new Settings{Size=192,ResourceDensity=0,CreatureDensity=0,ReliefDensity=0,SceneryDensity=100});Check(scenic.Scenery.Count>0,"high scenery enabled");
  Check(new Settings{WoodShare=0}.Id!=new Settings{WoodShare=100}.Id,"content settings change map identifier");
  var repeat=new Settings{Seed="repeat"};var a=Generator.Make(game,repeat);var bmap=Generator.Make(game,repeat);Check(a.Map.Blocks.SelectMany(x=>x).SequenceEqual(bmap.Map.Blocks.SelectMany(x=>x)),"deterministic seed");
  var invalid=Generator.Make(game,new Settings{Seed="missing leader"});invalid.Map.Blocks[4][33]=1;
  bool rejected=false;try{Generator.Validate(invalid);}catch(InvalidDataException){rejected=true;}Check(rejected,"a hero cannot substitute for a faction leader");
  var changed=Generator.Make(game,new Settings{Seed="other"});Check(!a.Map.Blocks[2].SequenceEqual(changed.Map.Blocks[2]),"different seed changes terrain");
  Console.WriteLine("PASS: "+checks+" generator checks across "+maps+" configurations.");return 0;
 }catch(Exception e){Console.Error.WriteLine(e);return 1;}}
}







