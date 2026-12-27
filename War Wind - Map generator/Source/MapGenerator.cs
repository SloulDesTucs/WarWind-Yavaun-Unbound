using System;
using System.IO;
using System.Text;
using System.Linq;
using System.Drawing;
using System.Drawing.Imaging;
using System.Collections.Generic;
using System.Windows.Forms;

namespace WarWindMaps {
public sealed class Settings {
 public string Name="", Seed=Guid.NewGuid().ToString("N").Substring(0,8);
 public int Size=192, Players=8, Land=85, Terrain=5, MapType=0;
 public bool WaveMode {get{return MapType==1||MapType==2;}}
 public int ConvoyDirection=0,ConvoyFirstSeconds=60,ConvoyInterval=120,ConvoyUnits=4,ConvoyLossLimit=21;
 public int SurvivalSeconds=0;
 public int WaveSeconds=120,WaveGroups=2,WaveUnits=4,FirstWaveSeconds=480,StartingResources=5000;
 public int LandmineDensity=0, ResourceDensity=40, WoodShare=70, CreatureDensity=15, ReliefDensity=10, SceneryDensity=20, TerrainVariation=65;
 public int[] WaveCreatureShares={0,0,0,0,0,0,0,100,0,0,0,0};
 public int[] CreatureShares={35,15,0,0,0,0,0,0,0,0,35,0};
 public static readonly string[] CreatureNames={"Bonca","Bonca Fledgling","Countenance","Dinge Vermin","Foul Fess","Ionic Brakus","Mondra'Harth","Rubble Fiend","Ruin Smoke","Retch Cloud","Slinck Weed","Snipethorn"};
 public bool Rotate, NorthSouth, Corners, Natural=true;
 internal bool LegacyWater;
 internal Point[] IslandAnchors;internal int InnerRadius;
 public int WaterFormations; // flags: centred, vertical, horizontal, spiral, diagonal; zero selects automatic
 public int SymmetryMode; // 0: legacy pair, 1: quarter-turn, 2: radial, 3/4: translated halves, 5/6: diagonal mirrors
 public string SymmetryName { get {switch(SymmetryMode){case 1:return "Quarter-turn";case 2:return "Radial";case 3:return "Translation left/right";case 4:return "Translation top/bottom";case 5:return "Mirror main diagonal";case 6:return "Mirror other diagonal";case 7:return "Mirror left/right";case 8:return "Mirror top/bottom";default:return Natural?"Natural balance":Rotate||Corners?"Half-turn":NorthSouth?"Mirror top/bottom":"Mirror left/right";}}}
 public string AutomaticName { get { string text=new string(Seed.Where(c=>c>32&&c<=126&&c!='=').Take(12).ToArray());return Players+"P-"+text+"-"+Id.Substring(2); } }
 public uint Key { get { uint h=2166136261;foreach(char c in Seed){h^=c;h*=16777619;}return h; } }
 public string Id { get { uint h=Key;foreach(int n in new[]{Size,Players,Land,Terrain,Rotate?1:0,NorthSouth?1:0,ResourceDensity,WoodShare,CreatureDensity,ReliefDensity,SceneryDensity,TerrainVariation,LandmineDensity}.Concat(CreatureShares).Concat(WaveMode?WaveCreatureShares:new int[0]).Concat(new[]{Natural?1:0,Corners?1:0,SymmetryMode,WaterFormations,MapType==1?22:21,MapType,WaveSeconds,WaveGroups,WaveUnits,FirstWaveSeconds,StartingResources,SurvivalSeconds,1,ConvoyDirection,ConvoyFirstSeconds,ConvoyInterval,ConvoyUnits,ConvoyLossLimit}))h=Generator.Hash(h^(uint)n);return "CM"+h.ToString("X8"); } }
}
public sealed class Level {
 public static readonly int[] Widths={1,1,2,2,32,40,6,27,4}, Counts={8,8,9216,36864,2048,255,50,100,1};
 public byte[][] Blocks=new byte[9][];
 public Level(){for(int i=0;i<9;i++)Blocks[i]=new byte[Widths[i]*Counts[i]];}
 public static Level Read(string path){using(var f=new BinaryReader(File.OpenRead(path))){if(Encoding.ASCII.GetString(f.ReadBytes(6))!="WARMAP"||f.ReadUInt32()!=1)throw new InvalidDataException("Unsupported map file.");var m=new Level();for(int i=0;i<9;i++){if(f.ReadInt32()!=Widths[i]||f.ReadInt32()!=Counts[i])throw new InvalidDataException("Unexpected map block "+i);m.Blocks[i]=f.ReadBytes(Widths[i]*Counts[i]);if(m.Blocks[i].Length!=Widths[i]*Counts[i])throw new InvalidDataException("Incomplete map.");}if(f.BaseStream.Position!=f.BaseStream.Length)throw new InvalidDataException("Unexpected map trailer.");return m;}}
 public void Save(string path){using(var f=new BinaryWriter(File.Create(path))){f.Write(Encoding.ASCII.GetBytes("WARMAP"));f.Write(1);for(int i=0;i<9;i++){f.Write(Widths[i]);f.Write(Counts[i]);f.Write(Blocks[i]);}}}
 public ushort Word(int block,int i){return BitConverter.ToUInt16(Blocks[block],i*2);}
 public void Word(int block,int i,int value){Blocks[block][i*2]=(byte)value;Blocks[block][i*2+1]=(byte)(value>>8);}
}
public sealed class PathEdit {public bool Bridge,Mine,Wall,LegacyBridgeRoads;public int Resource=-1;public int Tool {get{return Resource==0?6:Resource==1?5:Mine?4:Wall?3:Bridge?1:2;}}public List<Point> Points=new List<Point>();}
public sealed class Result {
 public Settings Settings;public Level Map;public bool Imported;public bool[] Land=new bool[9216];public Point[] Starts;public int[] StartNumbers;public List<Point> Resources=new List<Point>();public List<int> ResourceTypes=new List<int>();
 public List<Point> Mines=new List<Point>();
 public List<Point> Creatures=new List<Point>(),Relief=new List<Point>(),Scenery=new List<Point>();public List<int> CreatureTypes=new List<int>();public HashSet<int> Blocked=new HashSet<int>();public bool[] Reserved=new bool[9216];
 public bool[] IslandWater;public Result EditorBase;public List<PathEdit> Edits=new List<PathEdit>();public Dictionary<Point,int> Roads=new Dictionary<Point,int>(),Bridges=new Dictionary<Point,int>(),Walls=new Dictionary<Point,int>();
 public string FileId {get {if(Edits.Count==0)return Settings.Id;uint h=Settings.Key;foreach(var e in Edits){h=Generator.Hash(h^(e.Resource>=0?(e.Resource==0?5347u:6299u):e.Wall?2311u:e.Mine?1777u:e.Bridge?991u:337u));if(e.Bridge&&!e.LegacyBridgeRoads)h=Generator.Hash(h^4199u);foreach(Point p in e.Points)h=Generator.Hash(h^(uint)(p.Y*192+p.X));}return "CM"+Generator.Hash(h^Convert.ToUInt32(Settings.Id.Substring(2),16)).ToString("X8");}}
 public double Coverage;public string Report;
}
// Versioned, bounded recipe format. Bump Revision whenever generation or edit replay changes.
public static class MapCode {
 const int Revision=4,Limit=4*1024*1024;
 static System.Reflection.FieldInfo[] Fields {get{return typeof(Settings).GetFields(System.Reflection.BindingFlags.Instance|System.Reflection.BindingFlags.Public).OrderBy(f=>f.Name,StringComparer.Ordinal).ToArray();}}
 static byte[] Digest(byte[] bytes){using(var hash=System.Security.Cryptography.SHA256.Create())return hash.ComputeHash(bytes);}
 static byte[] MapDigest(Result r){using(var stream=new MemoryStream())using(var w=new BinaryWriter(stream)){foreach(var block in r.Map.Blocks)w.Write(block);foreach(var start in r.Starts){w.Write(start.X);w.Write(start.Y);}foreach(int number in r.StartNumbers)w.Write(number);w.Flush();return Digest(stream.ToArray());}}
 public static string Encode(Result r,string name=null){if(r==null)throw new InvalidOperationException("Generate a preview first.");byte[] payload;using(var stream=new MemoryStream())using(var w=new BinaryWriter(stream,Encoding.UTF8)){w.Write(Revision);var fields=Fields;w.Write(fields.Length);foreach(var f in fields){w.Write(f.Name);object value=f.Name=="Name"&&name!=null?name:f.GetValue(r.Settings);if(f.FieldType==typeof(string))w.Write((string)value);else if(f.FieldType==typeof(int))w.Write((int)value);else if(f.FieldType==typeof(bool))w.Write((bool)value);else if(f.FieldType==typeof(int[])){var values=(int[])value;w.Write(values.Length);foreach(int v in values)w.Write(v);}else throw new InvalidDataException("Unsupported map setting.");}w.Write(r.StartNumbers.Length);foreach(int n in r.StartNumbers)w.Write(n);w.Write(r.Edits.Count);foreach(var edit in r.Edits){w.Write((byte)(edit.Resource>=0?(edit.Resource==0?5:4):edit.Wall?3:edit.Mine?2:edit.Bridge?1:0));w.Write(edit.LegacyBridgeRoads);w.Write(edit.Points.Count);foreach(var p in edit.Points){w.Write((short)p.X);w.Write((short)p.Y);}}w.Write(MapDigest(r));w.Flush();payload=stream.ToArray();}if(payload.Length>Limit)throw new InvalidDataException("This map has too many edits for a map code.");using(var stream=new MemoryStream()){stream.Write(Digest(payload),0,32);using(var zip=new System.IO.Compression.DeflateStream(stream,System.IO.Compression.CompressionMode.Compress,true))zip.Write(payload,0,payload.Length);return "WWMC1-"+Convert.ToBase64String(stream.ToArray()).TrimEnd('=').Replace('+','-').Replace('/','_');}}
 static int Count(BinaryReader reader,int max){int n=reader.ReadInt32();if(n<0||n>max)throw new InvalidDataException("Invalid map code length.");return n;}
 public static Result Decode(string text,string game){try{return DecodeCore(text,game);}catch(EndOfStreamException){throw new InvalidDataException("The map code is incomplete.");}catch(FormatException){throw new InvalidDataException("The map code is damaged or incomplete.");}}
 static Result DecodeCore(string text,string game){text=(text??"").Trim().Trim('\uFEFF','"','\'','`');if(text.Length>2*Limit)throw new InvalidDataException("Map code is too large.");text=new string(text.Where(c=>!char.IsWhiteSpace(c)).ToArray());if(!text.StartsWith("WWMC1-",StringComparison.Ordinal)){if(text.StartsWith("WWMC",StringComparison.OrdinalIgnoreCase))throw new InvalidDataException("This map-code format is not supported.");throw new InvalidDataException("Paste the complete map code beginning WWMC1-. A map name or ordinary seed does not contain your drawings.");}if(text.Length>2*Limit)throw new InvalidDataException("Map code is too large.");string base64=text.Substring(6).Replace('-','+').Replace('_','/');base64=base64.PadRight((base64.Length+3)/4*4,'=');byte[] packed=Convert.FromBase64String(base64);if(packed.Length<33)throw new InvalidDataException("Map code is incomplete.");byte[] payload;using(var input=new MemoryStream(packed,32,packed.Length-32))using(var zip=new System.IO.Compression.DeflateStream(input,System.IO.Compression.CompressionMode.Decompress))using(var output=new MemoryStream()){var buffer=new byte[8192];int read;while((read=zip.Read(buffer,0,buffer.Length))>0){if(output.Length+read>Limit)throw new InvalidDataException("Map code is too large.");output.Write(buffer,0,read);}payload=output.ToArray();}if(!Digest(payload).SequenceEqual(packed.Take(32)))throw new InvalidDataException("Map code is damaged or incomplete.");using(var input=new MemoryStream(payload))using(var reader=new BinaryReader(input,Encoding.UTF8)){int revision=reader.ReadInt32();if(revision<1||revision>Revision)throw new InvalidDataException("This map code is not compatible with this generator.");var settings=new Settings();var fields=Fields;if(Count(reader,128)!=fields.Length)throw new InvalidDataException("This map-code settings format is not supported.");foreach(var f in fields){if(reader.ReadString()!=f.Name)throw new InvalidDataException("This map-code settings format is not supported.");object value;if(f.FieldType==typeof(string)){string str=reader.ReadString();if(str.Length>(f.Name=="Seed"?48:32))throw new InvalidDataException("Map code text is too long.");value=str;}else if(f.FieldType==typeof(int))value=reader.ReadInt32();else if(f.FieldType==typeof(bool))value=reader.ReadBoolean();else{if(Count(reader,12)!=12)throw new InvalidDataException("Invalid creature mix in map code.");var values=new int[12];for(int i=0;i<12;i++)values[i]=reader.ReadInt32();value=values;}f.SetValue(settings,value);}settings.LegacyWater=revision<4;int numberCount=Count(reader,8);var numbers=new int[numberCount];for(int i=0;i<numbers.Length;i++){numbers[i]=reader.ReadInt32();if(numbers[i]<0||numbers[i]>settings.Players)throw new InvalidDataException("Invalid player number in map code.");}int count=Count(reader,4096),total=0;var edits=new List<PathEdit>();for(int i=0;i<count;i++){byte kind=reader.ReadByte();if(kind>(revision>=3?5:3))throw new InvalidDataException("Unknown drawing tool in map code.");bool legacy=revision==1?kind==1:reader.ReadBoolean();int points=Count(reader,200000);total+=points;if(points==0||total>200000)throw new InvalidDataException("Too many drawing points in map code.");var edit=new PathEdit{Wall=kind==3,Mine=kind==2,Bridge=kind==1,LegacyBridgeRoads=legacy,Resource=kind==4?1:kind==5?0:-1};for(int j=0;j<points;j++){int x=reader.ReadInt16(),y=reader.ReadInt16();if(x<0||x>=192||y<0||y>=192)throw new InvalidDataException("Drawing point is outside the map.");edit.Points.Add(new Point(x,y));}edits.Add(edit);}byte[] expected=reader.ReadBytes(32);if(expected.Length!=32||input.Position!=input.Length)throw new InvalidDataException("Map code is incomplete or has extra data.");var result=Generator.Make(game,settings);if(numbers.Length!=result.Starts.Length)throw new InvalidDataException("Incorrect starting-position count in map code.");result.StartNumbers=numbers;result.Edits.AddRange(edits);if(edits.Count>0)Generator.RebuildPaths(result,game);if(!MapDigest(result).SequenceEqual(expected))throw new InvalidDataException("This map could not be recreated exactly. Its generation rules or game map assets differ.");return result;}}
}
public static class SeedStore {
 public static void Append(string path,string seed){if(string.IsNullOrEmpty(seed)||seed.Length>48||seed.IndexOfAny(new[]{'\r','\n'})>=0)throw new InvalidDataException("Enter a seed of 1 to 48 characters before storing it.");using(var stream=new FileStream(path,FileMode.OpenOrCreate,FileAccess.ReadWrite,FileShare.Read)){string separator="";if(stream.Length>0){stream.Position=stream.Length-1;if(stream.ReadByte()!=10)separator="\r\n";}stream.Position=stream.Length;byte[] bytes=new UTF8Encoding(false).GetBytes(separator+seed+"\r\n");stream.Write(bytes,0,bytes.Length);stream.Flush(true);}}
}
public static class MapCodeStore {
 public static int Append(string path,string code){if(string.IsNullOrEmpty(code)||!code.StartsWith("WWMC1-",StringComparison.Ordinal)||code.Any(char.IsWhiteSpace))throw new InvalidDataException("Generate a valid map code before storing it.");using(var stream=new FileStream(path,FileMode.OpenOrCreate,FileAccess.ReadWrite,FileShare.Read)){int highest=0;using(var reader=new StreamReader(stream,Encoding.UTF8,true,4096,true)){string line;while((line=reader.ReadLine())!=null){line=line.Trim();int number;if(line.StartsWith("Map code ",StringComparison.Ordinal)&&line.EndsWith(":",StringComparison.Ordinal)&&int.TryParse(line.Substring(9,line.Length-10),out number)&&number>highest)highest=number;}}if(highest==int.MaxValue)throw new InvalidDataException("The map-code list has reached its numbering limit.");string separator="";if(stream.Length>0){stream.Position=stream.Length-1;separator=stream.ReadByte()==10?"\r\n":"\r\n\r\n";}stream.Position=stream.Length;int next=highest+1;byte[] bytes=new UTF8Encoding(false).GetBytes(separator+"Map code "+next+":\r\n"+code+"\r\n");stream.Write(bytes,0,bytes.Length);stream.Flush(true);return next;}}
}
public sealed class Generator {
 public static uint Hash(uint n){n^=n>>16;n*=0x7feb352d;n^=n>>15;n*=0x846ca68b;return n^(n>>16);}
 static int Cell(int x,int y){return y*96+x;}
 public static Point Transform(Point p,Settings s,int max){
  int x=p.X,y=p.Y;
  if(s.SymmetryMode==3||s.SymmetryMode==4){int length=s.Size/2;if(max==191)length=s.Size;int lo=(max+1-length)/2,half=length/2;if(x<lo||y<lo||x>=lo+length||y>=lo+length)return p;if(s.SymmetryMode==3)x=lo+((x-lo+half)%length+length)%length;else y=lo+((y-lo+half)%length+length)%length;}
  else if(s.SymmetryMode==7)x=max-x;
  else if(s.SymmetryMode==8)y=max-y;
  else if(s.SymmetryMode==5){int t=x;x=y;y=t;}
  else if(s.SymmetryMode==6){int t=x;x=max-y;y=max-t;}
  else if(s.SymmetryMode==1||s.SymmetryMode==2||s.Rotate||s.Corners){x=max-x;y=max-y;}
  else if(s.NorthSouth)y=max-y;else x=max-x;
  return new Point(x,y);
 }
 static int Reflect(int cell,Settings s){Point p=Transform(new Point(cell%96,cell/96),s,95);return Cell(p.X,p.Y);}
 public static int[] Orbit(int cell,Settings s){
  if(s.SymmetryMode!=1&&s.SymmetryMode!=2)return new[]{cell,Reflect(cell,s)}.Distinct().ToArray();
  int x=cell%96,y=cell/96;var list=new List<int>();for(int i=0;i<4;i++){list.Add(Cell(x,y));if(s.SymmetryMode==2)list.Add(Cell(y,x));int t=x;x=95-y;y=t;}return list.Distinct().ToArray();
 }
 static int Canon(int cell,Settings s){return Orbit(cell,s).Min();}
 static int VertexCanon(int x,int y,Settings s){
  if(s.SymmetryMode==1||s.SymmetryMode==2){var list=new List<int>();for(int i=0;i<4;i++){list.Add(y*97+x);if(s.SymmetryMode==2)list.Add(x*97+y);int t=x;x=96-y;y=t;}return list.Min();}
  if(s.SymmetryMode==3||s.SymmetryMode==4){int length=s.Size/2,lo=(96-length)/2;if(x<lo||y<lo||x>lo+length||y>lo+length)return y*97+x;if(s.SymmetryMode==3)x=lo+((x-lo)%(length/2)+length/2)%(length/2);else y=lo+((y-lo)%(length/2)+length/2)%(length/2);return y*97+x;}
  Point p=Transform(new Point(x,y),s,96);return Math.Min(y*97+x,p.Y*97+p.X);
 }
 static void SymmetricVertices(bool[] field,Settings s){if(s.SymmetryMode==0)return;var source=(bool[])field.Clone();for(int y=0;y<=96;y++)for(int x=0;x<=96;x++)field[y*97+x]=source[VertexCanon(x,y,s)];}
 static double Noise(int x,int y,uint key,int step){int a=x/step,b=y/step;double fx=(double)(x%step)/step,fy=(double)(y%step)/step;fx=fx*fx*(3-2*fx);fy=fy*fy*(3-2*fy);Func<int,int,double> v=(xx,yy)=>(Hash(key^(uint)(xx*73856093)^(uint)(yy*19349663))&0xffff)/65535.0;return (v(a,b)*(1-fx)+v(a+1,b)*fx)*(1-fy)+(v(a,b+1)*(1-fx)+v(a+1,b+1)*fx)*fy;}
 static IEnumerable<int> Neighbours(int c){int x=c%96,y=c/96;if(x>0)yield return c-1;if(x<95)yield return c+1;if(y>0)yield return c-96;if(y<95)yield return c+96;}
 static void Require(bool[] land,int cell,Settings s){foreach(int c in Orbit(cell,s))land[c]=true;}
 static void Disc(bool[] land,int x,int y,int radius,Settings s,int lo,int hi){for(int yy=Math.Max(lo,y-radius);yy<=Math.Min(hi,y+radius);yy++)for(int xx=Math.Max(lo,x-radius);xx<=Math.Min(hi,x+radius);xx++)if((xx-x)*(xx-x)+(yy-y)*(yy-y)<=radius*radius)Require(land,Cell(xx,yy),s);}
 static void Line(bool[] land,Point a,Point b,int radius,Settings s,int lo,int hi){int n=Math.Max(Math.Abs(a.X-b.X),Math.Abs(a.Y-b.Y));double length=Math.Max(1,Math.Sqrt((b.X-a.X)*(b.X-a.X)+(b.Y-a.Y)*(b.Y-a.Y))),bend=3+Hash(s.Key^(uint)(a.X*97+a.Y))%4;for(int i=0;i<=n;i++){double t=(double)i/Math.Max(1,n),offset=Math.Sin(t*Math.PI)*Math.Sin(t*Math.PI*2+((s.Key%13)*.3))*bend;Disc(land,(int)Math.Round(a.X+(b.X-a.X)*t-(b.Y-a.Y)/length*offset),(int)Math.Round(a.Y+(b.Y-a.Y)*t+(b.X-a.X)/length*offset),radius,s,lo,hi);}}
 // Reject local cuts that would sever land or strand a single land tile.
 static void ProtectedLine(bool[] land,Point a,Point b,int radius,Settings s,int lo,int hi){
  if(s.WaterFormations==0){Line(land,a,b,radius,s,lo,hi);return;}
  int n=Math.Max(Math.Abs(a.X-b.X),Math.Abs(a.Y-b.Y));for(int i=0;i<=n;i++){double t=(double)i/Math.Max(1,n);Disc(land,(int)Math.Round(a.X+(b.X-a.X)*t),(int)Math.Round(a.Y+(b.Y-a.Y)*t),radius,s,lo,hi);}
 }
 static bool RemoveWaterPair(Result r,int c){
  int[] orbit=Orbit(c,r.Settings);if(orbit.Any(t=>!r.Land[t]||r.Reserved[t]))return false;
  if(OpenRivers(r.Settings)||IslandFormation(r.Settings)||r.Settings.WaterFormations==128||r.Settings.WaterFormations==256){foreach(int t in orbit)r.Land[t]=false;return true;}
  if(r.Settings.WaterFormations!=0){bool check=false;foreach(int t in orbit){r.Land[t]=false;if(!LinkedNeighbours(r.Land,t))check=true;}if(!check||ConnectedLand(r.Land))return true;foreach(int t in orbit)r.Land[t]=true;return false;}
  var removed=new List<int>();foreach(int t in orbit){r.Land[t]=false;removed.Add(t);if(!LinkedNeighbours(r.Land,t)){foreach(int v in removed)r.Land[v]=true;return false;}}return true;
 }
 static bool ConnectedLand(bool[] land){
  int first=Array.FindIndex(land,t=>t);if(first<0)return false;var seen=new bool[9216];var queue=new int[9216];int head=0,tail=1;queue[0]=first;seen[first]=true;
  while(head<tail){int c=queue[head++],x=c%96,y=c/96;int n=c-1;if(x>0&&land[n]&&!seen[n]){seen[n]=true;queue[tail++]=n;}n=c+1;if(x<95&&land[n]&&!seen[n]){seen[n]=true;queue[tail++]=n;}n=c-96;if(y>0&&land[n]&&!seen[n]){seen[n]=true;queue[tail++]=n;}n=c+96;if(y<95&&land[n]&&!seen[n]){seen[n]=true;queue[tail++]=n;}}
  int count=0;for(int i=0;i<9216;i++)if(land[i])count++;return tail==count;
 }
 static bool LinkedNeighbours(bool[] land,int c){
  int x=c%96,y=c/96;var adjacent=Neighbours(c).Where(n=>land[n]).ToList();if(adjacent.Count==0)return false;
  var seen=new HashSet<int>{adjacent[0]};var open=new Queue<int>();open.Enqueue(adjacent[0]);
  while(open.Count>0)foreach(int n in Neighbours(open.Dequeue()))if(Math.Abs(n%96-x)<=1&&Math.Abs(n/96-y)<=1&&land[n]&&seen.Add(n))open.Enqueue(n);
  return adjacent.All(n=>seen.Contains(n));
 }
 static double WaterScore(int c,Settings s,int lo,int hi){
  if(IslandFormation(s))return Orbit(c,s).Max(t=>IslandScore(t,s,lo,hi));
  if(s.WaterFormations!=0)return Orbit(c,s).Max(t=>FormationScore(t,s,lo,hi));
  c=Canon(c,s);double x=(c%96-47.5)/(hi-lo),y=(c/96-47.5)/(hi-lo),noise=Noise(c%96,c/96,s.Key^831,7)*.10;
  int style=(int)(Hash(s.Key^541)%(s.Land<60?3u:5u));
  if(style==0)return -Math.Sqrt(x*x*1.4+y*y*.8)+noise;
  if(s.Land<60&&style==1){double bend=Math.Sin(y*11+(s.Key%17))*.15;return -Math.Abs(x-bend)-Math.Max(0,Math.Abs(y)-.32)*2+noise;}if(s.Land>=60&&style>=1&&style<=3){double bend=Math.Sin(y*12+(s.Key%17))*.19+Math.Sin(y*23)*.035;return -Math.Abs(x-bend)-Math.Max(0,Math.Abs(y)-.44)*3+noise*.20;}
  double best=-100;for(int i=0;i<4;i++){uint key=Hash(s.Key^(uint)(i*7919));double px=((key&255)/255.0-.5)*.58,py=(((key>>8)&255)/255.0-.5)*.58;best=Math.Max(best,-Math.Sqrt((x-px)*(x-px)+(y-py)*(y-py)));}return best+noise;
 }
 public static bool IslandFormation(Settings s){return s.WaterFormations==32||s.WaterFormations==64;}
 // Twist the partition coordinates so channels meander together instead of following straight Voronoi bisectors.
 static PointF IslandCoordinates(int cell,Settings s,int lo,int hi){
  double span=hi-lo+1,x=cell%96-47.5,y=cell/96-47.5,r=Math.Sqrt(x*x+y*y)/span;
  double phase=(s.Key%997)/997.0*2*Math.PI;
  bool rotational=s.SymmetryMode==1||s.SymmetryMode==0&&(s.Natural||s.Rotate||s.Corners);
  if(rotational){double angle=(s.Players>4?.45:1)*(.32*Math.Sin(r*13+phase)+.13*Math.Sin(r*25+phase*.7)),cos=Math.Cos(angle),sin=Math.Sin(angle),a=x*cos-y*sin;y=x*sin+y*cos;x=a;}
  else {x+=(Noise(cell%96,cell/96,s.Key^71,18)-.5)*span*.10;y+=(Noise(cell%96,cell/96,s.Key^97,18)-.5)*span*.10;}
  return new PointF((float)(x+47.5),(float)(y+47.5));
 }
 static void PrepareIslands(Result r,int lo,int hi){
  var s=r.Settings;int span=hi-lo;
  if(s.WaveMode){s.InnerRadius=24;s.IslandAnchors=new[]{new Point(47,47),new Point(lo+5,lo+5),new Point(hi-5,lo+5),new Point(hi-5,hi-5),new Point(lo+5,hi-5)};}else if(s.WaterFormations==32){
   var anchors=new List<Point>();if(s.Players<=4){if(s.SymmetryMode==5||s.SymmetryMode==6)anchors.AddRange(new[]{new Point(47,lo+9),new Point(48,hi-9)});else anchors.AddRange(new[]{new Point(lo+9,lo+9),new Point(hi-9,lo+9),new Point(hi-9,hi-9),new Point(lo+9,hi-9)});}else{if(s.Size==96)throw new InvalidDataException("Isles with 6 or 8 players need at least a 144 x 144 playable area for safe bases and supplies.");int a=10,b=span/3;anchors.AddRange(new[]{new Point(lo+a,lo+b),new Point(lo+b,lo+a),new Point(hi-b,lo+a),new Point(hi-a,lo+b),new Point(hi-a,hi-b),new Point(hi-b,hi-a),new Point(lo+b,hi-a),new Point(lo+a,hi-b)});}
   s.IslandAnchors=anchors.SelectMany(p=>Orbit(Cell(p.X,p.Y),s)).Distinct().Select(c=>new Point(c%96,c/96)).ToArray();var chosen=new HashSet<int>();int index=0;foreach(Point p in s.IslandAnchors){Point world=new Point(p.X*2,p.Y*2),other=MirrorWorld(world,s);int c=Cell(p.X,p.Y),q=Cell(other.X/2,other.Y/2);if(c==q||chosen.Contains(c)||chosen.Contains(q))continue;r.Starts[index]=world;r.Starts[index+s.Players/2]=other;chosen.Add(c);chosen.Add(q);if(++index==s.Players/2)break;}if(index!=s.Players/2)throw new InvalidDataException("This symmetry leaves insufficient separate starting islands. Choose another symmetry.");
  }else{
   s.InnerRadius=Math.Max(9,(hi-lo+1)/5);foreach(Point p in r.Starts){double x=p.X/2.0-47.5,y=p.Y/2.0-47.5;if(Math.Sqrt(x*x+y*y)<s.InnerRadius+10)throw new InvalidDataException("The inner island needs more room beside the starting camps. Choose a larger map or fewer players.");}
  }
  r.IslandWater=new bool[9216];if(s.WaterFormations==64){for(int c=0;c<9216;c++){double x=c%96-47.5,y=c/96-47.5,d=Math.Sqrt(x*x+y*y);r.IslandWater[c]=d>s.InnerRadius&&d<=s.InnerRadius+2.5;}return;}
  int[] owner=new int[9216];for(int c=0;c<9216;c++){PointF warped=IslandCoordinates(c,s,lo,hi);double x=warped.X,y=warped.Y;int best=0;double distance=double.MaxValue;for(int i=0;i<s.IslandAnchors.Length;i++){Point p=s.IslandAnchors[i];double d=(x-p.X)*(x-p.X)+(y-p.Y)*(y-p.Y);if(d<distance){distance=d;best=i;}}owner[c]=best;}
  for(int y=lo;y<=hi;y++)for(int x=lo;x<=hi;x++){int c=Cell(x,y);foreach(int n in Neighbours(c))if(n%96>=lo&&n%96<=hi&&n/96>=lo&&n/96<=hi&&owner[c]>owner[n])r.IslandWater[c]=true;}
  var source=(bool[])r.IslandWater.Clone();for(int c=0;c<9216;c++)r.IslandWater[c]=Orbit(c,s).Any(t=>source[t]);
 }
 static double IslandScore(int c,Settings s,int lo,int hi){double x=c%96,y=c/96;if(s.WaterFormations==64){double r=Math.Sqrt((x-47.5)*(x-47.5)+(y-47.5)*(y-47.5));return -Math.Abs(r-(s.InnerRadius+2))+Noise((int)x,(int)y,s.Key^751,7)*1.8;}PointF warped=IslandCoordinates(c,s,lo,hi);x=warped.X;y=warped.Y;double first=double.MaxValue,second=double.MaxValue;foreach(Point p in s.IslandAnchors){double d=(x-p.X)*(x-p.X)+(y-p.Y)*(y-p.Y);if(d<first){second=first;first=d;}else if(d<second)second=d;}return -(Math.Sqrt(second)-Math.Sqrt(first))+Noise((int)x,(int)y,s.Key^731,7)*1.2;}
 static int[] LandComponents(Result r){int[] labels=Enumerable.Repeat(-1,9216).ToArray();int group=0;for(int c=0;c<9216;c++){if(!r.Land[c]||labels[c]>=0)continue;var queue=new Queue<int>();queue.Enqueue(c);labels[c]=group;while(queue.Count>0)foreach(int n in Neighbours(queue.Dequeue()))if(r.Land[n]&&labels[n]<0){labels[n]=group;queue.Enqueue(n);}group++;}return labels;}
 static void ValidateIslands(Result r){
  if(!IslandFormation(r.Settings))return;int[] labels=LandComponents(r);var owned=new HashSet<int>();foreach(Point p in r.Starts){int label=labels[Cell(p.X/2,p.Y/2)];if(label<0)throw new InvalidDataException("An island starting camp is in water.");if(r.Settings.WaterFormations==32&&!owned.Add(label))throw new InvalidDataException("Not enough water to separate the player islands. Lower land percentage or choose a larger map.");if(labels.Count(v=>v==label)<100)throw new InvalidDataException("A starting island lacks enough building space. Choose a larger map or more land.");if(r.Settings.ResourceDensity>0&&r.Edits.Count==0)foreach(int kind in new[]{0,1}){if(kind==0&&r.Settings.WoodShare==0||kind==1&&r.Settings.WoodShare==100)continue;int count=r.Resources.Where((q,i)=>r.ResourceTypes[i]==kind).Count(q=>labels[Cell(q.X/2,q.Y/2)]==label);if(count<(kind==0?8:3))throw new InvalidDataException("A starting island lacks its own supplies. Choose another seed or larger map.");}}
  if(r.Settings.WaterFormations==64){int center=labels[Cell(47,47)];if(center<0||r.Starts.Any(p=>labels[Cell(p.X/2,p.Y/2)]==center)||labels.Count(v=>v==center)<80)throw new InvalidDataException("The inner island needs an isolated central outpost area. Lower land percentage or choose a larger map.");if(r.Settings.ResourceDensity>0&&r.Edits.Count==0)foreach(int kind in new[]{0,1}){if(kind==0&&r.Settings.WoodShare==0||kind==1&&r.Settings.WoodShare==100)continue;if(r.Resources.Where((p,i)=>r.ResourceTypes[i]==kind).Count(p=>labels[Cell(p.X/2,p.Y/2)]==center)<(kind==0?12:4))throw new InvalidDataException("The inner island lacks outpost supplies. Try another seed or a larger map.");}}
 }
 static void PlaceOutpostSupplies(Result r,Library library,HashSet<int> used){
  var s=r.Settings;if(s.WaterFormations!=64||s.ResourceDensity==0)return;int radius=s.InnerRadius,clearRadius=Math.Max(4,radius/3+1);double annulus=Math.PI*((radius-2)*(radius-2)-clearRadius*clearRadius);int budget=(int)(annulus*Math.Min(.75,.5*s.ResourceDensity/40.0));foreach(int kind in new[]{0,1}){if(kind==0&&s.WoodShare==0||kind==1&&s.WoodShare==100)continue;int share=kind==0?s.WoodShare:100-s.WoodShare;int wanted=Math.Max(kind==0?12:4,(budget*share+50)/100),placed=0;var stamps=kind==0?library.Woods:library.Crystals;
   foreach(int c in Enumerable.Range(0,9216).Where(c=>c==Canon(c,s)&&r.Land[c]).OrderBy(c=>Hash(s.Key^(uint)c^(uint)(kind*971)))){double x=c%96-47.5,y=c/96-47.5,d=Math.Sqrt(x*x+y*y);if(d<clearRadius||d>radius-2)continue;int[] orbit=Orbit(c,s);if(orbit.Any(t=>used.Contains(t)||!r.Land[t]||r.Starts.Any(p=>DistanceToSegment(new Point(t%96*2,t/96*2),p,p)<13)||Enumerable.Range(0,4).Any(k=>(r.Map.Word(3,(t/96*2+k/2)*192+t%96*2+k%2)&2047)!=0)))continue;Stamp stamp=stamps[(int)(Hash(s.Key^(uint)c)%(uint)stamps.Count)];foreach(int t in orbit){TerrainStampSingle(r,t,stamp,true,kind,r.Resources);used.Add(t);placed++;}if(placed>=wanted)break;}
  }
 }

