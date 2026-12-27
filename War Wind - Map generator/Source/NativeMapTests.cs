using System;
using System.IO;
using System.Runtime.InteropServices;

class NativeMapTests {
 [DllImport("kernel32.dll")]static extern IntPtr VirtualAlloc(IntPtr p,UIntPtr n,uint mode,uint protect);
 [UnmanagedFunctionPointer(CallingConvention.Cdecl)]delegate int CallFn();
 [UnmanagedFunctionPointer(CallingConvention.StdCall)]delegate int ReadFn(int destination,int size,int count,int handle);
 static MemoryStream file;static ReadFn reader;static int checks;
 static void Bytes(int a,byte[] b){Marshal.Copy(b,0,new IntPtr(a),b.Length);}static void W(int a,int v){Marshal.WriteInt32(new IntPtr(a),v);}static int R(int a){return Marshal.ReadInt32(new IntPtr(a));}
 static int Call(int fn,int a,int d=0,int b=0,int c=0){using(var mem=new MemoryStream())using(var w=new BinaryWriter(mem)){w.Write((byte)0x60);w.Write((byte)0xb8);w.Write(a);if(fn==0x447226){w.Write((byte)0xbd);w.Write(a);}w.Write((byte)0xba);w.Write(d);w.Write((byte)0xbb);w.Write(b);w.Write((byte)0xb9);w.Write(c);w.Write((byte)0xbe);w.Write(fn);w.Write(new byte[]{0xff,0xd6,0xa3,0x10,0xff,0x65,0,0x61,0xa1,0x10,0xff,0x65,0,0xc3});Bytes(0x65fc00,mem.ToArray());}return ((CallFn)Marshal.GetDelegateForFunctionPointer(new IntPtr(0x65fc00),typeof(CallFn)))();}
 static void Check(bool value,string message){checks++;if(!value)throw new Exception(message);}
 static byte[] NativeImage(string path){byte[] raw=File.ReadAllBytes(path);if(raw[0]!=0x4d||raw[1]!=0x5a)return raw;int pe=BitConverter.ToInt32(raw,0x3c),sections=BitConverter.ToUInt16(raw,pe+6),opt=pe+24,table=opt+BitConverter.ToUInt16(raw,pe+20);if(BitConverter.ToUInt32(raw,opt+28)!=0x400000)throw new Exception("Unsupported executable image base.");byte[] image=new byte[0x260000];int headers=BitConverter.ToInt32(raw,opt+60);Buffer.BlockCopy(raw,0,image,0,headers);for(int i=0;i<sections;i++){int p=table+i*40,va=BitConverter.ToInt32(raw,p+12),size=BitConverter.ToInt32(raw,p+16),offset=BitConverter.ToInt32(raw,p+20);if(size>0&&offset+size<=raw.Length&&va+size<=image.Length)Buffer.BlockCopy(raw,offset,image,va,size);}if(image[0x44920]!=0x53||image[0x25c69]!=0x66)throw new Exception("Unsupported War Wind executable.");return image;}
 static int Main(string[] args){try{
  if(VirtualAlloc(new IntPtr(0x400000),(UIntPtr)0x260000,0x3000,0x40)!=new IntPtr(0x400000))return 77;Bytes(0x400000,NativeImage(args[0]));
  reader=(dest,size,count,handle)=>{int n=checked(size*count);byte[] buffer=new byte[n];int got=file.Read(buffer,0,n);Marshal.Copy(buffer,0,new IntPtr(dest),got);return got/size;};
  // Adapt only the file source. Actual native header and block readers run unchanged.
  Bytes(0x49ab5c,new byte[]{0x60,0x51,0x53,0x52,0x50,0xb8,0,0,0,0,0xff,0xd0,0x89,0x44,0x24,0x1c,0x61,0xc3});W(0x49ab62,Marshal.GetFunctionPointerForDelegate(reader).ToInt32());
  Bytes(0x4157a4,new byte[]{0xc3});Bytes(0x484db0,new byte[]{0xc3});Bytes(0x41051c,new byte[]{0xff,0x05,0,0xff,0x65,0,0xc3});
  foreach(string path in Directory.GetFiles(args[1],"*.LVL",SearchOption.AllDirectories)){
   file=new MemoryStream(File.ReadAllBytes(path));W(0x65ff00,0);
   foreach(int fn in new[]{0x444920,0x444dbc,0x444e3c,0x444efc,0x444f3c,0x444fa0,0x445004,0x445068,0x44516c})Call(fn,1);
   Check(R(0x65ff00)==0,"native map reader rejected "+path);Check(file.Position==file.Length,"native reader consumed exact file");
   // Run the game's actual serialized-owner translation, stopping before placement.
   // Raw values 5..8 are NPC clans; multiplayer slots 5..8 are stored as 9..12.
   Bytes(0x44723c,new byte[]{0xc3});
   for(int id=1;id<2048;id++){int at=0x5044a0+id*124;if(Marshal.ReadByte(new IntPtr(at+1))!=0)Call(0x447226,at);}
   // Match the startup leader predicate: category 2 and unit-definition kind 1.
   int[] leaders=new int[9];int looseItems=0,neutralCreatures=0,decorations=0;
   for(int id=1;id<2048;id++){
    int at=0x5044a0+id*124;int kind=Marshal.ReadByte(new IntPtr(at+1)),type=Marshal.ReadByte(new IntPtr(at));
    if(kind==6)looseItems++;if(kind==5&&type==0)decorations++;if(kind==2&&type<12){Check(Marshal.ReadByte(new IntPtr(at+24))==0,"neutral creature ownership");neutralCreatures++;}
    if(kind!=2||Marshal.ReadByte(new IntPtr(0x4b3c38+type*32))!=1)continue;
    int owner=Marshal.ReadByte(new IntPtr(at+24));Check(owner>=1&&owner<=8,"leader owner");leaders[owner]++;
    int x=Marshal.ReadInt16(new IntPtr(at+4)),y=Marshal.ReadInt16(new IntPtr(at+6));
    Check(Call(0x423cd0,id,x,y)==1,"native startup accepts leader placement");
    int ext=Marshal.ReadInt16(new IntPtr(at+2));Check(Marshal.ReadInt16(new IntPtr(0x4ea7a0+ext*120))==id,"leader unit extension");
   }
   int actual=0;for(int owner=1;owner<=8;owner++)if(leaders[owner]>0){Check(leaders[owner]==1,"one native faction leader per active player");actual++;}
   // WSC includes eight slots; enabled slots have TypeN=3.
   int expected=0;string scenario=File.ReadAllText(Path.ChangeExtension(path,".WSC"));for(int owner=1;owner<=8;owner++)if(scenario.Contains("Type"+owner+"=3"))expected++;
   Check(actual==expected,"native leaders cover all enabled slots");
   string mineLine=Array.Find(File.ReadAllLines(Path.ChangeExtension(path,".WSC")),line=>line.StartsWith("Landmines="));Check(decorations==(mineLine==null?0:int.Parse(mineLine.Substring(10))),"native mine count matches explicit generation setting");Check(looseItems==0,"no lootable objects substituted for resources or scenery");
   // Native movement must recognize exported bridge footprints and road cells.
   for(int id=1;id<2048;id++){int at=0x5044a0+id*124,kind=Marshal.ReadByte(new IntPtr(at+1)),type=Marshal.ReadByte(new IntPtr(at));if(kind!=4&&!(kind==5&&(type==3||type==4)))continue;int x=Marshal.ReadInt16(new IntPtr(at+4)),y=Marshal.ReadInt16(new IntPtr(at+6)),width=kind==4?2:1;for(int dy=0;dy<width;dy++)for(int dx=0;dx<width;dx++){W(0x65ff20,(x+dx)|((y+dy)<<16));Check(Call(0x425568,-1,0x65ff20,1)==1,"native path movement "+path+" id="+id+" kind="+kind+" type="+type+" at="+(x+dx)+","+(y+dy)+" terrain="+Marshal.ReadInt16(new IntPtr(0x4f1f28+((y+dy)*192+x+dx)*2)).ToString("X4"));if(kind==4)Check(Call(0x425568,-6,0x65ff20,1)==1,"native bridge vehicle movement");}}
   // Trees and crystal must be terrain resources, not loose cargo objects.
   int nativeResourceCells=0;
   for(int y=0;y<192;y++)for(int x=0;x<192;x++){
    int value=Marshal.ReadInt16(new IntPtr(0x4f1f28+(y*192+x)*2))&65535,kind=value>>11;
    if(kind==0||kind==1){Check(Call(0x424e4c,x,y)==1,"native harvestable tree predicate");nativeResourceCells++;}
    if(kind==6||kind==7){Check(Call(0x424f08,x,y)==1,"native harvestable crystal predicate");nativeResourceCells++;}
   }
   string metadata=File.ReadAllText(Path.ChangeExtension(path,".WSC"));if(metadata.Contains("HarvestablePatches=0\r\n"))Check(nativeResourceCells==0,"zero resource density");else Check(nativeResourceCells>0,"generated map contains native harvestable resources");
   // Native shoreline sand remains walkable; water remains blocked.
   bool coastTested=false;for(int y=1;y<191&&!coastTested;y++)for(int x=1;x<191&&!coastTested;x++){int value=Marshal.ReadInt16(new IntPtr(0x4f1f28+(y*192+x)*2))&65535;if((value>>11)==29&&(value&2047)==0){W(0x65ff20,x|(y<<16));Check(Call(0x425568,-1,0x65ff20,1)==1,"native shoreline sand movement");coastTested=true;}}
   // Check representative terrain through the game's own infantry collision query.
   bool ground=false,water=false;
   for(int y=2;y<190&&(!ground||!water);y++)for(int x=2;x<190&&(!ground||!water);x++){
    int value=Marshal.ReadInt16(new IntPtr(0x4f1f28+(y*192+x)*2))&65535;if((value&2047)!=0)continue;
    if((value==0xf800&&!ground)||(value==0xf000&&!water)){
     W(0x65ff20,x|(y<<16));int pass=Call(0x425568,-1,0x65ff20,1);Check(pass==(value==0xf800?1:0),"native land/water movement classification");if(value==0xf800)ground=true;else water=true;
    }
   }
   Check(ground&&water,"land and water sampled");
  }
  Console.WriteLine("PASS: "+checks+" checks using War Wind's actual map readers and collision routine.");return 0;
 }catch(Exception e){Console.Error.WriteLine(e);return 1;}}
}
