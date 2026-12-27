using System;using System.Runtime.InteropServices;using System.IO;
class AlertTests{
 [DllImport("kernel32.dll")]static extern IntPtr VirtualAlloc(IntPtr a,UIntPtr n,uint t,uint p);
 [DllImport("kernel32.dll",CharSet=CharSet.Unicode)]static extern IntPtr LoadLibrary(string p);
 [DllImport("kernel32.dll")]static extern IntPtr GetProcAddress(IntPtr m,string n);
 [UnmanagedFunctionPointer(CallingConvention.Cdecl)]delegate void Record(IntPtr p);
 [UnmanagedFunctionPointer(CallingConvention.Cdecl)]delegate void Draw(IntPtr p,int pitch,int wide);
 [UnmanagedFunctionPointer(CallingConvention.Cdecl)]delegate int Latest(IntPtr p);
 [UnmanagedFunctionPointer(CallingConvention.Cdecl)]delegate void Age(uint ms);
 [UnmanagedFunctionPointer(CallingConvention.Cdecl)]delegate void Reset();
 [UnmanagedFunctionPointer(CallingConvention.Cdecl)]delegate void Position(IntPtr p);
 [UnmanagedFunctionPointer(CallingConvention.Cdecl)]delegate int Input(uint m,uint k,int l);
 static int checks;static void Check(bool b,string m){checks++;if(!b)throw new Exception(m);}
 static void B(int a,int n){Marshal.WriteByte(new IntPtr(a),(byte)n);}static void W(int a,int n){Marshal.WriteInt16(new IntPtr(a),(short)n);}static void D(int a,int n){Marshal.WriteInt32(new IntPtr(a),n);}
 static T Fn<T>(IntPtr m,string name)where T:class{return Marshal.GetDelegateForFunctionPointer(GetProcAddress(m,name),typeof(T))as T;}
 static int Main(){foreach(int a in new[]{0x410000,0x4b0000,0x4c0000,0x500000,0x540000,0x650000})if(VirtualAlloc(new IntPtr(a),(UIntPtr)65536,0x3000,0x40)!=new IntPtr(a))return 77;
 var dll=LoadLibrary(Path.GetFullPath("work/attack-alerts/test-dsound.dll"));if(dll==IntPtr.Zero)throw new Exception("Cannot load fixture module");var record=Fn<Record>(dll,"CmdPauseTestAttackRecord");var draw=Fn<Draw>(dll,"CmdPauseTestAttackDraw");var latest=Fn<Latest>(dll,"CmdPauseTestAttackLatest");var age=Fn<Age>(dll,"CmdPauseTestAttackAge");var reset=Fn<Reset>(dll,"CmdPauseTestAttackReset");var input=Fn<Input>(dll,"CmdPauseTestAttackInput");
 IntPtr obj=new IntPtr(0x50451c),coords=Marshal.AllocHGlobal(8),pixels=Marshal.AllocHGlobal(1280*720);byte[] blank=new byte[1280*720],data=new byte[blank.Length];
 D(0x4b25a4,0x41fd58);D(0x4c2bf0,640);D(0x4c2bec,480);D(0x542530,100);B(0x4b342c,1);B(0x50451c+24,1);W(0x50451c+4,180);W(0x50451c+6,180);B(0x41913c,0xc3);B(0x650200+116,116);
 record(obj);Check(latest(coords)==1&&Marshal.ReadInt32(coords)==180&&Marshal.ReadInt32(coords,4)==180,"offscreen own attack recorded");Marshal.Copy(blank,0,pixels,blank.Length);draw(pixels,640,0);Marshal.Copy(pixels,data,0,data.Length);Check(data[(136+90)*640+530+90]!=0,"classic minimap marker");Check((Marshal.ReadByte(new IntPtr(0x4b264c))&2)!=0,"classic minimap invalidated to clear marker");
 age(3001);Marshal.Copy(blank,0,pixels,blank.Length);draw(pixels,640,0);Marshal.Copy(pixels,data,0,data.Length);Check(Array.TrueForAll(data,x=>x==0),"marker expires after three seconds");Check(latest(coords)==1,"hotkey retains latest attack after pulse expiry");Check(input(0x100,116,0)==1,"default F5 handled");Check(Marshal.ReadByte(new IntPtr(0x5440e5))==169&&Marshal.ReadByte(new IntPtr(0x5440e4))==171,"camera centred and edge-clamped");
 B(0x5440da,1);Check(input(0x100,116,0)==0,"typing bypass");B(0x5440da,0);W(0x4b2648,1);Check(input(0x100,116,0)==0,"dialog bypass");W(0x4b2648,0);B(0x650200+116,0);B(0x650200+71,116);Check(input(0x100,116,0)==0&&input(0x100,71,0)==1,"rebound hotkey uses launcher map");
 reset();B(0x50451c+24,2);record(obj);Check(latest(coords)==0,"enemy attacks do not reveal enemy location");B(0x50451c+24,1);B(0x5440e5,0);B(0x5440e4,0);W(0x50451c+4,4);W(0x50451c+6,4);record(obj);Check(latest(coords)==0,"onscreen attack ignored");W(0x50451c+4,180);W(0x50451c+6,180);record(obj);D(0x542530,1);Marshal.Copy(blank,0,pixels,blank.Length);draw(pixels,640,0);Check(latest(coords)==0,"load/frame rollback clears stale alert");
 D(0x4c2bf0,1280);D(0x4c2bec,720);record(obj);Marshal.Copy(blank,0,pixels,blank.Length);draw(pixels,1280,1);Marshal.Copy(pixels,data,0,data.Length);Check(data[(614+90)*1280+10+90]!=0,"enhanced minimap marker");for(int y=0;y<720;y++)for(int x=0;x<1280;x++)if(data[y*1280+x]!=0)Check(x>=10&&x<106&&y>=614&&y<710,"marker confined to minimap");
 var prepare=Fn<Reset>(dll,"CmdPauseTestAttackCameraPrepare");var position=Fn<Position>(dll,"CmdPauseTestAttackCameraPosition");reset();prepare();W(0x50451c+4,80);W(0x50451c+6,80);record(obj);age(3001);Check(input(0x100,71,0)==1,"wide rebound camera action");position(coords);Check(Marshal.ReadInt32(coords)==1292&&Marshal.ReadInt32(coords,4)==1636,"enhanced camera centres on latest attack after pulse expires");
 reset();W(0x50451c+4,0);W(0x50451c+6,191);record(obj);Marshal.Copy(blank,0,pixels,blank.Length);draw(pixels,1280,1);Marshal.Copy(pixels,data,0,data.Length);for(int y=0;y<720;y++)for(int x=0;x<1280;x++)if(data[y*1280+x]!=0)Check(x>=10&&x<106&&y>=614&&y<710,"edge pulse clipped safely");
 Marshal.FreeHGlobal(coords);Marshal.FreeHGlobal(pixels);Console.WriteLine("PASS "+checks+" attack alert, expiry, camera, remapping and clipping checks.");return 0;
 }
}