 public static bool OpenRivers(Settings s){return s.WaterFormations==2||s.WaterFormations==4||s.WaterFormations==16;}
 static void PreserveRiverCrossings(Result r,int lo,int hi){
  int formation=r.Settings.WaterFormations;if(!OpenRivers(r.Settings))return;int span=hi-lo,centre=47;
  if(formation==2||formation==4){
   foreach(int along in new[]{centre-span/5,centre+span/5}){
    double t=(double)(along-lo)/Math.Max(1,span);int across=formation==2?(int)Math.Round(47.5+RiverCenterline(t,r.Settings,0x247u)*span):(int)Math.Round(47.5+RiverCenterline(t,r.Settings,0x426u)*span);
    for(int width=-1;width<=1;width++)for(int reach=-6;reach<=6;reach++){
     int x=formation==2?across+reach:along+width,y=formation==2?along+width:across+reach;if(x>=lo&&x<=hi&&y>=lo&&y<=hi)Require(r.Land,Cell(x,y),r.Settings);
    }
   }
   return;
  }
  // Four crossings, one on each diagonal arm, keep the central approaches linked.
  Disc(r.Land,47,47,3,r.Settings,lo,hi);double radius=Math.Max(10,span*.24);for(int i=0;i<4;i++){
   double angle=Math.PI/4+i*Math.PI/2;int cx=(int)Math.Round(47.5+Math.Cos(angle)*radius),cy=(int)Math.Round(47.5+Math.Sin(angle)*radius);
   for(int along=-1;along<=1;along++)for(int across=-6;across<=6;across++){
    int x=(int)Math.Round(cx+Math.Cos(angle)*along-Math.Sin(angle)*across),y=(int)Math.Round(cy+Math.Sin(angle)*along+Math.Cos(angle)*across);if(x>=lo&&x<=hi&&y>=lo&&y<=hi)Require(r.Land,Cell(x,y),r.Settings);
   }
  }
 }
 public static Result ImportMap(string game,string scenarioPath){
  scenarioPath=Path.GetFullPath(scenarioPath);if(!File.Exists(scenarioPath))throw new FileNotFoundException("Select a map scenario file (.WSC).",scenarioPath);
  var values=new Dictionary<string,string>(StringComparer.OrdinalIgnoreCase);string section="";foreach(string raw in File.ReadAllLines(scenarioPath)){string line=raw.Trim();if(line.Length==0||line[0]==';'||line[0]=='#')continue;if(line.StartsWith("[")&&line.EndsWith("]")){section=line.Substring(1,line.Length-2);continue;}int equals=line.IndexOf('=');if(equals>0)values[section+"."+line.Substring(0,equals).Trim()]=line.Substring(equals+1).Trim();}
  Func<string,string,string> get=(group,key)=>{string value;return values.TryGetValue(group+"."+key,out value)?value:"";};string levelPath=Path.ChangeExtension(scenarioPath,".LVL");
  if(!File.Exists(levelPath)){string mapPath=get("General","MapPath").Replace('/',Path.DirectorySeparatorChar).Replace('\\',Path.DirectorySeparatorChar);string candidate=Path.Combine(Path.GetDirectoryName(scenarioPath),Path.GetFileName(mapPath));if(!File.Exists(candidate)&&!string.IsNullOrEmpty(game))candidate=Path.Combine(game,mapPath.TrimStart(Path.DirectorySeparatorChar));if(File.Exists(candidate))levelPath=candidate;}
  if(!File.Exists(levelPath))throw new FileNotFoundException("The matching .LVL map file could not be found beside this .WSC file or in the selected game folder.",levelPath);
  Level map=Level.Read(levelPath);var leaders=new SortedDictionary<int,Point>();for(int id=1;id<2048;id++){int at=id*32;byte type=map.Blocks[4][at],kind=map.Blocks[4][at+1],rawOwner=map.Blocks[4][at+24];int owner=rawOwner>=9&&rawOwner<=12?rawOwner-4:rawOwner;if(kind==2&&(type==12||type==22||type==32||type==42)&&owner>=1&&owner<=8){int x=BitConverter.ToUInt16(map.Blocks[4],at+4),y=BitConverter.ToUInt16(map.Blocks[4],at+6);if(x<192&&y<192)leaders[owner]=new Point(x,y);}}
  if(leaders.Count==0)throw new InvalidDataException("This map has no supported player starting leaders to edit.");int players=leaders.Keys.Max();for(int p=1;p<=players;p++)if(!leaders.ContainsKey(p))throw new InvalidDataException("Player starting leaders must use consecutive player numbers before this map can be edited.");
  int parsedType,parsedWater,parsedSymmetry;int mapType=int.TryParse(get("General","CommunityType"),out parsedType)&&parsedType>=0&&parsedType<=2?parsedType:0;int water=int.TryParse(get("Generator","WaterFormations"),out parsedWater)&&parsedWater>=0&&parsedWater<=256?parsedWater:0;int symmetry=int.TryParse(get("Generator","SymmetryMode"),out parsedSymmetry)&&parsedSymmetry>=0&&parsedSymmetry<=8?parsedSymmetry:0;int terrain=map.Blocks[0][0];if(terrain!=3&&terrain!=5&&terrain!=7)terrain=5;
  string seed="edit-"+Path.GetFileNameWithoutExtension(scenarioPath);if(seed.Length>48)seed=seed.Substring(0,48);string title=get("General","Title");if(string.IsNullOrWhiteSpace(title))title=Path.GetFileNameWithoutExtension(scenarioPath);
  var settings=new Settings{Seed=seed,Name=title,MapType=mapType,Players=players,Size=192,Terrain=terrain,WaterFormations=water,SymmetryMode=symmetry,Natural=false,Rotate=symmetry==1||symmetry==2,NorthSouth=symmetry==8,Corners=false};
  var result=new Result{Settings=settings,Map=map,Imported=true,Starts=leaders.Values.ToArray(),StartNumbers=Enumerable.Range(1,players).ToArray()};int landCells=0;for(int c=0;c<9216;c++){int ground=0,wood=0,crystal=0;for(int dy=0;dy<2;dy++)for(int dx=0;dx<2;dx++){int tile=map.Word(3,(c/96*2+dy)*192+c%96*2+dx),kind=tile>>11;if(Ground(kind))ground++;if((tile&2047)==0){if(kind==0||kind==1)wood++;else if(kind==6||kind==7)crystal++;}}result.Land[c]=ground>=3;if(result.Land[c])landCells++;if(wood>=2||crystal>=2){result.Resources.Add(new Point(c%96*2,c/96*2));result.ResourceTypes.Add(crystal>wood?1:0);}}result.Coverage=100.0*landCells/9216;result.Reserved=(bool[])result.Land.Clone();result.Report="Imported map: "+title+". Existing terrain, resource patches, units, buildings and map objects are shown and preserved. Drawings can be added and exported as a new community map.";return result;
 }
 static double RiverCenterline(double t,Settings s,uint salt){double phase=(Hash(s.Key^salt)&65535)/65535.0*Math.PI*2,envelope=Math.Sin(Math.PI*t);int coordinate=(int)Math.Round(t*95);double broad=Noise(coordinate,0,s.Key^salt^0x391u,24)-.5,detail=Noise(coordinate,0,s.Key^salt^0x5a7u,10)-.5;return envelope*(.045*Math.Sin(t*11+phase)+.027*Math.Sin(t*23+phase*.73)+.13*broad+.055*detail);}
 static double RiverCore(int cell,Settings s,int lo,int hi){double x=(cell%96-47.5)/(hi-lo),y=(cell/96-47.5)/(hi-lo);if(s.LegacyWater)return s.WaterFormations==2?Math.Abs(x-.028*Math.Sin(y*12)):s.WaterFormations==4?Math.Abs(y-.028*Math.Sin(x*12)):Math.Abs(Math.Abs(x)-Math.Abs(y))/Math.Sqrt(2);if(s.WaterFormations==2)return Math.Abs(x-RiverCenterline(y+.5,s,0x247u));if(s.WaterFormations==4)return Math.Abs(y-RiverCenterline(x+.5,s,0x426u));double radius=Math.Sqrt(x*x+y*y),angle=Math.Atan2(y,x),phase=(Hash(s.Key^0x16au)&65535)/65535.0*Math.PI*2,maximum=Math.Sqrt(.5),twist=.24*Math.Sin(Math.PI*radius/maximum)*Math.Sin(radius*17+phase)+.11*Math.Sin(Math.PI*radius/maximum)*Math.Sin(radius*31+phase*.61),best=double.MaxValue;for(int i=0;i<4;i++){double target=Math.PI/4+i*Math.PI/2+twist,difference=Math.Abs(angle-target);difference=Math.Min(difference,Math.PI*2-difference);best=Math.Min(best,radius*difference);}return best;}
 static bool SafeRiverCamp(Point p,Settings s,int lo,int hi){return Orbit(Cell(p.X,p.Y),s).All(c=>RiverCore(c,s,lo,hi)*(hi-lo)>=(s.Size==96?6:7));}
 static bool FitRiverCamps(Settings s,int lo,int hi,Point[] preferred,Point[] result,int index,List<Point> assigned,ref int budget){
  if(index==preferred.Length)return true;if(--budget<0)return false;var candidates=new List<Point>();for(int y=lo+7;y<=hi-7;y++)for(int x=lo+7;x<=hi-7;x++){Point p=new Point(x,y),world=MirrorWorld(new Point(x*2,y*2),s),q=new Point(world.X/2,world.Y/2);if(!SafeRiverCamp(p,s,lo,hi)||!SafeRiverCamp(q,s,lo,hi)||(p.X-q.X)*(p.X-q.X)+(p.Y-q.Y)*(p.Y-q.Y)<144||assigned.Any(v=>(v.X-p.X)*(v.X-p.X)+(v.Y-p.Y)*(v.Y-p.Y)<144||(v.X-q.X)*(v.X-q.X)+(v.Y-q.Y)*(v.Y-q.Y)<144))continue;candidates.Add(p);}
  Point target=preferred[index];foreach(Point p in candidates.OrderBy(v=>(v.X-target.X)*(v.X-target.X)+(v.Y-target.Y)*(v.Y-target.Y)).Take(48)){Point world=MirrorWorld(new Point(p.X*2,p.Y*2),s),q=new Point(world.X/2,world.Y/2);assigned.Add(p);assigned.Add(q);result[index]=p;if(FitRiverCamps(s,lo,hi,preferred,result,index+1,assigned,ref budget))return true;assigned.RemoveRange(assigned.Count-2,2);if(budget<0)break;}return false;
 }
 static double FormationScore(int cell,Settings s,int lo,int hi){
  double x=(cell%96-47.5)/(hi-lo),y=(cell/96-47.5)/(hi-lo),r=Math.Sqrt(x*x+y*y),best=-100;
  double ripple=(Noise(cell%96,cell/96,s.Key^0x713u,8)-.5)*.012;
  if(s.WaterFormations==128){if(s.LegacyWater){double oldEdge=.24*(1+.48*Math.Cos(4*Math.Atan2(y,x)));return -r/oldEdge+ripple*.4;}double angle=Math.Atan2(y,x),phase=(Hash(s.Key^0x713u)&65535)/65535.0*Math.PI*2,shore=(Noise(cell%96,cell/96,s.Key^0x31bu,6)-.5)*.075,edge=Math.Sqrt(Math.Max(.001,(100-s.Land)/100.0/Math.PI))+.025*Math.Sin(5*angle+phase)+.018*Math.Sin(9*angle+phase*.63)+shore;return edge-r;}
  if(s.WaterFormations==256)return -Math.Abs(r-.27)+ripple*.25;
  if((s.WaterFormations&1)!=0){if(s.LegacyWater)best=Math.Max(best,-r+ripple);else{double angle=Math.Atan2(y,x),phase=(Hash(s.Key^0x731u)&65535)/65535.0*Math.PI*2,shore=(Noise(cell%96,cell/96,s.Key^0x31bu,6)-.5)*.075,edge=Math.Sqrt(Math.Max(.001,(100-s.Land)/100.0/Math.PI))+.025*Math.Sin(5*angle+phase)+.018*Math.Sin(9*angle+phase*.63)+shore;best=Math.Max(best,edge-r);}}
  if(s.WaterFormations==2||s.WaterFormations==4){double d=RiverCore(cell,s,lo,hi);if(d<=1.2/(hi-lo))best=Math.Max(best,3-d);for(int i=0;i<4;i++){uint k=Hash(s.Key^(uint)(i*7919+71));double along=((k&255)/255.0-.5)*.7,across=(((k>>8)&1)==0?1:-1)*(.035+((k>>9)&63)/1600.0),px=s.WaterFormations==2?across:along,py=s.WaterFormations==2?along:across,dx=x-px,dy=y-py,dist=Math.Sqrt(dx*dx+dy*dy),edge=Noise(cell%96,cell/96,k,6)*.035+Noise(cell%96,cell/96,k^77,13)*.025;best=Math.Max(best,-dist+edge);}}
  if((s.WaterFormations&16)!=0){
   double diagonal=RiverCore(cell,s,lo,hi);if(diagonal<=1.05/(hi-lo))best=Math.Max(best,3-diagonal);
   for(int i=0;i<4;i++){uint k=Hash(s.Key^(uint)(i*7919+71));double px=((k&255)/255.0-.5)*.62,py=px+(((k>>8)&1)==0?1:-1)*(.045+((k>>9)&63)/1600.0);double dx=x-px,dy=y-py,dist=Math.Sqrt(dx*dx+dy*dy);double edge=Noise(cell%96,cell/96,k,6)*.035+Noise(cell%96,cell/96,k^77,13)*.025;best=Math.Max(best,-dist+edge);}
  }
  if((s.WaterFormations&8)!=0){
   double extent=Math.Min(.67,.16+(100-s.Land)*.018),distance=100;
   for(int i=0;i<=96;i++){double t=i/96.0,rad=extent*t,angle=t*Math.PI*2.25;double dx=x-rad*Math.Cos(angle),dy=y-rad*Math.Sin(angle);distance=Math.Min(distance,Math.Sqrt(dx*dx+dy*dy));}
   best=Math.Max(best,-distance+ripple*.25);
  }
  return best;
 }
 sealed class Heap {
  readonly List<int> cells=new List<int>();readonly double[] values;
  public Heap(double[] v){values=v;}bool Higher(int a,int b){return values[a]>values[b]||(values[a]==values[b]&&a<b);}
  public int Count{get{return cells.Count;}}
  public void Push(int c){cells.Add(c);int i=cells.Count-1;while(i>0){int p=(i-1)/2;if(!Higher(cells[i],cells[p]))break;int v=cells[i];cells[i]=cells[p];cells[p]=v;i=p;}}
  public int Pop(){int answer=cells[0],last=cells[cells.Count-1];cells.RemoveAt(cells.Count-1);if(cells.Count==0)return answer;cells[0]=last;int i=0;while(true){int l=i*2+1;if(l>=cells.Count)break;int r=l+1,j=r<cells.Count&&Higher(cells[r],cells[l])?r:l;if(!Higher(cells[j],cells[i]))break;int v=cells[i];cells[i]=cells[j];cells[j]=v;i=j;}return answer;}
 }
 sealed class Stamp {public int Overlay,Frame;public int[] Classes;}
 sealed class Hill {public int Overlay,Width,Height;public List<int> Cells=new List<int>();public List<Stamp> Stamps=new List<Stamp>();}
 sealed class Library {
  public int[][] BlendFrames=new int[4][];
  public List<Hill> Hills=new List<Hill>();public Dictionary<int,int[]> Coasts=new Dictionary<int,int[]>();
  public Dictionary<int,byte[]> Objects=new Dictionary<int,byte[]>();public List<Stamp> Woods=new List<Stamp>(),Crystals=new List<Stamp>(),Relief=new List<Stamp>(),Scenery=new List<Stamp>();
  public Library(string game){
   var seen=new HashSet<string>();
   foreach(string file in Directory.GetFiles(Path.Combine(game,"Data","NETWORK"),"LEVEL*.LVL").OrderBy(x=>x,StringComparer.OrdinalIgnoreCase)){
    var m=Level.Read(file);
    for(int id=1;id<2048;id++){int at=id*32,key=m.Blocks[4][at+1]*256+m.Blocks[4][at];if(m.Blocks[4][at+1]==0||Objects.ContainsKey(key)&&!(key==4*256&&BitConverter.ToUInt16(m.Blocks[4],at+10)==214&&BitConverter.ToUInt16(Objects[key],10)!=214))continue;var t=new byte[32];Buffer.BlockCopy(m.Blocks[4],at,t,0,32);Objects[key]=t;}
    ReadHills(m,Hills);
    for(int y=1;y<95;y++)for(int x=1;x<95;x++){
     int word=m.Word(2,y*96+x),slot=word>>12;if(slot>=8)continue;int overlay=m.Blocks[1][slot],frame=(word>>6)&63;
     int[] cells=new int[4];bool occupied=false;for(int dy=0;dy<2;dy++)for(int dx=0;dx<2;dx++){int v=m.Word(3,(y*2+dy)*192+x*2+dx);if((v&2047)!=0)occupied=true;cells[dy*2+dx]=v>>11;}if(occupied)continue;
     if(overlay==0&&cells.All(c=>c==29||c==30)&&!Coasts.ContainsKey(frame))Coasts[frame]=(int[])cells.Clone();
     if(overlay==7||overlay>8)continue;
     List<Stamp> list=null;
     if(cells.All(c=>c==0||c==1))list=Woods;
     else if(cells.Any(c=>c==6||c==7)&&cells.All(c=>c==6||c==7||c==31))list=Crystals;
     else if(cells.Any(c=>c>=12&&c<=27)&&cells.All(c=>c>=12&&c<=27||c==31))list=Relief;
     else if(cells.All(c=>c==31)&&frame>=48)list=Scenery;
     if(list==null)continue;string key=(list==Woods?"W":list==Crystals?"C":list==Relief?"R":"S")+overlay+":"+frame+":"+string.Join(",",cells);
     if(seen.Add(key))list.Add(new Stamp{Overlay=overlay,Frame=frame,Classes=cells});
    }
   }
   ReadBlendFrames(game,BlendFrames);
   if(!Objects.ContainsKey(2*256+42)||!Objects.ContainsKey(2*256+43)||Woods.Count==0||Crystals.Count==0)throw new InvalidDataException("The installed game lacks required native resource or starting-unit templates.");
  }
  public byte[] Unit(int type){byte[] value;if(!Objects.TryGetValue(2*256+type,out value))throw new InvalidDataException("Missing creature template: "+type);return value;}
 }
 static Library cachedLibrary;static string cachedGame;
 static Library Templates(string game){string path=Path.GetFullPath(game);if(cachedLibrary==null||!string.Equals(path,cachedGame,StringComparison.OrdinalIgnoreCase)){cachedLibrary=new Library(path);cachedGame=path;}return cachedLibrary;}
 static bool ClearPlot(Result r,int cell){return Orbit(cell,r.Settings).All(c=>ClearSinglePlot(r,c));}
 static bool ClearSinglePlot(Result r,int cell){if(r.Reserved[cell])return false;int x=cell%96,y=cell/96;if(x<2||x>93||y<2||y>93)return false;for(int dy=-1;dy<=1;dy++)for(int dx=-1;dx<=1;dx++)if(!r.Land[Cell(x+dx,y+dy)])return false;foreach(Point p in r.Starts){Point at=new Point(x*2,y*2);if(DistanceToSegment(at,p,new Point(95,95))<7||DistanceToSegment(at,p,p)<13)return false;}return true;}
 static void TerrainStamp(Result r,int cell,Stamp stamp,bool resource,int resourceType,List<Point> features){
  if(r.Settings.SymmetryMode==0){TerrainStampSingle(r,cell,stamp,resource,resourceType,features);return;}
  foreach(int c in Orbit(cell,r.Settings)){Point p=new Point(c%96*2,c/96*2);if(!features.Contains(p))TerrainStampSingle(r,c,stamp,resource,resourceType,features);}
 }
 static void TerrainStampSingle(Result r,int cell,Stamp stamp,bool resource,int resourceType,List<Point> features){
  int x=cell%96,y=cell/96,slot=Array.IndexOf(r.Map.Blocks[1],(byte)stamp.Overlay);if(slot<0&&!resource)throw new InvalidDataException("Unsupported terrain overlay.");
  int value=r.Map.Word(2,cell);if(!resource)r.Map.Word(2,cell,(value&63)|(stamp.Frame<<6)|(slot<<12));features.Add(new Point(x*2,y*2));
  for(int dy=0;dy<2;dy++)for(int dx=0;dx<2;dx++){int at=(y*2+dy)*192+x*2+dx,c=stamp.Classes[dy*2+dx];r.Map.Word(3,at,c<<11);if(c!=31)r.Blocked.Add(at);}
  if(resource)r.ResourceTypes.Add(resourceType);
 }
 static void SetWord(byte[] b,int p,int n){b[p]=(byte)n;b[p+1]=(byte)(n>>8);}
 static void Place(Result r,byte[] template,int id,int ext,Point pos,int owner){
  byte[] thing=(byte[])template.Clone();SetWord(thing,2,ext);SetWord(thing,4,pos.X);SetWord(thing,6,pos.Y);thing[24]=(byte)(owner>=5&&owner<=8?owner+4:owner);Buffer.BlockCopy(thing,0,r.Map.Blocks[4],id*32,32);
  r.Map.Word(3,pos.Y*192+pos.X,0xf800|id);
  if(thing[1]==1){SetWord(r.Map.Blocks[6],ext*6,id);SetWord(r.Map.Blocks[6],ext*6+2,150);}
  if(thing[1]==2){SetWord(r.Map.Blocks[5],ext*40,id);SetWord(r.Map.Blocks[5],ext*40+16,90);}
 }
 public static Result Make(string game,Settings s){
  if(s.MapType<0||s.MapType>2)throw new ArgumentException("Select a supported map type.");
  if(s.WaveMode?(s.Players<1||s.Players>3):(s.Players!=2&&s.Players!=4&&s.Players!=6&&s.Players!=8))throw new ArgumentException("Choose 1 to 3 players for Last Stand or Convoy, or 2, 4, 6 or 8 otherwise.");
  if(s.SurvivalSeconds!=0&&(s.SurvivalSeconds<60||s.SurvivalSeconds>10800))throw new ArgumentException("Last Stand duration must be unlimited or between 1 and 180 minutes.");
  if(s.FirstWaveSeconds<0||s.FirstWaveSeconds>1800||s.StartingResources<0||s.StartingResources>30000)throw new ArgumentException("Invalid Last Stand first wave or starting resources.");
  if(s.ConvoyDirection<0||s.ConvoyDirection>3||s.ConvoyFirstSeconds<0||s.ConvoyFirstSeconds>1800||s.ConvoyInterval<15||s.ConvoyInterval>600||s.ConvoyUnits<1||s.ConvoyUnits>64||s.ConvoyLossLimit<1||s.ConvoyLossLimit>500)throw new ArgumentException("Invalid convoy settings.");
  if(s.WaveSeconds<60||s.WaveSeconds>600||s.WaveGroups<1||s.WaveGroups>8||s.WaveUnits<1||s.WaveUnits>64)throw new ArgumentException("Invalid Last Stand wave settings.");
  if(s.WaveMode&&(s.Size!=192||s.Land<80))throw new ArgumentException("Last Stand and Convoy require a full 192 x 192 map and at least 80% land.");
  if(s.Size!=96&&s.Size!=144&&s.Size!=192)throw new ArgumentException("Unsupported playable size.");
  if(s.Land<30||s.Land>95)throw new ArgumentException("Land coverage must be between 30% and 95%.");
  if(s.Terrain!=3&&s.Terrain!=5&&s.Terrain!=7)throw new ArgumentException("Unsupported terrain set.");
  foreach(int value in new[]{s.ResourceDensity,s.WoodShare,s.CreatureDensity,s.ReliefDensity,s.SceneryDensity,s.TerrainVariation,s.LandmineDensity})if(value<0||value>100)throw new ArgumentException("Density and mix values must be between 0 and 100.");
  if(s.WaveCreatureShares==null||s.WaveCreatureShares.Length!=12||s.WaveCreatureShares.Any(v=>v<0||v>100))throw new ArgumentException("Invalid wave creature mix.");
  if(s.WaveMode&&s.WaveCreatureShares.Sum()==0)throw new ArgumentException("Give at least one wave creature a non-zero share.");
  if(s.CreatureShares==null||s.CreatureShares.Length!=12||s.CreatureShares.Any(v=>v<0||v>100))throw new ArgumentException("Invalid creature mix.");
  if(!s.WaveMode&&s.CreatureDensity>0&&s.CreatureShares.Sum()==0)throw new ArgumentException("Give at least one creature a non-zero share, or set creature density to zero.");
  if(s.WaterFormations<0||s.WaterFormations>256||(s.WaterFormations&(s.WaterFormations-1))!=0)throw new ArgumentException("Select only one water formation.");
  if(s.SymmetryMode<0||s.SymmetryMode>8)throw new ArgumentException("Unsupported symmetry.");
  var r=new Result{Settings=s,Map=new Level(),Starts=new Point[s.Players]};r.StartNumbers=Enumerable.Range(1,s.Players).ToArray();var m=r.Map;
  byte[] terrain={(byte)s.Terrain,8,0,1,2,4,6,7};Buffer.BlockCopy(terrain,0,m.Blocks[0],0,8);m.Blocks[4][0]=(byte)(s.Terrain==3?1:0);
  byte[] overlays={0,1,2,3,4,6,7,8};Buffer.BlockCopy(overlays,0,m.Blocks[1],0,8);m.Word(8,0,200);m.Word(8,1,200);
  int cells=s.Size/2,lo=(96-cells)/2,hi=95-lo,span=hi-lo,half=s.Players/2,edgeInset=Math.Max(9,span/10);
  for(int i=0;i<half;i++){int x=lo+edgeInset,y=lo+span*(i+1)/(half+1);Point a=s.NorthSouth?new Point(y,x):new Point(x,y);if(s.Corners){int left=(half+1)/2;bool right=i>=left;int member=right?i-left:i;int along=7+member*Math.Max(12,span/6);a=new Point(right?hi-7:lo+7,lo+along);if(span<60){int inset=7+member*9;a=new Point(right?hi-inset:lo+inset,lo+inset);}}if(s.SymmetryMode==7||s.SymmetryMode==8){a=new Point(lo+edgeInset,lo+span*(i+1)/(half+1));if(s.SymmetryMode==8)a=new Point(a.Y,a.X);}if(s.SymmetryMode==5||s.SymmetryMode==6){a=new Point(lo+7,lo+span*(i+1)/(half+1));if(s.SymmetryMode==6)a.Y=95-a.Y;}if(s.SymmetryMode==3||s.SymmetryMode==4){a=new Point(lo+edgeInset,lo+span*(i+1)/(half+1));if(s.Corners){a.X=lo+7+(i%2)*Math.Max(9,span/5);a.Y=i<(half+1)/2?lo+7:hi-7;}if(s.SymmetryMode==4)a=new Point(a.Y,a.X);}r.Starts[i]=new Point(a.X*2,a.Y*2);r.Starts[i+half]=MirrorWorld(r.Starts[i],s);}
  if(s.WaveMode){Point[][] camps={new[]{new Point(96,96)},new[]{new Point(82,96),new Point(110,96)},new[]{new Point(96,78),new Point(80,106),new Point(112,106)}};r.Starts=camps[s.Players-1];}
  if(OpenRivers(s)&&!s.WaveMode){
   var preferredCamps=r.Starts.Take(half).Select(p=>new Point(p.X/2,p.Y/2)).ToArray();var assigned=new List<Point>();for(int i=0;i<half;i++){Point preferred=new Point(r.Starts[i].X/2,r.Starts[i].Y/2);var choices=new List<Point>();for(int y=lo+7;y<=hi-7;y++)for(int x=lo+7;x<=hi-7;x++){Point p=new Point(x,y),other=MirrorWorld(new Point(x*2,y*2),s);Point q=new Point(other.X/2,other.Y/2);if(!SafeRiverCamp(p,s,lo,hi)||!SafeRiverCamp(q,s,lo,hi))continue;if((p.X-q.X)*(p.X-q.X)+(p.Y-q.Y)*(p.Y-q.Y)<144||assigned.Any(v=>(v.X-p.X)*(v.X-p.X)+(v.Y-p.Y)*(v.Y-p.Y)<144||(v.X-q.X)*(v.X-q.X)+(v.Y-q.Y)*(v.Y-q.Y)<144))continue;choices.Add(p);}if(choices.Count==0){int budget=3000;var packed=new Point[half];if(!FitRiverCamps(s,lo,hi,preferredCamps,packed,0,new List<Point>(),ref budget))throw new InvalidDataException("Not enough camp space beside the river channels. Choose a larger map.");for(int j=0;j<half;j++){r.Starts[j]=new Point(packed[j].X*2,packed[j].Y*2);r.Starts[j+half]=MirrorWorld(r.Starts[j],s);}break;}Point a=choices.OrderBy(p=>(p.X-preferred.X)*(p.X-preferred.X)+(p.Y-preferred.Y)*(p.Y-preferred.Y)).First();r.Starts[i]=new Point(a.X*2,a.Y*2);r.Starts[i+half]=MirrorWorld(r.Starts[i],s);assigned.Add(a);assigned.Add(new Point(r.Starts[i+half].X/2,r.Starts[i+half].Y/2));}
  }
  if(IslandFormation(s))PrepareIslands(r,lo,hi);
  // Keep a linked ring of land around inland water, with protected starting camps.
  int ringLo=lo+7,ringHi=hi-7;
  Point[] ring={new Point(ringLo,ringLo),new Point(ringHi,ringLo),new Point(ringHi,ringHi),new Point(ringLo,ringHi)};
  if(s.Land>=60&&!OpenRivers(s)&&!IslandFormation(s)&&s.WaterFormations!=256)for(int i=0;i<4;i++)ProtectedLine(r.Land,ring[i],ring[(i+1)%4],2,s,lo,hi);
  foreach(Point start in r.Starts){Point p=new Point(start.X/2,start.Y/2);Disc(r.Land,p.X,p.Y,OpenRivers(s)?(s.Size==96?4:5):7,s,lo,hi);Point near=s.Land<60?new Point(47,47):ring.OrderBy(q=>(q.X-p.X)*(q.X-p.X)+(q.Y-p.Y)*(q.Y-p.Y)).First();if(!OpenRivers(s)&&!IslandFormation(s)&&s.WaterFormations!=256)ProtectedLine(r.Land,p,near,2,s,lo,hi);}
  PreserveRiverCrossings(r,lo,hi);

  if(s.WaterFormations==256)Disc(r.Land,47,47,Math.Max(3,(hi-lo)/10),s,lo,hi);
  if(s.WaterFormations==64){for(int c=0;c<9216;c++){double x=c%96-47.5,y=c/96-47.5;if(x*x+y*y<=s.InnerRadius*s.InnerRadius)Require(r.Land,c,s);}}
  if(s.WaveMode){Disc(r.Land,47,47,18,s,lo,hi);if(s.WaterFormations==0)foreach(Point p in LastStandSpawns(s)){Disc(r.Land,p.X/2,p.Y/2,4,s,lo,hi);ProtectedLine(r.Land,new Point(p.X/2,p.Y/2),new Point(47,47),3,s,lo,hi);}}
  if(s.MapType==1)PrepareConvoyHarbour(r);
  r.Reserved=(bool[])r.Land.Clone();
  for(int y=lo;y<=hi;y++)for(int x=lo;x<=hi;x++)r.Land[Cell(x,y)]=true;
  if(s.MapType==1)foreach(int cell in ConvoyPondCells(s))r.Land[cell]=false;
  int target=(int)Math.Round(cells*cells*s.Land/100.0),actual=r.Land.Count(v=>v);
  int inlandBudget=Math.Min(Math.Max(0,actual-target),(int)Math.Ceiling(cells*cells*.20));
  var candidates=Enumerable.Range(0,9216).Where(c=>(c<Reflect(c,s)||(OpenRivers(s)||IslandFormation(s)||s.WaterFormations==256)&&c==Reflect(c,s))&&r.Land[c]&&!r.Reserved[c]&&!r.Reserved[Reflect(c,s)]).ToList();
  int inland=0;
  bool inlandProgress=true;while(inland<inlandBudget&&actual>target&&inlandProgress){inlandProgress=false;foreach(int c in candidates.Where(c=>s.WaterFormations!=0||c%96>lo+(s.Land<80?3:0)&&c%96<hi-(s.Land<80?3:0)&&c/96>lo+(s.Land<80?3:0)&&c/96<hi-(s.Land<80?3:0)).OrderByDescending(c=>r.IslandWater!=null&&Orbit(c,s).Any(t=>r.IslandWater[t])?100:WaterScore(c,s,lo,hi))){if(inland>=inlandBudget||actual<=target)break;if(RemoveWaterPair(r,c)){actual-=Orbit(c,s).Length;inland+=Orbit(c,s).Length;inlandProgress=true;}}}
  // Beyond the inland allowance, expand water along the outside of the landmass.
  bool progress=true;while(actual>target&&progress){progress=false;foreach(int c in candidates.OrderBy(c=>Math.Min(Math.Min(c%96-lo,hi-c%96),Math.Min(c/96-lo,hi-c/96))+Noise(c%96,c/96,s.Key^7919,7)*4)){
   if(actual<=target)break;if(RemoveWaterPair(r,c)){actual-=Orbit(c,s).Length;progress=true;}
  }
  }
  r.Coverage=100.0*actual/(cells*cells);
  for(int y=0;y<96;y++)for(int x=0;x<96;x++){int c=Cell(x,y),k=Canon(c,s);m.Word(2,c,0xf000|(r.Land[c]?0:4)|(int)(Hash((uint)k^s.Key)&1));for(int dy=0;dy<2;dy++)for(int dx=0;dx<2;dx++)m.Word(3,(y*2+dy)*192+x*2+dx,r.Land[c]?0xf800:0xf000);}
  var library=Templates(game);PaintTerrain(r,library);if(OpenRivers(s)||IslandFormation(s)||s.WaterFormations==256){int waterSlot=Array.IndexOf(m.Blocks[0],(byte)8);for(int c=0;c<9216;c++)if(!r.Land[c]&&(IslandFormation(s)||s.WaterFormations==256||Orbit(c,s).Any(t=>RiverCore(t,s,lo,hi)<=1.2/(hi-lo)))){m.Word(2,c,0xf000|(waterSlot<<2));for(int dy=0;dy<2;dy++)for(int dx=0;dx<2;dx++)m.Word(3,(c/96*2+dy)*192+c%96*2+dx,0xf000);}}byte[] leader=library.Unit(42),worker=library.Unit(43);
  var occupied=new HashSet<int>();int next=1,unit=1;
  if(s.MapType==1){Point dock=ConvoyHarbourPoint(s,0,12);byte[] template;if(!library.Objects.TryGetValue(5*256+5,out template))throw new InvalidDataException("Missing native Ferry dock template.");Place(r,template,next++,0,dock,0);}
  for(int i=0;i<s.Players;i++){
   Point p=r.Starts[i];Point[] starts={p,new Point(p.X-2,p.Y+2),new Point(p.X,p.Y+2),new Point(p.X+2,p.Y+2)};
   // Reflect the entire starting group, not just the leader's position.
   if(!s.WaveMode&&i>=half){Point a=r.Starts[i-half];Point[] first={a,new Point(a.X-2,a.Y+2),new Point(a.X,a.Y+2),new Point(a.X+2,a.Y+2)};for(int j=0;j<4;j++)starts[j]=MirrorWorld(first[j],s);}
   for(int j=0;j<4;j++){Point at=starts[j];occupied.Add(at.Y*192+at.X);Place(r,j==0?leader:worker,next++,unit++,at,i+1);}
  }
  // Grow irregular biomes. Density retains the previous approximate budget,
  // but every safe cell is eligible instead of restricting content to a grid.
  var plots=Enumerable.Range(0,9216).Where(c=>c<Reflect(c,s)&&ClearPlot(r,c)&&ClearPlot(r,Reflect(c,s))).ToList();
  var used=new HashSet<int>();int copies=s.SymmetryMode==1?2:s.SymmetryMode==2?4:1;int capacity=plots.Count/4/copies,resourcePairs=(capacity*s.ResourceDensity*2+50)/100,woodPairs=(resourcePairs*s.WoodShare+50)/100;
  PlaceStarterResources(r,library,used);PlaceOutpostSupplies(r,library,used);
  int groupIndex=0;
  foreach(int kind in new[]{0,1}){
   int remaining=kind==0?woodPairs:resourcePairs-woodPairs;
   while(remaining>0){
    uint key=Hash(s.Key^(uint)(++groupIndex)*7919u^(uint)kind);int wanted=Math.Min(remaining,(kind==0?38:10)+(int)(key%(uint)(kind==0?48:18)));
    var pair=ResourceBiomePair(r,plots,used,wanted,key);if(pair[0].Count==0)break;
    var native=kind==0?library.Woods:library.Crystals;int overlay=native[(int)(key%(uint)native.Count)].Overlay;var stamps=native.Where(v=>v.Overlay==overlay).ToList();
    for(int i=0;i<pair[0].Count;i++){Stamp stamp=stamps[(int)(Hash(key^(uint)i)%(uint)stamps.Count)];TerrainStamp(r,pair[0][i],stamp,true,kind,r.Resources);TerrainStamp(r,pair[1][i],stamp,true,kind,r.Resources);}
    remaining-=pair[0].Count;
   }
  }
  // Species budgets are kept separate from placement. Family members share a
  // home area; native owner 0 keeps every creature neutral.
  int creaturePairs=s.WaveMode?0:Math.Min((254-unit)/2,(128*s.CreatureDensity+100)/(200*copies)),total=s.CreatureShares.Sum();int[] quotas=new int[12];
  if(total>0){for(int type=0;type<12;type++)quotas[type]=creaturePairs*s.CreatureShares[type]/total;
   foreach(int type in Enumerable.Range(0,12).OrderByDescending(t=>(creaturePairs*s.CreatureShares[t])%total).ThenBy(t=>t).Take(creaturePairs-quotas.Sum()))quotas[type]++;
  }
  var packs=new List<List<int>>();
  if(quotas[0]>0&&quotas[1]>0){int families=Math.Max(1,Math.Min(quotas[0],(quotas[0]+quotas[1]+5)/6));for(int f=0;f<families;f++)packs.Add(new List<int>());int startPack=packs.Count-families;for(int type=0;type<=1;type++){for(int n=0;n<quotas[type];n++)packs[startPack+n%families].Add(type);quotas[type]=0;}}
  for(int type=0;type<12;type++)while(quotas[type]>0){int count=Math.Min(quotas[type],3+(int)(Hash(s.Key^(uint)(packs.Count+type))%4));packs.Add(Enumerable.Repeat(type,count).ToList());quotas[type]-=count;}
  // Slinck Weed uses clear forest margins, never overwrites harvestable trees.
  var woods=r.Resources.Where((p,i)=>r.ResourceTypes[i]==0).ToList();
  var forestPlots=plots.Where(c=>new[]{c,Reflect(c,s)}.All(t=>woods.Any(w=>(w.X-t%96*2)*(w.X-t%96*2)+(w.Y-t/96*2)*(w.Y-t/96*2)<=100))).ToList();
  foreach(var pack in packs){uint key=Hash(s.Key^(uint)(++groupIndex)*5939u);var pair=BiomePair(r,pack[0]==10?forestPlots:plots,used,pack.Count,key);for(int i=0;i<pair[0].Count;i++){
    int type=pack[i];Point p=new Point(pair[0][i]%96*2+(int)(Hash(key^(uint)i)&1),pair[0][i]/96*2+(int)(Hash(key^(uint)i^9)&1));Point other=s.Natural?new Point(pair[1][i]%96*2+(int)(Hash(key^(uint)i^19)&1),pair[1][i]/96*2+(int)(Hash(key^(uint)i^29)&1)):MirrorWorld(p,s);
    foreach(Point at in s.SymmetryMode==1||s.SymmetryMode==2?WorldOrbit(p,s):new[]{p,other}){Place(r,library.Unit(type),next++,unit++,at,0);r.Creatures.Add(at);r.CreatureTypes.Add(type);}
   }
  }
  PlaceHills(r,plots,used,library,(capacity*s.ReliefDensity+99)/100,s.Key);
  foreach(int kind in new[]{1}){
   var native=kind==0?library.Relief:library.Scenery.Where(v=>v.Overlay==1).ToList();if(kind==0&&native.Count==0)continue;int remaining=(capacity*(kind==0?s.ReliefDensity:s.SceneryDensity)+99)/100;
   while(remaining>0){uint key=Hash(s.Key^(uint)(++groupIndex)*3571u);int wanted=Math.Min(remaining,kind==0?5+(int)(key%10):3+(int)(key%6));if(kind==1)wanted=Math.Min(wanted,(2047-next)/2);if(wanted<=0)break;
    var pair=BiomePair(r,plots,used,wanted,key);if(pair[0].Count==0)break;
    if(kind==0){int overlay=native[(int)(key%(uint)native.Count)].Overlay;var stamps=native.Where(v=>v.Overlay==overlay).ToList();for(int i=0;i<pair[0].Count;i++){Stamp stamp=stamps[(int)(Hash(key^(uint)i)%(uint)stamps.Count)];TerrainStamp(r,pair[0][i],stamp,false,0,r.Relief);TerrainStamp(r,pair[1][i],stamp,false,0,r.Relief);}}
    else if(native.Count>0){for(int i=0;i<pair[0].Count;i++){Stamp stamp=native[(int)(Hash(key^(uint)i)%(uint)native.Count)];TerrainStamp(r,pair[0][i],stamp,false,0,r.Scenery);TerrainStamp(r,pair[1][i],stamp,false,0,r.Scenery);}}
    remaining-=pair[0].Count;
   }
  }
  var minePlots=plots.Where(c=>new[]{c,Reflect(c,s)}.All(t=>r.Starts.All(start=>DistanceToSegment(new Point(t%96*2,t/96*2),start,start)>=24)&&Enumerable.Range(-3,7).All(dy=>Enumerable.Range(-3,7).All(dx=>t%96+dx<0||t%96+dx>=96||t/96+dy<0||t/96+dy>=96||!r.Reserved[(t/96+dy)*96+t%96+dx])))).ToList();
  int minePairs=Math.Min((2047-next)/2,(128*s.LandmineDensity+50)/(100*copies));
  for(int i=0;i<minePairs;i++){
   uint key=Hash(s.Key^(uint)(i+1)*0x3719u);var pair=BiomePair(r,minePlots,used,1,key);if(pair[0].Count==0)break;
   foreach(int cell in Orbit(pair[0][0],s)){Point at=new Point(cell%96*2,cell/96*2);Place(r,library.Objects[5*256],next++,0,at,0);r.Mines.Add(at);r.Blocked.Add(at.Y*192+at.X);}
  }
  Validate(r,OpenRivers(s)||(!s.WaveMode||s.WaterFormations==0));
  r.Report="Land: "+r.Coverage.ToString("0.0")+"%; "+r.Resources.Count+" harvestable patches ("+r.ResourceTypes.Count(t=>t==0)+" wood, "+r.ResourceTypes.Count(t=>t==1)+" crystal); "+r.Creatures.Count+" neutral creatures; "+r.Relief.Count+" relief and "+r.Scenery.Count+" scenery patches; "+r.Mines.Count+" landmines.";
  return r;
 }
 // Starter supplies occupy the outer part of the protected camp, never its
 // construction centre or the departure lane. Each start receives equal supplies.
 // A small edge-connected inlet, with protected shore and a clear departure lane.
 public static Point ConvoyHarbourPoint(Settings s,int side,int inward){switch(s.ConvoyDirection){case 0:return new Point(94+side,inward);case 1:return new Point(94+side,190-inward);case 2:return new Point(inward,94+side);default:return new Point(190-inward,94+side);}}
 static IEnumerable<int> ConvoyPondCells(Settings s){for(int depth=0;depth<6;depth++)for(int side=-5;side<=5;side++){if(depth>=4&&Math.Abs(side)>4)continue;Point p=ConvoyHarbourPoint(s,side*2,depth*2);yield return (p.Y/2)*96+p.X/2;}}
 static void PrepareConvoyHarbour(Result r){for(int depth=0;depth<=11;depth++)for(int side=-7;side<=7;side++){Point p=ConvoyHarbourPoint(r.Settings,side*2,depth*2);Require(r.Land,(p.Y/2)*96+p.X/2,r.Settings);}}
 public static Point[] ConvoyEndpoints(Result r){
  if(r.Settings.MapType==1)for(int depth=0;depth<=10;depth++){Point berth=ConvoyHarbourPoint(r.Settings,0,depth);for(int dy=0;dy<2;dy++)for(int dx=0;dx<2;dx++)if((r.Map.Word(3,(berth.Y+dy)*192+berth.X+dx)&2047)!=0)throw new InvalidDataException("Keep the Ferry departure channel clear of bridges and objects.");}
  Point[] ends=ConvoyEndpoints(r.Settings);var seen=new bool[36864];var queue=new Queue<int>();int start=r.Starts[0].Y*192+r.Starts[0].X;seen[start]=true;queue.Enqueue(start);
  while(queue.Count>0){int at=queue.Dequeue(),x=at%192,y=at/192;foreach(int n in new[]{x>0?at-1:-1,x<191?at+1:-1,y>0?at-192:-1,y<191?at+192:-1})if(n>=0&&!seen[n]&&EditorGround(r,n)&&!r.Blocked.Contains(n)){seen[n]=true;queue.Enqueue(n);}}
  for(int i=0;i<2;i++){if(i==1){if(!seen[ends[i].Y*192+ends[i].X])throw new InvalidDataException("Draw bridges before exporting: the Ferry boarding area needs a walkable route through the allied base.");continue;}Point best=ends[i];int distance=int.MaxValue;for(int dy=-7;dy<=7;dy++)for(int dx=-7;dx<=7;dx++){int x=ends[i].X+dx,y=ends[i].Y+dy,d=dx*dx+dy*dy;if(x<1||x>190||y<1||y>190||!seen[y*192+x]||d>=distance)continue;best=new Point(x,y);distance=d;}if(distance==int.MaxValue)throw new InvalidDataException("Draw bridges before exporting: convoy points A and B need a walkable route through the allied base.");ends[i]=best;}
  return ends;
 }
 public static Point[] ConvoyEndpoints(Settings s){var points=LastStandSpawns(s);int from=new[]{1,0,2,3}[s.ConvoyDirection],to=new[]{0,1,3,2}[s.ConvoyDirection];Point boarding=ConvoyHarbourPoint(s,2,13);return new[]{points[from],s.MapType==1?boarding:points[to]};}
 public static Point[] LastStandSpawns(Settings s){int lo=(192-s.Size)/2+8,hi=191-lo;return new[]{new Point(96,lo),new Point(96,hi),new Point(hi,96),new Point(lo,96),new Point(lo,lo),new Point(hi,hi),new Point(hi,lo),new Point(lo,hi)};}
 static void LastStandSupplies(Result r,Library library,HashSet<int> used){
  // Give each camp its own nearby supply clusters; preserve central approaches.
  foreach(Point start in r.Starts)foreach(int kind in new[]{0,1}){
   if(kind==0&&r.Settings.WoodShare==0||kind==1&&r.Settings.WoodShare==100)continue;
   int count=0,wanted=kind==0?36:15;var stamps=kind==0?library.Woods:library.Crystals;
   var candidates=Enumerable.Range(0,9216).Where(c=>{int x=c%96*2,y=c/96*2,d=(x-start.X)*(x-start.X)+(y-start.Y)*(y-start.Y);return d>=144&&d<=576;}).OrderBy(c=>Hash((uint)c^r.Settings.Key^(uint)(kind*7919+start.X*173+start.Y)));
   foreach(int c in candidates){int x=c%96*2,y=c/96*2;Point point=new Point(x,y);if(used.Contains(c)||!r.Land[c]||r.Starts.Any(p=>(p.X-x)*(p.X-x)+(p.Y-y)*(p.Y-y)<100)||LastStandSpawns(r.Settings).Any(p=>DistanceToSegment(point,new Point(96,96),p)<3))continue;
    bool free=true;for(int dy=0;dy<2;dy++)for(int dx=0;dx<2;dx++)if(r.Map.Word(3,(y+dy)*192+x+dx)!=0xf800)free=false;if(!free)continue;
    TerrainStampSingle(r,c,stamps[(int)(Hash((uint)c)%(uint)stamps.Count)],true,kind,r.Resources);used.Add(c);if(++count>=wanted)break;
   }
   if(count<wanted)throw new InvalidDataException("The central Last Stand base needs more room for supplies. Try another seed or larger map.");
  }
 }
 static void PlaceStarterResources(Result r,Library library,HashSet<int> used){
  if(r.Settings.ResourceDensity==0)return;
  if(r.Settings.WaveMode){LastStandSupplies(r,library,used);return;}
  for(int player=0;player<r.Starts.Length/2;player++)foreach(int kind in new[]{0,1}){
   if(kind==0&&r.Settings.WoodShare==0||kind==1&&r.Settings.WoodShare==100)continue;
    Point start=r.Starts[player];int wanted=kind==0?12:5;if(r.Settings.SymmetryMode!=0){wanted-=r.Resources.Where((p,i)=>r.ResourceTypes[i]==kind).Count(p=>DistanceToSegment(p,start,start)<=16);if(wanted<=0)continue;}
   var candidates=new List<int>();
   for(int c=0;c<9216;c++){
    int x=c%96*2,y=c/96*2;double distance=Math.Sqrt((x-start.X)*(x-start.X)+(y-start.Y)*(y-start.Y));
     if(distance<9||distance>16)continue;
    if(DistanceToSegment(new Point(x,y),start,new Point(95,95))<5)continue;
    int other=Reflect(c,r.Settings);bool safe=true;
    foreach(int tile in new[]{c,other}){
     if(r.Settings.SymmetryMode==0?used.Contains(tile)||!r.Land[tile]:Orbit(tile,r.Settings).Any(t=>used.Contains(t)||!r.Land[t]||r.Starts.Any(p=>DistanceToSegment(new Point(t%96*2,t/96*2),p,p)<8)))safe=false;
     foreach(Point p in r.Starts)if(p!=start&&p!=r.Starts[player+r.Starts.Length/2]&&DistanceToSegment(new Point(tile%96*2,tile/96*2),p,p)<8)safe=false;
     for(int dy=0;dy<2;dy++)for(int dx=0;dx<2;dx++)if(r.Map.Word(3,(tile/96*2+dy)*192+tile%96*2+dx)!=0xf800)safe=false;
    }
    if(safe)candidates.Add(c);
   }
   uint key=Hash(r.Settings.Key^(uint)(player*173+kind*7919));
   if(candidates.Count<wanted)throw new InvalidDataException("Not enough safe space for starting supplies.");
   int centre=candidates.OrderBy(c=>Hash(key^(uint)c)).First();
   var chosen=candidates.OrderBy(c=>(c%96-centre%96)*(c%96-centre%96)+(c/96-centre/96)*(c/96-centre/96)).ThenBy(c=>Hash(key^(uint)c)).Take(wanted);
   var stamps=kind==0?library.Woods:library.Crystals;
   foreach(int c in chosen){int other=Reflect(c,r.Settings);Stamp stamp=stamps[(int)(Hash(key^(uint)c)%(uint)stamps.Count)];TerrainStamp(r,c,stamp,true,kind,r.Resources);TerrainStamp(r,other,stamp,true,kind,r.Resources);foreach(int t in Orbit(c,r.Settings))used.Add(t);foreach(int t in Orbit(other,r.Settings))used.Add(t);}
  }
 }
 static void ReadBlendFrames(string game,int[][] output){
  byte[] bytes=File.ReadAllBytes(Path.Combine(game,"Editor","Data","RES.005"));int palette=BitConverter.ToInt32(bytes,4);int[] red=new int[256],blue=new int[256];for(int i=0;i<256;i++){red[i]=bytes[palette+32+i*3];blue[i]=bytes[palette+34+i*3];}
  for(int overlay=0;overlay<4;overlay++){
   int resource=BitConverter.ToInt32(bytes,4+(19+overlay)*4);var shapes=new List<bool[]>();
   for(int frame=0;frame<56;frame++){int p=resource+BitConverter.ToInt32(bytes,resource+8)+BitConverter.ToInt32(bytes,resource+28+frame*4),ox=BitConverter.ToInt16(bytes,p+8),oy=BitConverter.ToInt16(bytes,p+10),height=BitConverter.ToUInt16(bytes,p+12),width=BitConverter.ToUInt16(bytes,p+14);var shape=new bool[48*48];for(int y=0;y<height;y++)for(int x=0;x<width;x++){int xx=ox+x,yy=oy+y,v=bytes[p+16+y*width+x];if(xx>=0&&xx<48&&yy>=0&&yy<48)shape[yy*48+xx]=overlay==0?red[v]>blue[v]*1.15&&red[v]>5:v!=0;}shapes.Add(shape);}
   output[overlay]=new int[16];for(int mask=1;mask<15;mask++){
    int best=0;double bestScore=double.MaxValue;
    for(int frame=0;frame<56;frame++){double score=0;bool[] shape=shapes[frame];for(int y=0;y<48;y+=2)for(int x=0;x<48;x+=2){double fx=x/47.0,fy=y/47.0,a=(mask&1)!=0?1:0,b=(mask&2)!=0?1:0,c=(mask&4)!=0?1:0,d=(mask&8)!=0?1:0;bool expected=a*(1-fx)*(1-fy)+b*fx*(1-fy)+c*(1-fx)*fy+d*fx*fy>=.5;bool actual=shape[y*48+x];if(expected!=actual)score+=(x<6||x>40||y<6||y>40)?4:1;}
     for(int corner=0;corner<4;corner++){int xx=(corner&1)==0?0:44,yy=corner<2?0:44,n=0;for(int dy=0;dy<4;dy++)for(int dx=0;dx<4;dx++)if(shape[(yy+dy)*48+xx+dx])n++;if((n>=8)!=((mask&(1<<corner))!=0))score+=1000;}
     if(score<bestScore){best=frame;bestScore=score;}
    }
    output[overlay][mask]=best;
   }
  }
 }
 static bool Ground(int kind){return kind==31||kind==29;}
 static int Mask(bool[] vertices,int x,int y){return (vertices[y*97+x]?1:0)|(vertices[y*97+x+1]?2:0)|(vertices[(y+1)*97+x]?4:0)|(vertices[(y+1)*97+x+1]?8:0);}
 static int Frame(int mask,uint key){switch(mask){case 1:return 46;case 2:return 47;case 3:return 12;case 4:return 48;case 5:return 15;case 7:return 19;case 8:return 49;case 10:return 13;case 11:return 18;case 12:return 14;case 13:return 20;case 14:return 21;default:return 18;}}
 static double TerrainNoise(int x,int y,Settings s,uint salt){int k=VertexCanon(x,y,s);x=k%97;y=k/97;int wx=x+(int)(Noise(x,y,s.Key^salt^93,17)*7),wy=y+(int)(Noise(x,y,s.Key^salt^179,19)*7);return Noise(wx,wy,s.Key^salt,13)*.72+Noise(wx,wy,s.Key^salt^531,5)*.28;}
 // Rounded secondary ridge regions grow from deep inland centres. Their
 // boundary uses one shared corner field so adjacent tiles agree on the edge.
 static bool[] InlandRidges(Result r){
  var s=r.Settings;var field=new bool[97*97];if(s.Terrain!=5||s.TerrainVariation==0)return field;
  var depth=new int[9216];var queue=new Queue<int>();
  for(int c=0;c<9216;c++){depth[c]=r.Land[c]?999:0;if(!r.Land[c])queue.Enqueue(c);}
  while(queue.Count>0){int c=queue.Dequeue();foreach(int n in Neighbours(c))if(depth[n]>depth[c]+1){depth[n]=depth[c]+1;queue.Enqueue(n);}}
  var centres=new List<Point>();var radii=new List<double>();
  int budget=Math.Max(1,r.Land.Count(v=>v)*s.TerrainVariation/90000);
  foreach(int c in Enumerable.Range(0,9216).Where(c=>c<Reflect(c,s)&&depth[c]>=10).OrderBy(c=>Hash(s.Key^(uint)c^0x8173u))){
   double radius=Math.Min(7,depth[c]/Math.Sqrt(2)-4)*(0.8+(Hash(s.Key^(uint)c^719)&255)/1275.0);Point a=new Point(c%96,c/96),b=new Point(Reflect(c,s)%96,Reflect(c,s)/96);
   bool fits=true;for(int i=0;i<centres.Count;i++)foreach(Point p in new[]{a,b})if(DistanceToSegment(p,centres[i],centres[i])<radius+radii[i]+3)fits=false;
   if(DistanceToSegment(a,b,b)<radius*2+3)fits=false;if(!fits)continue;
   centres.Add(a);radii.Add(radius);centres.Add(b);radii.Add(radius);if(centres.Count>=budget*2)break;
  }
  for(int y=0;y<=96;y++)for(int x=0;x<=96;x++)for(int i=0;i<centres.Count;i++){
   double dx=x-centres[i].X,dy=y-centres[i].Y,edge=Math.Sqrt(dx*dx+dy*dy);double ripple=(TerrainNoise(x,y,s,0x9137)-.5)*1.5;
   if(edge<radii[i]+ripple){bool inland=true;for(int yy=Math.Max(0,y-4);yy<=Math.Min(95,y+3);yy++)for(int xx=Math.Max(0,x-4);xx<=Math.Min(95,x+3);xx++)if(!r.Land[Cell(xx,yy)])inland=false;field[y*97+x]=inland;break;}
  }
  SymmetricVertices(field,s);return field;
 }
 static void PaintTerrain(Result r,Library library){
  var s=r.Settings;var vertices=new bool[97*97];var ridges=InlandRidges(r);
  for(int y=0;y<=96;y++)for(int x=0;x<=96;x++){int count=0;for(int dy=-1;dy<=0;dy++)for(int dx=-1;dx<=0;dx++)if(x+dx>=0&&x+dx<96&&y+dy>=0&&y+dy<96&&r.Land[Cell(x+dx,y+dy)])count++;vertices[y*97+x]=count>=3||count==2&&(TerrainNoise(x,y,s,713)*.6+(Hash(s.Key^(uint)VertexCanon(x,y,s))&65535)/65535.0*.4)>.5;}
  SymmetricVertices(vertices,s);
  // Remove ambiguous diagonal crossings in the shared corner field.
  for(int pass=0;pass<96;pass++){bool changed=false;for(int y=0;y<96;y++)for(int x=0;x<96;x++){int mask=Mask(vertices,x,y);if(mask==6||mask==9){int dx=(Hash(s.Key^(uint)(y*96+x))&1)==0?0:1,dy=dx;if(mask==9)dy=1-dx;int vx=x+dx,vy=y+dy;vertices[vy*97+vx]=true;int rx=(s.Rotate||s.Corners)?96-vx:s.NorthSouth?vx:96-vx,ry=s.Rotate||s.Corners||s.NorthSouth?96-vy:vy;vertices[ry*97+rx]=true;if(s.SymmetryMode!=0){int k=VertexCanon(vx,vy,s);vertices[k]=true;SymmetricVertices(vertices,s);}changed=true;}}if(!changed)break;}
  for(int y=0;y<96;y++)for(int x=0;x<96;x++){
   int c=Cell(x,y),mask=Mask(vertices,x,y),variant=(int)(Hash(s.Key^(uint)Canon(c,s))&1),word;
   if(mask==0){word=0xf000|4|variant;bool shore=false;for(int yy=Math.Max(0,y-3);yy<=Math.Min(95,y+3);yy++)for(int xx=Math.Max(0,x-3);xx<=Math.Min(95,x+3);xx++)if(r.Land[Cell(xx,yy)])shore=true;if(shore&&TerrainNoise(x,y,s,425)>.62){int waterSlot=Array.IndexOf(r.Map.Blocks[1],(byte)4);word=(waterSlot<<12)|((int)(Hash(s.Key^(uint)Canon(c,s)^0x425u)%40)<<6)|4|variant;}for(int dy=0;dy<2;dy++)for(int dx=0;dx<2;dx++)r.Map.Word(3,(y*2+dy)*192+x*2+dx,0xf000);}
   else if(mask!=15){int frame=library.BlendFrames[0][mask];word=(frame<<6)|4|variant;int[] classes;library.Coasts.TryGetValue(frame,out classes);for(int dy=0;dy<2;dy++)for(int dx=0;dx<2;dx++){int kind=classes==null?((mask&(1<<(dy*2+dx)))!=0?29:30):classes[dy*2+dx];r.Map.Word(3,(y*2+dy)*192+x*2+dx,kind<<11);}}
   else{
    int[] types=new int[4];for(int dy=0;dy<2;dy++)for(int dx=0;dx<2;dx++){double noise=TerrainNoise(x+dx,y+dy,s,0x7351);int dominant=s.Terrain,second=s.Terrain==7?5:0;double low=.08+s.TerrainVariation*.0052,high=.98-s.TerrainVariation*.0048;int kind=noise<low?second:noise>high?(s.Terrain==3?2:s.Terrain==7?0:7):dominant;if(s.Terrain==5){if(kind==7)kind=dominant;if(ridges[(y+dy)*97+x+dx])kind=7;}if(s.TerrainVariation==0)kind=dominant;
     // A sandy band joins the inland textures to the native shoreline.
     bool nearWater=false;for(int yy=Math.Max(0,y-1);yy<=Math.Min(95,y+1);yy++)for(int xx=Math.Max(0,x-1);xx<=Math.Min(95,x+1);xx++)if(!r.Land[Cell(xx,yy)])nearWater=true;if(nearWater)kind=0;types[dy*2+dx]=kind;
    }
    int foreground=types.Contains(7)?7:types.Contains(3)?3:types.Contains(5)?5:types[0],background=types.Where(t=>t!=foreground).DefaultIfEmpty(foreground).First();int cover=0;for(int i=0;i<4;i++)if(types[i]==foreground)cover|=1<<i;
    int baseSlot=Array.IndexOf(r.Map.Blocks[0],(byte)(cover==15?foreground:background));if(baseSlot<0){baseSlot=7;r.Map.Blocks[0][baseSlot]=(byte)(cover==15?foreground:background);}
    word=0xf000|(baseSlot<<2)|variant;
    if(cover!=15){int overlay=foreground==7?2:foreground==3?3:foreground==5?1:3,slot=Array.IndexOf(r.Map.Blocks[1],(byte)overlay);word=(slot<<12)|(library.BlendFrames[overlay][cover]<<6)|(baseSlot<<2)|variant;}
    for(int dy=0;dy<2;dy++)for(int dx=0;dx<2;dx++)r.Map.Word(3,(y*2+dy)*192+x*2+dx,0xf800);
   }
   r.Map.Word(2,c,word);
  }
 }
 static void ReadHills(Level m,List<Hill> output){
  foreach(int overlay in new[]{6,7,8}){
   var cells=new HashSet<int>();for(int c=0;c<9216;c++){int word=m.Word(2,c),slot=word>>12;if(slot<8&&m.Blocks[1][slot]==overlay)cells.Add(c);}
   while(cells.Count>0){var component=new List<int>{cells.Min()};cells.Remove(component[0]);for(int i=0;i<component.Count;i++){int c=component[i];for(int dy=-1;dy<=1;dy++)for(int dx=-1;dx<=1;dx++){int n=c+dy*96+dx;if(n>=0&&n<9216&&Math.Abs(n%96-c%96)<=1&&cells.Remove(n))component.Add(n);}}
    int minX=component.Min(c=>c%96),maxX=component.Max(c=>c%96),minY=component.Min(c=>c/96),maxY=component.Max(c=>c/96);if(minX==0||maxX==95||minY==0||maxY==95||maxX-minX>=8||maxY-minY>=8||component.Count<2)continue;
    var hill=new Hill{Overlay=overlay,Width=maxX-minX+1,Height=maxY-minY+1};bool valid=true;
    foreach(int c in component){var classes=new int[4];for(int dy=0;dy<2;dy++)for(int dx=0;dx<2;dx++){int value=m.Word(3,(c/96*2+dy)*192+c%96*2+dx);classes[dy*2+dx]=value>>11;if((value&2047)!=0||!new[]{28,31}.Contains(value>>11))valid=false;}hill.Cells.Add((c/96-minY)*96+c%96-minX);hill.Stamps.Add(new Stamp{Overlay=overlay,Frame=(m.Word(2,c)>>6)&63,Classes=classes});}
    if(valid)output.Add(hill);
   }
  }
 }
 static void PlaceHills(Result r,List<int> plots,HashSet<int> used,Library library,int budget,uint key){
  var choices=library.Hills.Where(h=>h.Overlay==(r.Settings.Terrain==3?6:7)).ToList();if(choices.Count==0)return;int placed=0;
  foreach(int centre in plots.OrderBy(c=>Hash(key^(uint)c^471u))){if(placed>=budget)break;
   foreach(var hill in choices.OrderBy(h=>Hash(key^(uint)(centre+h.Cells.Count*37)))){
    int ax=centre%96-hill.Width/2,ay=centre/96-hill.Height/2,reflected=Reflect(centre,r.Settings),bx=reflected%96-hill.Width/2,by=reflected/96-hill.Height/2;var a=new List<int>();var b=new List<int>();bool fit=true;
    for(int y=0;y<hill.Height;y++)for(int x=0;x<hill.Width;x++){foreach(Point p in new[]{new Point(ax+x,ay+y),new Point(bx+x,by+y)})if(p.X<2||p.X>93||p.Y<2||p.Y>93||!ClearPlot(r,Cell(p.X,p.Y))||Orbit(Cell(p.X,p.Y),r.Settings).Any(t=>used.Contains(t)))fit=false;}
    if(!fit)continue;for(int i=0;i<hill.Cells.Count;i++){int offset=hill.Cells[i],ca=Cell(ax+offset%96,ay+offset/96),cb=Cell(bx+offset%96,by+offset/96);a.Add(ca);b.Add(cb);}if(a.Intersect(b).Any())continue;
    for(int i=0;i<a.Count;i++)foreach(int c in new[]{a[i],b[i]}){TerrainStamp(r,c,hill.Stamps[i],false,0,r.Relief);foreach(int t in Orbit(c,r.Settings))used.Add(t);}placed+=a.Count;break;
   }
  }
 }
 static List<int> Grow(HashSet<int> allowed,HashSet<int> used,int centre,int count,uint key){
  var result=new List<int>();var frontier=new HashSet<int>();if(allowed.Contains(centre)&&!used.Contains(centre))frontier.Add(centre);else{int near=allowed.Where(c=>!used.Contains(c)).OrderBy(c=>Math.Abs(c%96-centre%96)+Math.Abs(c/96-centre/96)).ThenBy(c=>Hash(key^(uint)c)).DefaultIfEmpty(-1).First();if(near>=0){centre=near;frontier.Add(near);}}
  while(result.Count<count&&frontier.Count>0){int cx=centre%96,cy=centre/96;int best=frontier.OrderBy(c=>{double x=c%96-cx,y=c/96-cy;return x*x*(0.6+(key%7)*0.12)+y*y+Noise(c%96,c/96,key,3)*9;}).ThenBy(c=>Hash(key^(uint)c)).First();frontier.Remove(best);result.Add(best);foreach(int n in Neighbours(best))if(allowed.Contains(n)&&!used.Contains(n)&&!result.Contains(n))frontier.Add(n);}
  return result;
 }
 // Reserve only occupied cells: a dense centre opens into a wider, porous fringe.
 static List<int>[] ResourceBiomePair(Result r,List<int> plots,HashSet<int> used,int wanted,uint key){
   var available=plots.Where(c=>!used.Contains(c)&&!used.Contains(Reflect(c,r.Settings))).ToList();if(available.Count==0)return new[]{new List<int>(),new List<int>()};var near=available.OrderBy(c=>r.Starts.Min(p=>{int dx=c%96-p.X/2,dy=c/96-p.Y/2;return dx*dx+dy*dy;})).ThenBy(c=>Hash(key^(uint)c^0x63afu)).Take(Math.Min(160,available.Count)).ToList();int preferred=near[(int)(Hash(key^0x1f31u)%(uint)near.Count)];
   var pool=BiomePair(r,plots,new HashSet<int>(used),wanted*3,key,preferred);int count=pool[0].Count;
  int core=Math.Min(count,Math.Max(1,wanted/3));
  var indices=Enumerable.Range(0,core).Concat(Enumerable.Range(core,count-core)
   .OrderBy(i=>((Hash(key^(uint)i^0x63afu)&65535)+1)*(1.0+2.0*i/Math.Max(1,count))).Take(Math.Max(0,wanted-core))).ToList();
  var pair=new[]{indices.Select(i=>pool[0][i]).ToList(),indices.Select(i=>pool[1][i]).ToList()};
  foreach(int c in pair[0].Concat(pair[1]))foreach(int t in Orbit(c,r.Settings))used.Add(t);return pair;
 }
  static List<int>[] BiomePair(Result r,List<int> plots,HashSet<int> used,int wanted,uint key,int preferredCentre=-1){
  var candidates=plots.Where(c=>!used.Contains(c)&&!used.Contains(Reflect(c,r.Settings))).OrderBy(c=>Hash(key^(uint)c)).ToList();if(candidates.Count==0)return new[]{new List<int>(),new List<int>()};
   int centre=preferredCentre>=0&&candidates.Contains(preferredCentre)?preferredCentre:candidates[0];var allowedA=new HashSet<int>(plots.Where(c=>r.Settings.SymmetryMode==0||c==Canon(c,r.Settings)));var allowedB=new HashSet<int>(plots.Select(c=>Reflect(c,r.Settings)));
  var first=Grow(allowedA,used,centre,wanted,key);List<int> second;
  if(r.Settings.Natural){int mirrored=Reflect(centre,r.Settings),dx=(int)(Hash(key^41)%5)-2,dy=(int)(Hash(key^73)%5)-2;int jitter=Cell(Math.Max(0,Math.Min(95,mirrored%96+dx)),Math.Max(0,Math.Min(95,mirrored/96+dy)));second=Grow(allowedB,used,jitter,first.Count,key^0x962738u);}
  else second=first.Select(c=>Reflect(c,r.Settings)).ToList();
  int count=Math.Min(first.Count,second.Count);first=first.Take(count).ToList();second=second.Take(count).ToList();foreach(int c in first.Concat(second))foreach(int t in Orbit(c,r.Settings))used.Add(t);return new[]{first,second};
 }
 static double DistanceToSegment(Point p,Point a,Point b){double dx=b.X-a.X,dy=b.Y-a.Y,t=((p.X-a.X)*dx+(p.Y-a.Y)*dy)/Math.Max(1,dx*dx+dy*dy);t=Math.Max(0,Math.Min(1,t));double x=p.X-a.X-t*dx,y=p.Y-a.Y-t*dy;return Math.Sqrt(x*x+y*y);}
 static Point[] WorldOrbit(Point p,Settings s){var list=new List<Point>();int x=p.X,y=p.Y;for(int i=0;i<4;i++){list.Add(new Point(x,y));if(s.SymmetryMode==2)list.Add(new Point(y,x));int t=x;x=191-y;y=t;}return list.Distinct().ToArray();}
 public static Point MirrorWorld(Point p,Settings s){return Transform(p,s,191);}
 public static void Validate(Result r,bool requireConnections=true){
  if(r.Imported){ValidateStartNumbers(r);foreach(Point p in r.Starts)if(p.X<0||p.X>=192||p.Y<0||p.Y>=192||!EditorGround(r,p.Y*192+p.X))throw new InvalidDataException("An imported player start is not on a walkable map tile.");return;}
  if(r.Settings.WaterFormations==256&&!r.Settings.WaveMode)requireConnections=false;
  if(IslandFormation(r.Settings)&&!r.Settings.WaveMode){requireConnections=false;ValidateIslands(r);}
  for(int id=1;id<2048;id++)if(r.Settings.LandmineDensity==0&&!r.Edits.Any(e=>e.Mine)&&r.Map.Blocks[4][id*32+1]==5&&r.Map.Blocks[4][id*32]==0)throw new InvalidDataException("Mines are not allowed in normal generated maps.");
  var s=r.Settings;
  for(int owner=1;owner<=s.Players;owner++){
   int leaders=0;
   for(int id=1;id<2048;id++){int at=id*32;byte type=r.Map.Blocks[4][at];if(r.Map.Blocks[4][at+1]==2&&r.Map.Blocks[4][at+24]==(owner>=5?owner+4:owner)&&(type==12||type==22||type==32||type==42))leaders++;}
   if(leaders!=1)throw new InvalidDataException("Each player must have exactly one faction leader.");
  }
  var harbour=s.MapType==1?new HashSet<int>(ConvoyPondCells(s)):new HashSet<int>();
  for(int c=0;c<9216;c++)if(!Orbit(c,s).Any(t=>harbour.Contains(t))&&Orbit(c,s).Any(t=>r.Land[c]!=r.Land[t]))throw new InvalidDataException("Terrain symmetry check failed.");
  var visited=new bool[9216];var q=new Queue<int>();int first=Array.FindIndex(r.Land,x=>x);q.Enqueue(first);visited[first]=true;while(q.Count>0)foreach(int n in Neighbours(q.Dequeue()))if(r.Land[n]&&!visited[n]){visited[n]=true;q.Enqueue(n);}if(!OpenRivers(s)&&!IslandFormation(s)&&s.WaterFormations!=256&&visited.Count(x=>x)!=r.Land.Count(x=>x))throw new InvalidDataException("Land is disconnected.");
  var resources=new Dictionary<int,int>();for(int i=0;i<r.Resources.Count;i++){Point p=r.Resources[i];resources.Add(p.Y*192+p.X,r.ResourceTypes[i]);if(!r.Land[Cell(p.X/2,p.Y/2)])throw new InvalidDataException("Resource in water.");}
  if(!s.WaveMode&&!s.Natural&&r.Edits.Count==0)foreach(var item in resources){Point p=new Point(item.Key%192,item.Key/192);foreach(int mirrored in Orbit(Cell(p.X/2,p.Y/2),s)){Point other=new Point(mirrored%96*2,mirrored/96*2);int type;if(!resources.TryGetValue(other.Y*192+other.X,out type)||type!=item.Value)throw new InvalidDataException("Resource symmetry check failed.");}}
  if(!s.WaveMode&&s.SymmetryMode==0&&r.Edits.Count==0)foreach(int kind in new[]{0,1}){int a=0,b=0;for(int i=0;i<r.Resources.Count;i++)if(r.ResourceTypes[i]==kind){Point p=r.Resources[i];int cell=Cell(p.X/2,p.Y/2);if(cell<Reflect(cell,s))a++;else b++;}if(a!=b)throw new InvalidDataException("Opposing resource amounts differ.");}
  foreach(Point p in r.Starts)if(!r.Land[Cell(p.X/2,p.Y/2)])throw new InvalidDataException("Starting position in water.");
  for(int c=0;c<36864;c++){int id=r.Map.Word(3,c)&2047;if(id!=0){if(r.Map.Blocks[4][id*32+1]==0)throw new InvalidDataException("Dangling object reference.");int ox=BitConverter.ToUInt16(r.Map.Blocks[4],id*32+4),oy=BitConverter.ToUInt16(r.Map.Blocks[4],id*32+6);bool bridge=r.Map.Blocks[4][id*32+1]==4;if(bridge?(c%192<ox||c%192>=ox+2||c/192<oy||c/192>=oy+2):(ox!=c%192||oy!=c/192))throw new InvalidDataException("Object coordinates do not match the occupancy grid.");}}
  for(int id=1;id<2048;id++){int at=id*32,kind=r.Map.Blocks[4][at+1];if(kind==0)continue;int x=BitConverter.ToUInt16(r.Map.Blocks[4],at+4),y=BitConverter.ToUInt16(r.Map.Blocks[4],at+6);if(x>=192||y>=192||(r.Map.Word(3,y*192+x)&2047)!=id)throw new InvalidDataException("Overlapping or out-of-bounds objects.");int ext=BitConverter.ToUInt16(r.Map.Blocks[4],at+2);if(kind==1&&(ext>=50||BitConverter.ToUInt16(r.Map.Blocks[6],ext*6)!=id))throw new InvalidDataException("Invalid leader reference.");if(kind==2&&(ext>=255||BitConverter.ToUInt16(r.Map.Blocks[5],ext*40)!=id))throw new InvalidDataException("Invalid worker reference.");}
  // Check routes after resource placement, rather than testing terrain alone.
  for(int footprint=1;footprint<=2;footprint++){
   var pass=new bool[36864];for(int y=0;y<192-footprint+1;y++)for(int x=0;x<192-footprint+1;x++){bool yes=true;for(int dy=0;dy<footprint;dy++)for(int dx=0;dx<footprint;dx++)if(!EditorGround(r,(y+dy)*192+x+dx)||r.Blocked.Contains((y+dy)*192+x+dx))yes=false;pass[y*192+x]=yes;}
   var seen=new bool[36864];var open=new Queue<int>();Point origin=r.Starts[0];int start=origin.Y*192+origin.X;if(!pass[start])throw new InvalidDataException("Blocked starting footprint.");open.Enqueue(start);seen[start]=true;if(!requireConnections)foreach(Point p in r.Starts){int cell=p.Y*192+p.X;if(!pass[cell])throw new InvalidDataException("Blocked starting footprint.");if(!seen[cell]){seen[cell]=true;open.Enqueue(cell);}}while(open.Count>0){int at=open.Dequeue(),x=at%192,y=at/192;foreach(int n in new[]{x>0?at-1:-1,x<191?at+1:-1,y>0?at-192:-1,y<191?at+192:-1})if(n>=0&&pass[n]&&!seen[n]){seen[n]=true;open.Enqueue(n);}}
   foreach(Point p in r.Starts)if(!seen[p.Y*192+p.X])throw new InvalidDataException((OpenRivers(s)?"Add bridges before exporting: starting areas lack a clear ":"Starting areas lack a clear ")+(footprint==1?"worker":"vehicle")+" route. Try a different seed or larger map.");
   if(footprint==1&&requireConnections&&s.WaveMode)foreach(Point spawn in LastStandSpawns(s)){
    bool connected=false;for(int dy=-7;dy<=7&&!connected;dy++)for(int dx=-7;dx<=7;dx++){int x=spawn.X+dx,y=spawn.Y+dy;if(x>=0&&x<192&&y>=0&&y<192&&seen[y*192+x]){connected=true;break;}}
    if(!connected)throw new InvalidDataException("Draw bridges before exporting: a Last Stand invasion area cannot reach the central base.");
   }
   if(footprint==1&&requireConnections&&!(s.WaveMode&&IslandFormation(s))){
    // Forest interiors become reachable as edge trees are harvested. Flood
    // resource tiles from reachable ground, without opening rocks or cliffs.
    var harvest=new HashSet<int>();foreach(Point p in r.Resources)for(int dy=0;dy<2;dy++)for(int dx=0;dx<2;dx++)harvest.Add((p.Y+dy)*192+p.X+dx);
    var reachable=(bool[])seen.Clone();var pending=new Queue<int>();for(int at=0;at<36864;at++)if(reachable[at])pending.Enqueue(at);
    while(pending.Count>0){int at=pending.Dequeue(),x=at%192,y=at/192;foreach(int n in new[]{x>0?at-1:-1,x<191?at+1:-1,y>0?at-192:-1,y<191?at+192:-1})if(n>=0&&!reachable[n]&&(harvest.Contains(n)||pass[n])){reachable[n]=true;pending.Enqueue(n);}}
    foreach(Point p in r.Resources)if(!reachable[p.Y*192+p.X])throw new InvalidDataException("Unreachable resource biome.");
   }
  }
 }
 static Level CopyLevel(Level source){var m=new Level();for(int i=0;i<9;i++)m.Blocks[i]=(byte[])source.Blocks[i].Clone();return m;}
  static Result CopyEditorState(Result r){return new Result{Settings=r.Settings,Map=CopyLevel(r.Map),Imported=r.Imported,Land=r.Land,Reserved=r.Reserved,Starts=r.Starts,StartNumbers=r.StartNumbers,Coverage=r.Coverage,Report=r.Report,Resources=new List<Point>(r.Resources),ResourceTypes=new List<int>(r.ResourceTypes),Creatures=new List<Point>(r.Creatures),CreatureTypes=new List<int>(r.CreatureTypes),Relief=new List<Point>(r.Relief),Scenery=new List<Point>(r.Scenery),Mines=new List<Point>(r.Mines),Blocked=new HashSet<int>(r.Blocked),Roads=new Dictionary<Point,int>(r.Roads),Bridges=new Dictionary<Point,int>(r.Bridges),Walls=new Dictionary<Point,int>(r.Walls)};}
 static void CommitEditorState(Result r,Result source){r.Map=source.Map;r.Resources=source.Resources;r.ResourceTypes=source.ResourceTypes;r.Relief=source.Relief;r.Scenery=source.Scenery;r.Blocked=source.Blocked;r.Roads=source.Roads;r.Bridges=source.Bridges;r.Mines=source.Mines;r.Walls=source.Walls;}
 static bool EditorGround(Result r,int cell){int word=r.Map.Word(3,cell),id=word&2047;return Ground(word>>11)||id>0&&r.Map.Blocks[4][id*32+1]==4;}
 static int FreePathId(Result r){for(int i=1;i<2048;i++)if(r.Map.Blocks[4][i*32+1]==0)return i;throw new InvalidDataException("This map has reached the native object limit. Undo a path before adding more.");}
 static void ClearRoadTile(Result r,int cell){
  int x=cell%96*2,y=cell/96*2;
  for(int dy=0;dy<2;dy++)for(int dx=0;dx<2;dx++){int id=r.Map.Word(3,(y+dy)*192+x+dx)&2047;if(id!=0){int category=r.Map.Blocks[4][id*32+1],type=r.Map.Blocks[4][id*32];if(category!=4&&!(category==5&&(type==3||type==4||type==1&&r.Walls.ContainsKey(new Point(x+dx,y+dy)))))throw new InvalidDataException("A path overlaps a unit or another object. Draw around it.");}}
  for(int i=r.Resources.Count-1;i>=0;i--)if(Cell(r.Resources[i].X/2,r.Resources[i].Y/2)==cell){r.Resources.RemoveAt(i);r.ResourceTypes.RemoveAt(i);}
  r.Relief.RemoveAll(p=>Cell(p.X/2,p.Y/2)==cell);r.Scenery.RemoveAll(p=>Cell(p.X/2,p.Y/2)==cell);
  int slot=Array.IndexOf(r.Map.Blocks[0],(byte)r.Settings.Terrain);if(slot<0)throw new InvalidDataException("Missing terrain material.");r.Map.Word(2,cell,0xf000|(slot<<2));
  for(int dy=0;dy<2;dy++)for(int dx=0;dx<2;dx++){int at=(y+dy)*192+x+dx;r.Map.Word(3,at,0xf800|(r.Map.Word(3,at)&2047));if(!r.Walls.ContainsKey(new Point(x+dx,y+dy)))r.Blocked.Remove(at);}
 }
 static void PathObject(Result r,byte[] template,Point p,bool bridge,int frame){
  int width=bridge?2:1;if(p.X<0||p.Y<0||p.X+width>192||p.Y+width>192)throw new InvalidDataException("Draw paths inside the map.");
  int old=r.Map.Word(3,p.Y*192+p.X)&2047;
  if(old>0){int category=r.Map.Blocks[4][old*32+1];if(bridge&&category==4){SetWord(r.Map.Blocks[4],old*32+8,frame);r.Bridges[p]=frame;return;}if(!bridge&&category==5&&(r.Map.Blocks[4][old*32]==3||r.Map.Blocks[4][old*32]==4)){r.Roads[p]=old;return;}throw new InvalidDataException("A path overlaps a unit or another object. Draw around it.");}
  for(int dy=0;dy<width;dy++)for(int dx=0;dx<width;dx++)if((r.Map.Word(3,(p.Y+dy)*192+p.X+dx)&2047)!=0)throw new InvalidDataException("Path pieces overlap another object.");
  int id=FreePathId(r);byte[] record=(byte[])template.Clone();SetWord(record,2,0);SetWord(record,4,p.X);SetWord(record,6,p.Y);SetWord(record,8,frame);record[24]=0;Buffer.BlockCopy(record,0,r.Map.Blocks[4],id*32,32);
  for(int dy=0;dy<width;dy++)for(int dx=0;dx<width;dx++){int at=(p.Y+dy)*192+p.X+dx;r.Map.Word(3,at,(r.Map.Word(3,at)&0xf800)|id);r.Blocked.Remove(at);}
  if(bridge)r.Bridges[p]=frame;else r.Roads[p]=id;
 }
 static IEnumerable<Point> TracePath(Point a,Point b){int x=a.X,y=a.Y,dx=Math.Abs(b.X-x),dy=Math.Abs(b.Y-y),sx=x<b.X?1:-1,sy=y<b.Y?1:-1,error=dx-dy;yield return a;while(x!=b.X||y!=b.Y){int twice=2*error;if(twice>-dy){error-=dy;x+=sx;yield return new Point(x,y);}if(twice<dx){error+=dx;y+=sy;yield return new Point(x,y);}}}
 static void PaintRoad(Result r,Library library,Point p){
  for(int dy=0;dy<2;dy++)for(int dx=0;dx<2;dx++){Point at=new Point(p.X+dx,p.Y+dy);if(at.X<0||at.X>=192||at.Y<0||at.Y>=192)continue;int cell=Cell(at.X/2,at.Y/2);if(!r.Land[cell])throw new InvalidDataException("Roads must stay on land. Use Bridge to cross water.");ClearRoadTile(r,cell);PathObject(r,library.Objects[5*256+3],at,false,0);}
 }
 static bool BridgeWater(Result r,Point p){return p.X>=0&&p.Y>=0&&p.X+1<192&&p.Y+1<192&&(!r.Land[Cell(p.X/2,p.Y/2)]||Enumerable.Range(0,4).Any(k=>(r.Map.Word(3,(p.Y+k/2)*192+p.X+k%2)>>11)==30));}
 static void ApplyPath(Result r,Library library,PathEdit edit){
  if(edit.Resource>=0){var traced=new List<Point>();if(edit.Points.Count==1)traced.Add(edit.Points[0]);else for(int i=1;i<edit.Points.Count;i++)traced.AddRange(TracePath(edit.Points[i-1],edit.Points[i]));foreach(int cell in traced.Where(p=>p.X>=0&&p.X<192&&p.Y>=0&&p.Y<192).Select(p=>Cell(p.X/2,p.Y/2)).Distinct()){Point at=new Point(cell%96*2,cell/96*2);int existing=r.Resources.IndexOf(at);if(existing>=0&&r.ResourceTypes[existing]==edit.Resource)continue;if(!r.Land[cell]||r.Starts.Any(start=>Math.Abs(start.X-at.X)<6&&Math.Abs(start.Y-at.Y)<6)||Enumerable.Range(0,4).Any(k=>{int pos=(at.Y+k/2)*192+at.X+k%2;return !Ground(r.Map.Word(3,pos)>>11)||(r.Map.Word(3,pos)&2047)!=0||r.Blocked.Contains(pos);}))throw new InvalidDataException("Place resources on clear land, away from starting positions and objects.");ClearRoadTile(r,cell);var stamps=edit.Resource==0?library.Woods:library.Crystals;TerrainStampSingle(r,cell,stamps[(int)(Hash(r.Settings.Key^(uint)cell^(uint)(edit.Resource*977))%(uint)stamps.Count)],true,edit.Resource,r.Resources);}return;}
  if(edit.Wall){var wallPoints=new List<Point>();if(edit.Points.Count==1)wallPoints.Add(edit.Points[0]);else for(int i=1;i<edit.Points.Count;i++)wallPoints.AddRange(TracePath(edit.Points[i-1],edit.Points[i]));foreach(Point p in wallPoints.Distinct()){if(r.Walls.ContainsKey(p))continue;if(p.X<0||p.X>=192||p.Y<0||p.Y>=192||!r.Land[Cell(p.X/2,p.Y/2)]||!Ground(r.Map.Word(3,p.Y*192+p.X)>>11)||r.Blocked.Contains(p.Y*192+p.X)||(r.Map.Word(3,p.Y*192+p.X)&2047)!=0||r.Starts.Any(start=>Math.Abs(start.X-p.X)<6&&Math.Abs(start.Y-p.Y)<6))throw new InvalidDataException("Draw solid walls on clear land, away from starting positions, units and objects.");ClearRoadTile(r,Cell(p.X/2,p.Y/2));var wall=(byte[])library.Objects[5*256+2].Clone();wall[0]=1;SetWord(wall,10,209);SetWord(wall,8,0);Place(r,wall,FreePathId(r),0,p,0);r.Walls[p]=0;r.Blocked.Add(p.Y*192+p.X);}return;}
  if(edit.Mine){var minePoints=new List<Point>();if(edit.Points.Count==1)minePoints.Add(edit.Points[0]);else for(int i=1;i<edit.Points.Count;i++)minePoints.AddRange(TracePath(edit.Points[i-1],edit.Points[i]));foreach(Point p in minePoints){if(r.Mines.Any(m=>(m.X-p.X)*(m.X-p.X)+(m.Y-p.Y)*(m.Y-p.Y)<16))continue;if(p.X<0||p.X>=192||p.Y<0||p.Y>=192||!r.Land[Cell(p.X/2,p.Y/2)]||!Ground(r.Map.Word(3,p.Y*192+p.X)>>11)||r.Blocked.Contains(p.Y*192+p.X)||(r.Map.Word(3,p.Y*192+p.X)&2047)!=0)throw new InvalidDataException("Place mines on clear land, away from units and objects.");int id=FreePathId(r);Place(r,library.Objects[5*256],id,0,p,0);r.Mines.Add(p);r.Blocked.Add(p.Y*192+p.X);}return;}
  if(edit.Points.Count<2)return;
  if(!edit.Bridge){for(int i=1;i<edit.Points.Count;i++)foreach(Point p in TracePath(edit.Points[i-1],edit.Points[i]))PaintRoad(r,library,p);return;}
  Point a=edit.Points[0],b=edit.Points[edit.Points.Count-1];a=new Point(a.X/2*2,a.Y/2*2);b=new Point(b.X/2*2,b.Y/2*2);bool horizontal=Math.Abs(b.X-a.X)>=Math.Abs(b.Y-a.Y);if(horizontal)b.Y=a.Y;else b.X=a.X;var points=TracePath(a,b).Where(p=>p.X%2==0&&p.Y%2==0).ToList();
  if(horizontal&&points[0].X>points[points.Count-1].X||!horizontal&&points[0].Y>points[points.Count-1].Y)points.Reverse();
  var wet=points.Select(p=>BridgeWater(r,p)).ToArray();for(int i=0;i<points.Count;i++){Point p=points[i];if(wet[i]){int frame=horizontal?4:1;if(edit.LegacyBridgeRoads?i==0:i==0||!wet[i-1])frame=horizontal?3:0;else if(edit.LegacyBridgeRoads?i==points.Count-1:i==points.Count-1||!wet[i+1])frame=horizontal?5:2;PathObject(r,library.Objects[4*256],p,true,frame);}else if(edit.LegacyBridgeRoads)PaintRoad(r,library,p);}
 }
 public static void RebuildPaths(Result r,string game){if(r.EditorBase==null)r.EditorBase=CopyEditorState(r);var state=CopyEditorState(r.EditorBase);foreach(var edit in r.Edits)ApplyPath(state,Templates(game),edit);CommitEditorState(r,state);}
 public static void AddPath(Result r,string game,IEnumerable<Point> points,bool bridge){var edit=new PathEdit{Bridge=bridge,Points=points.ToList()};if(edit.Points.Count<2)return;{Point a=edit.Points[0],b=edit.Points[edit.Points.Count-1];a=new Point(a.X/2*2,a.Y/2*2);b=new Point(b.X/2*2,b.Y/2*2);if(Math.Abs(b.X-a.X)>=Math.Abs(b.Y-a.Y))b.Y=a.Y;else b.X=a.X;edit.Points=new List<Point>{a,b};if(bridge&&!TracePath(a,b).Where(p=>p.X%2==0&&p.Y%2==0).Any(p=>BridgeWater(r,p)))return;}r.Edits.Add(edit);try{RebuildPaths(r,game);}catch{r.Edits.RemoveAt(r.Edits.Count-1);throw;}}
 public static void AddMines(Result r,string game,IEnumerable<Point> points){var edit=new PathEdit{Mine=true,Points=points.ToList()};if(edit.Points.Count==0)return;r.Edits.Add(edit);try{RebuildPaths(r,game);}catch{r.Edits.RemoveAt(r.Edits.Count-1);throw;}}
 public static void AddWalls(Result r,string game,IEnumerable<Point> points){var edit=new PathEdit{Wall=true,Points=points.ToList()};if(edit.Points.Count==0)return;if(edit.Points.Count>1){Point a=edit.Points[0],b=edit.Points[edit.Points.Count-1];a=new Point(a.X/2*2,a.Y/2*2);b=new Point(b.X/2*2,b.Y/2*2);if(Math.Abs(b.X-a.X)>=Math.Abs(b.Y-a.Y))b.Y=a.Y;else b.X=a.X;edit.Points=new List<Point>{a,b};}r.Edits.Add(edit);try{RebuildPaths(r,game);}catch{r.Edits.RemoveAt(r.Edits.Count-1);throw;}}
 public static void AddResources(Result r,string game,IEnumerable<Point> points,int resource){if(resource<0||resource>1)throw new ArgumentException("Unknown resource type.");var edit=new PathEdit{Resource=resource,Points=points.ToList()};if(edit.Points.Count==0)return;r.Edits.Add(edit);try{RebuildPaths(r,game);}catch{r.Edits.RemoveAt(r.Edits.Count-1);throw;}}
 public static void UndoDraw(Result r,string game,int tool){for(int i=r.Edits.Count-1;i>=0;i--)if(r.Edits[i].Tool==tool){r.Edits.RemoveAt(i);RebuildPaths(r,game);return;}}
 public static void EraseDraw(Result r,string game,Point at,int tool){for(int i=r.Edits.Count-1;i>=0;i--){var e=r.Edits[i];if(e.Tool!=tool)continue;bool hit=e.Points.Count==1&&DistanceToSegment(at,e.Points[0],e.Points[0])<5;for(int j=1;j<e.Points.Count;j++)if(DistanceToSegment(at,e.Points[j-1],e.Points[j])<5)hit=true;if(hit){r.Edits.RemoveAt(i);RebuildPaths(r,game);return;}}}
 static bool MatchesDraw(PathEdit edit,bool? bridge,bool? mine,bool? wall){if(edit.Resource>=0&&(bridge.HasValue||mine.HasValue||wall.HasValue))return false;if(wall.HasValue&&edit.Wall!=wall.Value)return false;if(edit.Wall&&(bridge.HasValue||mine.HasValue)&&wall!=true)return false;return !(bridge.HasValue&&(edit.Mine||edit.Bridge!=bridge.Value)||mine.HasValue&&edit.Mine!=mine.Value);}
 public static void UndoPath(Result r,string game,bool? bridge=null,bool? mine=null,bool? wall=null){for(int i=r.Edits.Count-1;i>=0;i--){if(!MatchesDraw(r.Edits[i],bridge,mine,wall))continue;r.Edits.RemoveAt(i);RebuildPaths(r,game);return;}}
 public static void ErasePath(Result r,string game,Point at,bool? bridge=null,bool? mine=null,bool? wall=null){for(int i=r.Edits.Count-1;i>=0;i--){var e=r.Edits[i];if(!MatchesDraw(e,bridge,mine,wall))continue;bool hit=e.Points.Count==1&&DistanceToSegment(at,e.Points[0],e.Points[0])<5;for(int j=1;j<e.Points.Count;j++)if(DistanceToSegment(at,e.Points[j-1],e.Points[j])<5)hit=true;if(hit){r.Edits.RemoveAt(i);RebuildPaths(r,game);return;}}}

 public static void ValidateStartNumbers(Result r){
  if(r.Starts==null||r.Starts.Length!=r.Settings.Players||r.StartNumbers==null||r.StartNumbers.Length!=r.Settings.Players||
    !r.StartNumbers.OrderBy(n=>n).SequenceEqual(Enumerable.Range(1,r.Settings.Players)))
   throw new InvalidDataException("Assign every player number from 1 to "+r.Settings.Players+" exactly once. Clear or change duplicate numbers and fill every empty marker before exporting.");
 }
 public static Level NumberedMap(Result r){
  ValidateStartNumbers(r);var map=new Level();for(int b=0;b<9;b++)map.Blocks[b]=(byte[])r.Map.Blocks[b].Clone();
  for(int id=1;id<2048;id++){int at=id*32,raw=map.Blocks[4][at+24],owner=raw>=9&&raw<=12?raw-4:raw<=4?raw:0;if(map.Blocks[4][at+1]!=0&&owner>=1&&owner<=r.Settings.Players){int number=r.StartNumbers[owner-1];map.Blocks[4][at+24]=(byte)(number>=5?number+4:number);}}
  return map;
 }
 public static void Export(Result r,string directory){
  Validate(r);var exportMap=NumberedMap(r);
  Directory.CreateDirectory(directory);string path=Path.Combine(directory,r.FileId);if(File.Exists(path+".LVL")||File.Exists(path+".WSC"))throw new IOException("This seed and settings have already been exported here. Choose another folder or seed.");
  string title=r.Settings.Name.Trim();if(title.Length==0)title=r.Settings.AutomaticName;title=new string(title.Where(c=>c>=32&&c<=126&&c!='=').Take(32).ToArray());
  var t=new StringBuilder();t.AppendLine("[General]");t.AppendLine("GameType=0");t.AppendLine("CommunityMap=1");t.AppendLine("CommunityType="+r.Settings.MapType);t.AppendLine("Author=War Wind Map Generator");t.AppendLine("Title="+title);t.AppendLine("Description="+(r.Settings.WaveMode?(r.Settings.MapType==1?"Convoy: escort Eaggra workers across the map; lose at "+r.Settings.ConvoyLossLimit+" deaths. ":"Last Stand: ")+(r.Settings.MapType==1?"Protect the convoy until the game timer ends. ":r.Settings.SurvivalSeconds==0?"survive as long as possible together. ":"survive "+(r.Settings.SurvivalSeconds/60)+" minutes together. ")+r.Settings.WaveGroups+" groups of "+r.Settings.WaveUnits+" creatures first invade at "+r.Settings.FirstWaveSeconds+" seconds. Waves grow stronger and faster from an initial "+r.Settings.WaveSeconds+"-second interval (minimum 60 seconds). Requires updated Yavaun Unbound.":"Generated "+r.Settings.Players+"-player map. Seed "+r.Settings.Seed.Replace('\r',' ').Replace('\n',' ')+". Experimental terrain; please report visual or gameplay issues."));t.AppendLine("Victory=0");t.AppendLine("Duration=0");if(r.Settings.WaveMode){t.AppendLine("SurvivalSeconds="+(r.Settings.MapType==1?2100:r.Settings.SurvivalSeconds));if(r.Settings.MapType==1){Point[] ends=ConvoyEndpoints(r);t.AppendLine("ConvoyAX="+ends[0].X);t.AppendLine("ConvoyAY="+ends[0].Y);t.AppendLine("ConvoyBX="+ends[1].X);t.AppendLine("ConvoyBY="+ends[1].Y);t.AppendLine("ConvoyFerry=1");t.AppendLine("ConvoyDirection="+r.Settings.ConvoyDirection);t.AppendLine("ConvoyFirstSeconds="+r.Settings.ConvoyFirstSeconds);t.AppendLine("ConvoyInterval="+r.Settings.ConvoyInterval);t.AppendLine("ConvoyUnits="+r.Settings.ConvoyUnits);t.AppendLine("ConvoyLossLimit="+r.Settings.ConvoyLossLimit);}t.AppendLine("WaveProgression=1");t.AppendLine("FirstWaveSeconds="+r.Settings.FirstWaveSeconds);t.AppendLine("StartingResources="+r.Settings.StartingResources);t.AppendLine("WaveSeconds="+r.Settings.WaveSeconds);t.AppendLine("WaveGroups="+r.Settings.WaveGroups);t.AppendLine("WaveUnits="+r.Settings.WaveUnits);t.AppendLine("WaveCreature=7");t.AppendLine("PlayableSize="+r.Settings.Size);}t.AppendLine("MapPath=DATA\\NETWORK\\"+r.FileId+".LVL");t.AppendLine();if(r.Settings.WaveMode){t.AppendLine("[WaveCreatures]");for(int type=0;type<12;type++)t.AppendLine("Type"+type+"="+r.Settings.WaveCreatureShares[type]);t.AppendLine();}t.AppendLine("[Players]");
  for(int i=1;i<=8;i++){t.AppendLine("Name"+i+"=Player "+i);t.AppendLine("Type"+i+"="+(i<=r.Settings.Players?3:0));t.AppendLine("Race"+i+"=4");}
  foreach(string section in new[]{"Alliances","Resources","Influences"}){t.AppendLine();t.AppendLine("["+section+"]");for(int i=1;i<=8;i++)t.AppendLine("Player"+i+"="+(section=="Resources"?(r.Settings.WaveMode?(i<=r.Settings.Players?r.Settings.StartingResources:0):5000):section=="Alliances"&&r.Settings.WaveMode&&i<=r.Settings.Players?((1<<r.Settings.Players)-1)&~(1<<(i-1)):0));}
  t.AppendLine();t.AppendLine("[Generator]");t.AppendLine("RoadSegments="+r.Roads.Count);t.AppendLine("BridgeSegments="+r.Bridges.Count);t.AppendLine("WallSegments="+r.Walls.Count);t.AppendLine("WaterFormations="+r.Settings.WaterFormations);t.AppendLine("Symmetry="+r.Settings.SymmetryName);t.AppendLine("SymmetryMode="+r.Settings.SymmetryMode);t.AppendLine("LandmineDensity="+r.Settings.LandmineDensity);t.AppendLine("Landmines="+r.Mines.Count);t.AppendLine("HarvestablePatches="+r.Resources.Count);t.AppendLine("NeutralCreatures="+r.Creatures.Count);t.AppendLine("ResourceDensity="+r.Settings.ResourceDensity);
  t.AppendLine();t.AppendLine("[AI]");for(int i=1;i<=8;i++){t.AppendLine("Production"+i+"=0");t.AppendLine("Stance"+i+"=1");}
  string temporary=path+".pending",scenario=path+".scenario-pending";try{exportMap.Save(temporary);var parsed=Level.Read(temporary);for(int i=0;i<9;i++)if(!parsed.Blocks[i].SequenceEqual(exportMap.Blocks[i]))throw new InvalidDataException("Export round-trip failed.");File.WriteAllText(scenario,t.ToString(),Encoding.ASCII);File.Move(temporary,path+".LVL");File.Move(scenario,path+".WSC");}finally{if(File.Exists(temporary))File.Delete(temporary);if(File.Exists(scenario))File.Delete(scenario);}
 }
}
}




















