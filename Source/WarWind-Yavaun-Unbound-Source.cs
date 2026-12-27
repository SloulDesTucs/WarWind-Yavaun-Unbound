using System;
using System.Drawing;

using System.IO;

using System.Linq;

using System.Collections.Generic;

using Microsoft.Win32;

using System.Text;

using System.Diagnostics;

using System.Security.Cryptography;

using System.Runtime.InteropServices;

using System.Windows.Forms;



[assembly: System.Reflection.AssemblyTitle("War Wind: Yavaun Unbound")]

[assembly: System.Reflection.AssemblyProduct("War Wind: Yavaun Unbound")]



internal static class Launcher {

 const string ExpectedHash="d0c051f219e0b5bb8bb351d306ecaed62690e4a17d214d63f04b41c9ad5c7795";

 static readonly byte[] Payload=Convert.FromBase64String("AAAAAD0AAQAAD4U8AAAAg/ogD4UzAAAA6OPAAACQkA+FJgAAAIA92kBUAAAPhRkAAAD3wwAAAEAPhQcAAACANQAAZQABuAEAAADDUVZXVYnH6Qj93P+APQAAZQAAD4QSAAAA6JjAAACQkA+FBQAAAOkzqNz/gz3sZksAAenKpdz/gD0AAGUAAA+EBQAAAOmXqNz/oTAlVADpPajc/4A9AABlAAAPhQUAAADoMZrd/8OAPQAAZQAAD4QKAAAA6P6j3P/pRrzc/4A9ZiZLAADpBbzc/8YFAABlAABTUVJWV+mh8tz/gD0AAGUAAA+EmAAAAGAPtz3QJksAhf8PhIYAAABr93yBxqBEUAAPt25ND7ZGAYP4AQ+CZQAAAIP4CA+HXAAAAIP4AQ+ENAAAAIP4BA+EKwAAAIP4BQ+Ewd4AAIP4Bw+FDwAAAIN+CgAPhC4AAADpCgAAAPZGECAPhR8AAACJ8on7McnoyI/d/w+2RgGD+AMPhwcAAACJ8OhAE93/ie/pcv///2HDU1FSVldV6RqU3f8=");

 // Preserve EAX and return ZF=1 only for campaign or an offline scenario.
 // Called by both the pause-key and paused-frame guards; network games remain excluded.
 // Apply the native mine-visibility gates while simulation is paused.
 static readonly byte[] GatherSearchCode=Convert.FromBase64String("YOgdAgAAhcAPhWgBAADo7dz//w+FXQEAAIPsKInli304hf8PhEEBAACB/wAIAAAPgzUBAABr33yBw6BEUACAewECD4UiAQAAoCw0SwCEwA+EFQEAADhDGA+FDAEAAA+2A4P4DXQTg/gXdA6D+CF0CYP4Kw+F8QAAAGb3QxAgAA+F5QAAAA+3QwI9/wAAAA+D1gAAAGvAeAWgp04AZoN4EAAPhMMAAABmg3gWAA+FuAAAAGaDeBgAD4WtAAAAiV0AiUUED7ZQFIPiB4lVHItFQIP4AXQJg/gCD4WMAAAAiUUQD79DBA+/UwY9wAAAAHN6gfrAAAAAc3KJRQiJVQwx/4n+996LRQgB8ItVDCn66GkAAACFwHVXi0UIAfCLVQwB+uhWAAAAhcB1REY5/n7Vif733kY5/n0pi0UIKfiLVQwB8ug1AAAAhcB1I4tFCAH4i1UMAfLoIgAAAIXAdRBG69NHgf/AAAAAfJYxwOsFuAEAAACDxCiJRCQcYcNgPcAAAAAPg5EAAACB+sAAAAAPg4UAAACJRRSJVRiDfRABdQfop2jc/+sF6Fxp3P+FwHRpi0UIi1UMi10Ui00Y6Msz4v+FwHRU/3UY/3UUi0U4i1Uci00QjVkG6Gh63P+FwHQ5i10ED7ZDFYtNEIPBBjnIdAeDwWg5yHUhi10Ei0UUZolDDItFGGaJQw6LRRyIQ1jHRCQcAQAAAGHDx0QkHAAAAABhw1ZXVYPsXOkcfdz/");

 static readonly byte[] PausedSpellsCode=Convert.FromBase64String("gD0AAGUAAHQEOcDrB4C47WNLAADpxnDf/5CQkJCQkJCQkJCQkJCQkJCQkJCQkJCQkJCQkJCQkJCQkJCQkJCQkJCQkJCQkJCQkJCQkJCQkJCQkJCQkJCQkJCQkJCQkJCQkJCQkJCQkJCQkJCQkJCQkJCQkJCQkJCQkJCQkJCQkJCQkJCQkJCQkJCQkJCQkJCQkJCQkJCQkJCQkJCQkJCQkJCQkJCQkJCQkJCQkJCQkJCQkJCQkJCQkJCQkJCQkJCQkJCQkJCQkJCQkJCQkJCQkJCQkJCQkJCQkJCQkJCQkJCQkJCQkJCQkJCQkJCQkJCQkJCQkJCQkJCQkJCQkJCQkIA9AABlAAB1CYXAdAXp8XHf/+kkc9//");

 static readonly byte[] MineVisibilityCode=Convert.FromBase64String("YIA+AHU/oCw0SwA6Rhh0NYB+CAB1Lw+/RgaZKdDR+A+3yA+/RgSZKdDR+A+32A+2BSw0SwBImLoFAAAA6FvK3P+FwHQGYekWIf//YekvIf//");

 static readonly byte[] PauseEligibilityCode=Hex("50a1ec664b0085c0740e83f801750d833d502561000158c331c058c383c80158c3");

 sealed class Patch { public int Rva;public byte[] Before,After;public Patch(int r,string b,string a){Rva=r;Before=Hex(b);After=Hex(a);} }

 static readonly List<Patch> Patches=new List<Patch>{ new Patch(0x26344,"56575583ec5c","e9b780230090"),new Patch(0x551d8,"80b8ed634b0000","e9238f20009090"),new Patch(0x553fb,"85c00f8438010000","e9008e2000909090"),new Patch(0x295a8,"535152565755","e9376b220090"),new Patch(0x1fd58,"5156575589c7","e9a702230090"),new Patch(0x1a644,"833dec664b0001","e90d5a23009090"),new Patch(0x1a8d5,"a130255400","e9a7572300"),new Patch(0x1a50f,"e8ccf50000","e8895b2300"),new Patch(0x1bcd1,"803d66264b0000","e9da4323009090"),new Patch(0x1f380,"5351525657","e94e0d2300") };



 static readonly byte[] KeyHooks=new byte[]{0x9c,0x80,0x3d,0xda,0x40,0x54,0x00,0x00,0x0f,0x85,0x13,0x00,0x00,0x00,0x81,0xfa,0xff,0x00,0x00,0x00,0x0f,0x87,0x07,0x00,0x00,0x00,0x0f,0xb6,0x92,0x00,0x02,0x65,0x00,0x9d,0xff,0x25,0xa4,0x25,0x4b,0x00,0x8b,0x44,0x24,0x04,0x3d,0xff,0x00,0x00,0x00,0x0f,0x87,0x18,0x00,0x00,0x00,0x80,0x3d,0xda,0x40,0x54,0x00,0x00,0x0f,0x85,0x0b,0x00,0x00,0x00,0x0f,0xb6,0x80,0x00,0x03,0x65,0x00,0x89,0x44,0x24,0x04,0xff,0x25,0xd0,0x03,0x62,0x00};

 static readonly int[] KeyPollSites=new int[]{0x1fd62,0x1fd76,0x1fd8a,0x1fd9e,0x6c079,0x6c08d,0x6c0a1,0x6c0b5,0x713f5,0x71409,0x7141d,0x71431};

 static byte[] CallHook(int site,int destination,int count){byte[] b=new byte[count];b[0]=0xe8;Buffer.BlockCopy(BitConverter.GetBytes(destination-(0x400000+site+5)),0,b,1,4);for(int i=5;i<count;i++)b[i]=0x90;return b;}

 static void ConfigureHotkeys(byte[] map){

  Patches.Add(new Patch(0x152a1,"ff15a4254b00",BitConverter.ToString(CallHook(0x152a1,0x650400,6)).Replace("-","")));

  foreach(int site in KeyPollSites)Patches.Add(new Patch(site,"2eff15d0036200",BitConverter.ToString(CallHook(site,0x650428,7)).Replace("-","")));

 }

 static byte[] Hex(string s){return Enumerable.Range(0,s.Length/2).Select(i=>Convert.ToByte(s.Substring(i*2,2),16)).ToArray();}

 [StructLayout(LayoutKind.Sequential,CharSet=CharSet.Unicode)] struct StartupInfo {public int cb;public string reserved,desktop,title;public int x,y,cx,cy,xChars,yChars,fill,flags;public short show,reserved2;public IntPtr reservedPointer,stdIn,stdOut,stdErr;}

 [StructLayout(LayoutKind.Sequential)] struct ProcessInfo {public IntPtr process,thread;public uint processId,threadId;}

 [StructLayout(LayoutKind.Sequential)] struct BasicInfo {public IntPtr reserved,peb,r2,r3,pid,r4;}

 [DllImport("kernel32.dll",CharSet=CharSet.Unicode,SetLastError=true)] static extern bool CreateProcess(string app,StringBuilder cmd,IntPtr pa,IntPtr ta,bool inherit,uint flags,IntPtr env,string cwd,ref StartupInfo si,out ProcessInfo pi);

 [DllImport("kernel32.dll",SetLastError=true)] static extern bool ReadProcessMemory(IntPtr p,IntPtr address,byte[] b,int n,out IntPtr read);

 [DllImport("kernel32.dll",SetLastError=true)] static extern bool WriteProcessMemory(IntPtr p,IntPtr address,byte[] b,int n,out IntPtr wrote);

 [DllImport("kernel32.dll",SetLastError=true)] static extern IntPtr VirtualAllocEx(IntPtr p,IntPtr address,UIntPtr size,uint type,uint protect);

 [DllImport("kernel32.dll",SetLastError=true)] static extern bool VirtualProtectEx(IntPtr p,IntPtr address,UIntPtr n,uint protect,out uint old);

 [DllImport("kernel32.dll",SetLastError=true)] static extern bool FlushInstructionCache(IntPtr p,IntPtr a,UIntPtr n);

 [DllImport("kernel32.dll",SetLastError=true)] static extern uint ResumeThread(IntPtr thread);

 [DllImport("kernel32.dll")] static extern bool TerminateProcess(IntPtr p,uint code);

 [DllImport("kernel32.dll")] static extern bool CloseHandle(IntPtr h);

 [DllImport("ntdll.dll")] static extern int NtQueryInformationProcess(IntPtr p,int kind,ref BasicInfo info,int size,out int length);

 static Exception Error(string what){return new Exception(what+" (Windows error "+Marshal.GetLastWin32Error()+").");}

 static byte[] Read(IntPtr p,int a,int n){byte[] b=new byte[n];IntPtr got;if(!ReadProcessMemory(p,new IntPtr(a),b,n,out got)||got.ToInt32()!=n)throw Error("Cannot read the new game process");return b;}

 static void Write(IntPtr p,int a,byte[] b){IntPtr wrote;if(!WriteProcessMemory(p,new IntPtr(a),b,b.Length,out wrote)||wrote.ToInt32()!=b.Length)throw Error("Cannot apply the tactical pause patch");}

 static void Validate(string path){

  using(var h=SHA256.Create())using(var f=File.OpenRead(path)){

   string actual=BitConverter.ToString(h.ComputeHash(f)).Replace("-","").ToLowerInvariant();

   if(actual!=ExpectedHash)throw new Exception("This version of WW.EXE is not supported. The launcher requires the Steam or GOG executable tested with tactical pause v2. Your game files have not been changed.");

  }

 }

 static string Locate(string[] args){

  if(args.Length>0 && !args[0].StartsWith("--"))return Path.GetFullPath(args[0]);

  string adjacent=Path.Combine(AppDomain.CurrentDomain.BaseDirectory,"WW.EXE");

  if(File.Exists(adjacent))return adjacent;

  var choices=new List<string>();

  foreach(RegistryView view in new[]{RegistryView.Registry32,RegistryView.Registry64}){

   foreach(RegistryHive hive in new[]{RegistryHive.LocalMachine,RegistryHive.CurrentUser}){

    try{using(var root=RegistryKey.OpenBaseKey(hive,view))using(var key=root.OpenSubKey(@"SOFTWARE\GOG.com\Games\1455545518")){

     if(key!=null){string folder=key.GetValue("path") as string;if(!String.IsNullOrEmpty(folder))choices.Add(Path.Combine(folder,"WW.EXE"));}

    }}catch(System.Security.SecurityException){}catch(UnauthorizedAccessException){}

   }

  }

  choices.Add(@"C:\Program Files\GOG Galaxy\Games\War Wind\WW.EXE");

  choices.Add(@"C:\GOG Games\War Wind\WW.EXE");

  choices.Add(@"C:\Program Files (x86)\Steam\steamapps\common\War Wind\WW.EXE");

  var found=choices.Where(File.Exists).Distinct(StringComparer.OrdinalIgnoreCase).ToList();

  if(found.Count==1)return found[0];

  using(var d=new OpenFileDialog()){

   d.Title=found.Count>1?"Choose which War Wind installation to play (Steam or GOG)":"Select War Wind's original WW.EXE (Steam or GOG)";

   d.Filter="War Wind (WW.EXE)|WW.EXE";

   if(found.Count>0){d.InitialDirectory=Path.GetDirectoryName(found[0]);d.FileName=found[0];}

   if(d.ShowDialog()!=DialogResult.OK)return null;return d.FileName;

  }

 }

 [StructLayout(LayoutKind.Sequential)] struct ScreenRect {public int Left,Top,Right,Bottom;}

 [StructLayout(LayoutKind.Sequential)] struct ScreenPoint {public int X,Y;}

 [DllImport("user32.dll")] static extern bool GetClientRect(IntPtr window,out ScreenRect rect);

 [DllImport("user32.dll")] static extern bool ClientToScreen(IntPtr window,ref ScreenPoint point);

 [DllImport("user32.dll")] static extern IntPtr GetForegroundWindow();

 [DllImport("user32.dll",SetLastError=true)] static extern bool SetWindowPos(IntPtr window,IntPtr insertAfter,int x,int y,int width,int height,uint flags);

 [DllImport("user32.dll")] static extern uint GetWindowThreadProcessId(IntPtr window,out uint process);

 // Native scenario dialogs use Windows coordinates, independently of the game picture.

 [DllImport("user32.dll")] static extern bool EnumWindows(EnumWindowCallback callback,IntPtr state);

 delegate bool EnumWindowCallback(IntPtr window,IntPtr state);

 [DllImport("user32.dll",CharSet=CharSet.Unicode)] static extern int GetWindowText(IntPtr window,StringBuilder text,int count);

 [DllImport("user32.dll")] static extern bool IsWindowVisible(IntPtr window);

 [DllImport("user32.dll")] static extern bool GetWindowRect(IntPtr window,out ScreenRect rect);

 [DllImport("user32.dll")] static extern bool IsIconic(IntPtr window);

 delegate void WindowEventCallback(IntPtr hook,uint type,IntPtr window,int objectId,int childId,uint thread,uint time);

 [DllImport("user32.dll")] static extern IntPtr SetWinEventHook(uint first,uint last,IntPtr module,WindowEventCallback callback,uint process,uint thread,uint flags);

 [DllImport("user32.dll")] static extern bool UnhookWinEvent(IntPtr hook);

 sealed class ScenarioDialogs:IDisposable {

  readonly uint processId;readonly HashSet<IntPtr> centered=new HashSet<IntPtr>();

  readonly WindowEventCallback shown;readonly IntPtr hook;IntPtr gameWindow;

  public ScenarioDialogs(uint id){processId=id;shown=(h,e,w,obj,child,thread,time)=>{if(obj!=0||child!=0)return;if(e==0x8001||e==0x8003){centered.Remove(w);return;}var title=new StringBuilder(256);GetWindowText(w,title,title.Capacity);if(IsScenarioTitle(title.ToString()))Tick(gameWindow);};hook=SetWinEventHook(0x8001,0x8003,IntPtr.Zero,shown,id,0,0);}

  public void Dispose(){if(hook!=IntPtr.Zero)UnhookWinEvent(hook);}

  static bool IsScenarioTitle(string title){return title=="War Wind Player Setup"||title.EndsWith("Multiplayer and Custom Scenario Wizard",StringComparison.Ordinal);}

  public void Tick(IntPtr gameWindow){

   this.gameWindow=gameWindow;

   var present=new HashSet<IntPtr>();

   EnumWindows((window,state)=>{

    uint owner;GetWindowThreadProcessId(window,out owner);if(owner!=processId||!IsWindowVisible(window))return true;

    var title=new StringBuilder(256);GetWindowText(window,title,title.Capacity);if(!IsScenarioTitle(title.ToString()))return true;

    present.Add(window);if(centered.Contains(window)||IsIconic(window))return true;

    ScreenRect dialog;if(!GetWindowRect(window,out dialog))return true;int width=dialog.Right-dialog.Left,height=dialog.Bottom-dialog.Top;if(width<=0||height<=0)return true;

    var monitor=Screen.FromHandle(gameWindow!=IntPtr.Zero?gameWindow:window);var area=monitor.Bounds;

    ScreenRect client;ScreenPoint origin=new ScreenPoint();

    if(gameWindow!=IntPtr.Zero&&!IsIconic(gameWindow)&&GetClientRect(gameWindow,out client)&&client.Right>client.Left&&client.Bottom>client.Top&&ClientToScreen(gameWindow,ref origin))

     area=new System.Drawing.Rectangle(origin.X,origin.Y,client.Right-client.Left,client.Bottom-client.Top);

    var limits=monitor.WorkingArea;int x=area.Left+(area.Width-width)/2,y=area.Top+(area.Height-height)/2;

    x=Math.Max(limits.Left,Math.Min(x,Math.Max(limits.Left,limits.Right-width)));y=Math.Max(limits.Top,Math.Min(y,Math.Max(limits.Top,limits.Bottom-height)));

    // Preserve focus, size and stacking, and allow the player to move it afterwards.

    if(SetWindowPos(window,IntPtr.Zero,x,y,0,0,0x0001|0x0004|0x0010))centered.Add(window);

    return true;

   },IntPtr.Zero);

   centered.IntersectWith(present);

  }

 }

 sealed class PauseLabel:Form {
  public string DisplayText="PAUSED";
  public System.Drawing.Color TextColour=System.Drawing.Color.FromArgb(176,216,230);

  public PauseLabel(){

   FormBorderStyle=FormBorderStyle.None;ShowInTaskbar=false;TopMost=true;StartPosition=FormStartPosition.Manual;

   BackColor=System.Drawing.Color.Black;TransparencyKey=System.Drawing.Color.Black;ClientSize=new System.Drawing.Size(100,28);

   Font=new System.Drawing.Font("Segoe UI",10,System.Drawing.FontStyle.Regular,System.Drawing.GraphicsUnit.Point);

   SetStyle(ControlStyles.UserPaint|ControlStyles.AllPaintingInWmPaint|ControlStyles.OptimizedDoubleBuffer,true);

  }

  protected override bool ShowWithoutActivation{get{return true;}}

  protected override CreateParams CreateParams{get{var p=base.CreateParams;p.ExStyle|=0x80000|0x20|0x80|0x08000000;return p;}}

  protected override void OnPaint(PaintEventArgs e){base.OnPaint(e);

   using(var brush=new System.Drawing.SolidBrush(TextColour))

   using(var format=new System.Drawing.StringFormat{Alignment=System.Drawing.StringAlignment.Center,LineAlignment=System.Drawing.StringAlignment.Center}){

    e.Graphics.TextRenderingHint=System.Drawing.Text.TextRenderingHint.SingleBitPerPixelGridFit;

    e.Graphics.DrawString(DisplayText,Font,brush,ClientRectangle,format);

   }

  }

 }

 // The pause flag can remain set after leaving a mission. Only show its overlay
 // while the mission itself is visible, never on menus, dialogs or end screens.
 static bool PauseIndicatorGameplay(IntPtr process){
  return BitConverter.ToInt32(Read(process,0x4b25a4,4),0)==0x41fd58
   && BitConverter.ToInt32(Read(process,0x4b2648,4),0)==0
   && BitConverter.ToUInt16(Read(process,0x4b26ca,2),0)==0;
 }

 sealed class PauseIndicator:ApplicationContext {

  readonly ScenarioDialogs scenarioDialogs;int scenarioTick;readonly SaveController saves;readonly IntPtr handle;readonly Process game;readonly PauseLabel clock=new PauseLabel{DisplayText="",TextColour=System.Drawing.Color.FromArgb(70,165,255)};bool clockOn=true;int clockSettingsTick;readonly PauseLabel label=new PauseLabel();readonly System.Windows.Forms.Timer timer=new System.Windows.Forms.Timer();

  public PauseIndicator(IntPtr processHandle,uint processId,string folder){handle=processHandle;game=Process.GetProcessById((int)processId);scenarioDialogs=new ScenarioDialogs(processId);saves=new SaveController(handle,game,folder);timer.Interval=50;timer.Tick+=(s,e)=>RefreshIndicator();timer.Start();}

  bool controlsBusy;
  [DllImport("user32.dll")] static extern bool EnableWindow(IntPtr h,bool enable);
  [DllImport("user32.dll")] static extern bool IsWindowEnabled(IntPtr h);
  [DllImport("user32.dll")] static extern bool SetForegroundWindow(IntPtr h);
  void PollControls(){
   if(controlsBusy)return;byte[] request=new byte[4];IntPtr got;
   if(!ReadProcessMemory(handle,new IntPtr(0x65204c),request,4,out got)||got.ToInt32()!=4||BitConverter.ToInt32(request,0)!=1)return;
   Write(handle,0x65204c,new byte[4]);controlsBusy=true;game.Refresh();IntPtr owner=game.MainWindowHandle;bool enabled=IsWindowEnabled(owner);
   try{
    byte[] forward=new byte[256];if(!ReadProcessMemory(handle,new IntPtr(0x650200),forward,256,out got)||got.ToInt32()!=256)throw Error("Cannot read current hotkeys");
    byte[] current=new byte[256];for(int i=1;i<256;i++)if(forward[i]!=0)current[forward[i]]=(byte)i;CheckMap(current);
    if(enabled)EnableWindow(owner,false);
    using(var editor=new HotkeyEditor(current,null,true)){
     editor.LiveApply=()=>{
      byte[] oldForward=new byte[256],oldPoll=new byte[256],revision=new byte[4];
      if(!ReadProcessMemory(handle,new IntPtr(0x650200),oldForward,256,out got)||got.ToInt32()!=256 || !ReadProcessMemory(handle,new IntPtr(0x650300),oldPoll,256,out got)||got.ToInt32()!=256 || !ReadProcessMemory(handle,new IntPtr(0x652050),revision,4,out got)||got.ToInt32()!=4)throw Error("Cannot read current controls");
      try{Write(handle,0x650200,ForwardMap(editor.Map));Write(handle,0x650300,PollMap(editor.Map));Write(handle,0x652050,BitConverter.GetBytes(BitConverter.ToInt32(revision,0)+1));}
      catch{Write(handle,0x650200,oldForward);Write(handle,0x650300,oldPoll);throw;}
     };
     editor.ShowDialog(new GameWindowOwner(owner));
    }
   }catch(Exception ex){MessageBox.Show(ex.Message,"Cannot edit controls",MessageBoxButtons.OK,MessageBoxIcon.Error);}
   finally{if(enabled)EnableWindow(owner,true);SetForegroundWindow(owner);controlsBusy=false;}
  }

  void RefreshIndicator(){

   try{

    if(game.HasExited){ExitThread();return;}

    if(++scenarioTick>=5){scenarioTick=0;byte[] gameWindowBytes=new byte[4];IntPtr count;if(ReadProcessMemory(handle,new IntPtr(0x4c2c20),gameWindowBytes,4,out count)&&count.ToInt32()==4)scenarioDialogs.Tick(new IntPtr(BitConverter.ToInt32(gameWindowBytes,0)));}

    if(saves!=null)saves.Tick();
    PollControls();

    uint foreground;GetWindowThreadProcessId(GetForegroundWindow(),out foreground);

    byte[] paused=new byte[1];IntPtr got;

    if(foreground!=(uint)game.Id||!PauseIndicatorGameplay(handle)){label.Hide();clock.Hide();return;}
    bool showPause=ReadProcessMemory(handle,new IntPtr(0x650000),paused,1,out got)&&got.ToInt32()==1&&paused[0]!=0;
    if(clockSettingsTick--<=0){clockSettingsTick=4;clockOn=GetPrivateProfileInt("UI","Clock",1,GraphicsSettingsPath)!=0;Write(handle,0x65205c,BitConverter.GetBytes(ReadPreciseStats()?1:0));}
    if(!showPause)label.Hide();if(!clockOn)clock.Hide();

    game.Refresh();IntPtr window=game.MainWindowHandle;ScreenRect rect;ScreenPoint point=new ScreenPoint();

    if(window==IntPtr.Zero||!GetClientRect(window,out rect)||!ClientToScreen(window,ref point)||rect.Right<=rect.Left||rect.Bottom<=rect.Top){label.Hide();clock.Hide();return;}

    // Anchor to the upper-right play area, before the sidebar (640x480 reference).

    int clientWidth=rect.Right-rect.Left,clientHeight=rect.Bottom-rect.Top;

    byte[] wide=Read(handle,0x65c000,4);bool isWide=BitConverter.ToInt32(wide,0)==0x57494445;

    var overlayOrigin=new System.Drawing.Point(point.X+Math.Max(0,Math.Min(clientWidth-label.Width,(isWide?clientWidth*1230/1280:clientWidth*468/640)-label.Width/2)),point.Y+Math.Max(0,(isWide?clientHeight*28/720:clientHeight*28/480)-label.Height/2));
    // Apply only final positions. Moving a visible pause label through the clock
    // position first produces a flash on every timer tick under DirectDraw.
    var pausePosition=new System.Drawing.Point(overlayOrigin.X,overlayOrigin.Y+(clockOn?clock.Height:0));
    if(label.Location!=pausePosition)label.Location=pausePosition;

    if(clockOn){
     if(clock.Location!=overlayOrigin)clock.Location=overlayOrigin;
     string localTime=DateTime.Now.ToString("HH:mm");if(clock.DisplayText!=localTime){clock.DisplayText=localTime;clock.Invalidate();}
     if(!clock.Visible)clock.Show();
     SetWindowPos(clock.Handle,new IntPtr(-1),0,0,0,0,0x0013|0x0040);
    }
    if(showPause&&!label.Visible){label.Show();label.Invalidate();label.Update();}

    // DirectDraw can place its restored window above an already-visible topmost

    // overlay. Reassert stacking without activating either window or changing pause.

    if(showPause)SetWindowPos(label.Handle,new IntPtr(-1),0,0,0,0,0x0013|0x0040);

   }catch(InvalidOperationException){ExitThread();}catch(System.ComponentModel.Win32Exception){label.Hide();clock.Hide();}

  }

  protected override void ExitThreadCore(){timer.Stop();label.Close();clock.Close();base.ExitThreadCore();}

  protected override void Dispose(bool disposing){if(disposing){scenarioDialogs.Dispose();saves.Dispose();timer.Dispose();label.Dispose();clock.Dispose();game.Dispose();}base.Dispose(disposing);}

 }



 // WARSAV uses a version header followed by size/count/data blocks. The saved
 // game-mode field is block 24; never infer it from a possibly incorrect suffix.
 sealed class SaveInfo {public int Kind=-1,Clan;public string Category="Invalid";public byte[] PlayerName;}
 static SaveInfo InspectSave(string path){
  var info=new SaveInfo();try{using(var stream=File.Open(path,FileMode.Open,FileAccess.Read,FileShare.Read))using(var reader=new BinaryReader(stream)){
   if(stream.Length<10||stream.Length>64*1024*1024||Encoding.ASCII.GetString(reader.ReadBytes(6))!="WARSAV"||reader.ReadInt32()!=1)return info;
   int[] sizes={1,1,2,2,124,120,7,40,4,4,9,4,4,257,2,2,4,1,1,1,1,1,1,4,4};
   int[] counts={8,8,9216,36864,2048,255,200,100,1,1,750,1,1,12,1,1,1,1,1,1,1,1,1,1,1};
   int block=0,kind=-1,clan=0;string category=null;long names=0;
   while(stream.Position<stream.Length){if(stream.Length-stream.Position<8||block>=100000)return info;uint size=reader.ReadUInt32(),count=reader.ReadUInt32();
    if(block>=25&&(size==0x474f5743u||size==0x534c5743u)){
     int words=size==0x474f5743u?(count==1?5:0):count==1?10:count==2?11:count==3?12:count==4?25:count==5?291:count==6?300:0;
     if(words==0||stream.Length-stream.Position!=(words-2)*4)return info;uint sum=unchecked((2166136261u^size)*16777619u);sum=unchecked((sum^count)*16777619u);uint convoyMode=2;for(int i=2;i<words-1;i++){uint value=reader.ReadUInt32();if(i==24)convoyMode=value;sum=unchecked((sum^value)*16777619u);}if(reader.ReadUInt32()!=sum)return info;category=size==0x474f5743u?"Skirmish":count>=5&&convoyMode==1?"Convoy":"Last Stand";break;
    }
    if(block>=25&&size==1&&count==20){if(stream.Length-stream.Position<20)return info;uint magic=reader.ReadUInt32(),version=reader.ReadUInt32(),low=reader.ReadUInt32(),high=reader.ReadUInt32(),check=reader.ReadUInt32();uint sum=2166136261u;foreach(uint value in new[]{magic,version,low,high})sum=unchecked((sum^value)*16777619u);if(magic!=0x434f5743u||version!=1||check!=sum)return info;int mask=0;for(int i=0;i<8;i++){int colour=(int)(((i<4?low:high)>>((i%4)*8))&255);if(colour>7||(mask&(1<<colour))!=0)return info;mask|=1<<colour;}block++;continue;}
    ulong length=(ulong)size*count;if(length>(ulong)(stream.Length-stream.Position))return info;
    if(block<25&&(size!=sizes[block]||count!=counts[block]))return info;long start=stream.Position;
    if(block==13)names=start;if(block==21)clan=reader.ReadByte();if(block==24)kind=reader.ReadInt32();stream.Position=start+(long)length;block++;
   }
   if(block<25||(kind!=0&&kind!=1)||clan<1||clan>8)return info;
   stream.Position=names+(clan-1)*257;byte[] name=reader.ReadBytes(31);int zero=Array.IndexOf(name,(byte)0);if(zero>=0)Array.Resize(ref name,zero);
   info.Kind=kind;info.Category=kind==0?"Campaign":category??"Skirmish";info.Clan=clan;info.PlayerName=name;
  }}catch(IOException){}catch(UnauthorizedAccessException){}return info;
 }
 static void PrepareOfflineLoad(IntPtr process,SaveInfo info){
  Write(process,0x650000,new byte[]{0}); // An accepted load starts with a fresh pause state.
  if(info.Kind!=1)return;
  // A scenario opened from the main menu has no wizard/provider state yet.
  // The native loader restores the saved game mode and scenario command buffers.
  Write(process,0x612550,BitConverter.GetBytes(1));Write(process,0x61254c,BitConverter.GetBytes(1));Write(process,0x61255c,BitConverter.GetBytes(0));
  for(int i=0;i<8;i++)Write(process,0x61a15a+i*14,BitConverter.GetBytes(i==info.Clan-1?0:0xfd));
  Write(process,0x612564,new byte[]{1});Write(process,0x612565,BitConverter.GetBytes(0));byte[] name=new byte[56];if(info.PlayerName!=null)Buffer.BlockCopy(info.PlayerName,0,name,0,Math.Min(info.PlayerName.Length,31));Write(process,0x612569,name);
 }
 sealed class SaveEntry {public string Path;public bool Folder;public string Display;public SaveEntry(string p,bool d,string name){Path=p;Folder=d;Display=name;}}

 static class DeletedSaves {
  internal static bool IsSave(string path){string ext=Path.GetExtension(path);return ext.Equals(".sav",StringComparison.OrdinalIgnoreCase)||ext.Equals(".nsv",StringComparison.OrdinalIgnoreCase);}
  static string Marker(string path){
   string full=Path.GetFullPath(path);full=new string(full.Select(c=>c>='A'&&c<='Z'?(char)(c+32):c).ToArray());
   byte[] prefix=Encoding.Unicode.GetBytes(full+"\0");string digest;
   using(var sha=SHA256.Create()){
    using(var sink=new CryptoStream(Stream.Null,sha,CryptoStreamMode.Write)){
     sink.Write(prefix,0,prefix.Length);using(var file=new FileStream(path,FileMode.Open,FileAccess.Read,FileShare.Read))file.CopyTo(sink);sink.FlushFinalBlock();
     digest=BitConverter.ToString(sha.Hash).Replace("-","").ToLowerInvariant();
    }
   }
   string folder=Path.Combine(Environment.GetEnvironmentVariable("LOCALAPPDATA"),"WarWind-CmdPause","DeletedSaves");Directory.CreateDirectory(folder);
   return Path.Combine(folder,digest+".deleted");
  }
  internal static string Remember(string path,out bool created){
   string marker=Marker(path);created=false;
   if(File.Exists(marker)){if((File.GetAttributes(marker)&FileAttributes.ReparsePoint)!=0)throw new IOException("Invalid deletion record.");return marker;}
   FileStream record;
   try{record=new FileStream(marker,FileMode.CreateNew,FileAccess.Write,FileShare.None);}
   catch(IOException){if(File.Exists(marker)&&(File.GetAttributes(marker)&FileAttributes.ReparsePoint)==0)return marker;throw;}
   try{using(record){record.Flush(true);}created=true;return marker;}
   catch{File.Delete(marker);throw;}
  }
  internal static bool Restored(string path){
   try{
    for(string current=Path.GetFullPath(path);current!=null;current=Path.GetDirectoryName(current)){if((File.GetAttributes(current)&FileAttributes.ReparsePoint)!=0)return false;}
    string marker=Marker(path);if(!File.Exists(marker)||(File.GetAttributes(marker)&FileAttributes.ReparsePoint)!=0)return false;
    try{File.Delete(path);}catch(IOException){}catch(UnauthorizedAccessException){}return true;
   }catch(IOException){return false;}catch(UnauthorizedAccessException){return false;}
  }
 }
 sealed class SaveSession {

  public string TypeFilter="All saves";public readonly bool Saving;public readonly bool Scenario;public string Folder,Name="",Notice="";public bool Editing,Overwrite,Finished;public string SelectedPath;public int Selection;


  public bool Creating,Deleting;public string FolderName="";
  sealed class DeleteItem {public string Path;public bool Directory;public DeleteItem(string path,bool directory){Path=path;Directory=directory;}}
  List<DeleteItem> deletePlan;string deletePath;bool deleteFolder;
  static string NormalPath(string path){return System.IO.Path.GetFullPath(path).TrimEnd(System.IO.Path.DirectorySeparatorChar);}
  static void PlainPath(string path){
   for(string current=System.IO.Path.GetFullPath(path);current!=null;){
    if((File.GetAttributes(current)&FileAttributes.ReparsePoint)!=0)throw new IOException("Linked folders cannot be changed here.");
    var parent=Directory.GetParent(current);current=parent==null?null:parent.FullName;
   }
  }
  static bool ValidFolderName(string name){
   if(name.Length==0||name.Length>32||name!=name.Trim()||name.EndsWith(".")||name.IndexOfAny(System.IO.Path.GetInvalidFileNameChars())>=0)return false;
   string stem=name.Split('.')[0].ToUpperInvariant();
   return !new[]{"CON","PRN","AUX","NUL","COM1","COM2","COM3","COM4","COM5","COM6","COM7","COM8","COM9","LPT1","LPT2","LPT3","LPT4","LPT5","LPT6","LPT7","LPT8","LPT9"}.Contains(stem);
  }
  string ChildPath(string path){
   string full=System.IO.Path.GetFullPath(path),parent=System.IO.Path.GetDirectoryName(full);
   if(parent==null||!String.Equals(NormalPath(parent),NormalPath(Folder),StringComparison.OrdinalIgnoreCase))throw new IOException("The parent folder cannot be deleted.");
   PlainPath(full);return full;
  }
  static void ScanDelete(string path,List<DeleteItem> plan){
   PlainPath(path);bool dir=(File.GetAttributes(path)&FileAttributes.Directory)!=0;
   if(dir)foreach(string child in Directory.GetFileSystemEntries(path).OrderBy(x=>x,StringComparer.OrdinalIgnoreCase))ScanDelete(child,plan);
   plan.Add(new DeleteItem(path,dir));
  }
  public void StartCreate(){Creating=true;Deleting=false;Overwrite=false;FolderName="";Notice="Type a folder name. Enter: create. Esc: cancel.";}
  public void AskDelete(){
   if(Creating||Deleting||Entries.Count==0||Selection<0||Selection>=Entries.Count)return;
   try{var entry=Entries[Selection];deletePath=ChildPath(entry.Path);deleteFolder=entry.Folder;deletePlan=new List<DeleteItem>();ScanDelete(deletePath,deletePlan);
    Deleting=true;Overwrite=false;Notice=deleteFolder?"All contents: "+deletePlan.Count(x=>!x.Directory)+" file(s). Cannot undo.":"This cannot be undone.";
   }catch(IOException ex){Notice=ex.Message;}catch(UnauthorizedAccessException){Notice="Cannot access this item.";}
  }
  void CancelFolderAction(){Creating=Deleting=false;deletePlan=null;Notice="";}
  void FolderAction(){
   try{
    if(Creating){
     if(!ValidFolderName(FolderName)){Notice="Enter a valid folder name (maximum 32 characters).";return;}
     PlainPath(Folder);string full=System.IO.Path.Combine(Folder,FolderName);
     if(File.Exists(full)||Directory.Exists(full)){Notice="An item with that name already exists.";return;}
     Directory.CreateDirectory(full);CancelFolderAction();Navigate(Folder);Select(Entries.FindIndex(e=>String.Equals(e.Path,full,StringComparison.OrdinalIgnoreCase)));return;
    }
    if(Deleting){
     string full=ChildPath(deletePath);var current=new List<DeleteItem>();ScanDelete(full,current);
     if(current.Count!=deletePlan.Count||current.Where((item,i)=>item.Path!=deletePlan[i].Path||item.Directory!=deletePlan[i].Directory).Any()){CancelFolderAction();Notice="Contents changed. Select the item and try again.";return;}
     foreach(var item in current){
      PlainPath(item.Path);if(item.Directory){Directory.Delete(item.Path,false);continue;}
      string marker=null;bool created=false;if(DeletedSaves.IsSave(item.Path))marker=DeletedSaves.Remember(item.Path,out created);
      try{File.Delete(item.Path);}catch{if(created)File.Delete(marker);throw;}
     }
     int previous=Selection;CancelFolderAction();Navigate(Folder);Select(previous);
    }
   }catch(IOException ex){Notice="Cannot complete action: "+ex.Message;}catch(UnauthorizedAccessException){Notice="Access denied. Some contents may remain.";}
  }
  public void Click(int x,int y,bool twice){
   if(Creating||Deleting)return;
   if(y>=315&&y<340&&Saving){Editing=true;return;}
   if(y>=140&&y<300){int index=(Selection/8)*8+(y-140)/20;if(index<Entries.Count){Select(index);Editing=false;if(twice)Accept();}}
  }

  public readonly List<SaveEntry> Entries=new List<SaveEntry>();

  public SaveSession(bool saving,string folder):this(saving,folder,false){}
  public SaveSession(bool saving,string folder,bool scenario){Saving=saving;Scenario=scenario;Editing=saving;Navigate(folder);}

  public void Navigate(string folder){

   var dirs=Directory.GetDirectories(folder).OrderBy(p=>p,StringComparer.OrdinalIgnoreCase).ToArray();

   var files=Directory.GetFiles(folder).Where(p=>(String.Equals(System.IO.Path.GetExtension(p),".sav",StringComparison.OrdinalIgnoreCase)||String.Equals(System.IO.Path.GetExtension(p),".nsv",StringComparison.OrdinalIgnoreCase))).OrderBy(p=>p,StringComparer.OrdinalIgnoreCase).ToArray();

   Entries.Clear();var parent=Directory.GetParent(folder);if(parent!=null)Entries.Add(new SaveEntry(parent.FullName,true,"[..]"));

   Entries.AddRange(dirs.Select(p=>new SaveEntry(p,true,"["+System.IO.Path.GetFileName(p)+"]")));foreach(string file in files){if(DeletedSaves.Restored(file))continue;var info=InspectSave(file);if(Saving&&info.Kind>=0&&info.Kind!=(Scenario?1:0))continue;if(!Saving&&TypeFilter!="All saves"&&info.Category!=TypeFilter)continue;string label=info.Category;Entries.Add(new SaveEntry(file,false,"["+label+"] "+System.IO.Path.GetFileName(file)));}Folder=folder;Selection=0;Overwrite=false;Notice="";

  }

  public void Key(int key){
   if(Creating||Deleting){if(key==27)CancelFolderAction();else if(key==13)FolderAction();else if(Creating&&key==8&&FolderName.Length>0)FolderName=FolderName.Substring(0,FolderName.Length-1);return;}
   if(key==112||key==113){StartCreate();return;}if(key==46){AskDelete();return;}


   if(key==27){if(Overwrite){Overwrite=false;Notice="";}else Finished=true;return;}

   if(key==9){if(Saving){Editing=!Editing;if(!Editing&&Selection<0)Selection=0;}return;}

   if(key==8){if(Saving&&Editing){if(Name.Length>0)Name=Name.Substring(0,Name.Length-1);Overwrite=false;}else{var parent=Directory.GetParent(Folder);if(parent!=null)Navigate(parent.FullName);}return;}

   if(key==13){Accept();return;}

   int delta=key==38?-1:key==40?1:key==33?-8:key==34?8:0;

   if(delta!=0){Select(Selection+delta);return;}if(key==36)Select(0);if(key==35)Select(Entries.Count-1);

  }

  public void Select(int index){if(Creating||Deleting)return;Selection=Math.Max(0,Math.Min(Math.Max(0,Entries.Count-1),index));Overwrite=false;Notice="";if(Saving&&Entries.Count>0&&!Entries[Selection].Folder)Name=System.IO.Path.GetFileNameWithoutExtension(Entries[Selection].Path);}

  public void Character(int code){if(Deleting)return;if(Creating){if(code>=32&&code<=126&&FolderName.Length<32&&!System.IO.Path.GetInvalidFileNameChars().Contains((char)code))FolderName+=(char)code;return;}if(!Saving||!Editing||code<32||code>126||Name.Length>=60)return;if(System.IO.Path.GetInvalidFileNameChars().Contains((char)code))return;if(Entries.Count>0&&Selection>=0&&Selection<Entries.Count&&Entries[Selection].Folder)Selection=-1;Name+=(char)code;Overwrite=false;Notice="";}

  public void Accept(){
   if(Creating||Deleting){FolderAction();return;}

   // A selected folder opens with Enter in either screen, including while the
   // save-name field is active. Typing a save name clears that folder selection.
   if(Entries.Count>0&&Selection>=0&&Selection<Entries.Count&&Entries[Selection].Folder){Navigate(Entries[Selection].Path);return;}

   if(!Saving||!Editing){if(Entries.Count==0){Notice="No saves in this folder.";return;}var selected=Entries[Selection];if(selected.Folder){Navigate(selected.Path);return;}if(!Saving){if(InspectSave(selected.Path).Kind<0){Notice="This is not a supported War Wind save.";return;}SelectedPath=selected.Path;Finished=true;return;}Name=System.IO.Path.GetFileNameWithoutExtension(selected.Path);Editing=true;}

   string name=Name.Trim();if(name.Length==0||name=="."||name==".."||name.EndsWith(".")||name.EndsWith(" ")||name.IndexOfAny(System.IO.Path.GetInvalidFileNameChars())>=0||System.IO.Path.GetFileName(name)!=name){Notice="Enter a valid save name.";return;}

   string stem=System.IO.Path.GetFileNameWithoutExtension(name).ToUpperInvariant();if(new[]{"CON","PRN","AUX","NUL","COM1","COM2","COM3","COM4","COM5","COM6","COM7","COM8","COM9","LPT1","LPT2","LPT3","LPT4","LPT5","LPT6","LPT7","LPT8","LPT9"}.Contains(stem)){Notice="That filename is reserved by Windows.";return;}

   if(name.EndsWith(".sav",StringComparison.OrdinalIgnoreCase)||name.EndsWith(".nsv",StringComparison.OrdinalIgnoreCase))name=name.Substring(0,name.Length-4);if(name.Length==0){Notice="Enter a valid save name.";return;}name+=Scenario?".NSV":".SAV";

   string full=System.IO.Path.Combine(Folder,name);if(Directory.Exists(full)){Notice="A folder already has that name.";return;}

   if(File.Exists(full)){var old=InspectSave(full);if(old.Kind>=0&&old.Kind!=(Scenario?1:0)){Notice="That name belongs to another save type.";return;}}if(File.Exists(full)&&!Overwrite){Overwrite=true;Notice="Save exists. Enter: overwrite. Esc: go back.";return;}SelectedPath=full;Finished=true;

  }

  public string[] Lines(){var lines=Enumerable.Repeat("",17).ToArray();lines[0]=Saving?"SAVE GAME":"LOAD GAME";lines[1]="Folder: "+Folder;int page=Selection/8;

   for(int i=0;i<8;i++){int index=page*8+i;if(index<Entries.Count)lines[3+i]=(index==Selection?"> ":"  ")+Entries[index].Display;}

   lines[11]="Page "+(page+1)+" / "+Math.Max(1,(Entries.Count+7)/8);

   lines[12]=Saving?"Name: "+Name+(Editing?"_":""):"Press Enter to load a save file.";

   lines[13]="F1: Create Folder    Del: Delete     Esc: Cancel";
   lines[16]=Notice;
   if(Creating){lines[12]="Folder name: "+FolderName+"_";lines[13]="Enter: Create Folder    Esc: Cancel";}
   if(Deleting){lines[13]="Enter: Delete    Esc: Cancel";lines[12]="Delete "+(deleteFolder?"folder ":"save ")+"\""+System.IO.Path.GetFileName(deletePath)+"\"?";}
   return lines;

  }

 }

 sealed class GameWindowOwner:IWin32Window {public IntPtr Handle{get;private set;}public GameWindowOwner(IntPtr handle){Handle=handle;}}
 // Desktop load browser: uses SaveSession for all navigation and file actions.
 sealed class LoadBrowser:Form {
  readonly ComboBox saveType=new ComboBox();readonly SaveSession session;readonly ListBox list=new ListBox();readonly TextBox path=new TextBox(),folderName=new TextBox(),saveName=new TextBox();readonly Label detail=new Label(),notice=new Label(),promptTitle=new Label();readonly Panel prompt=new Panel();readonly Button load,up,create,delete,confirm,promptCancel,cancel;bool syncing;string listedFolder;string[] listedPaths=new string[0];
  static readonly Color Ground=Color.FromArgb(45,39,31),Well=Color.FromArgb(22,21,16),Ink=Color.FromArgb(219,222,173),Muted=Color.FromArgb(158,165,122),Rim=Color.FromArgb(154,151,135);
  static Button ActionButton(string text){var b=new Button{Text=text,FlatStyle=FlatStyle.Flat,BackColor=Ground,ForeColor=Ink,UseVisualStyleBackColor=false,Height=38,Cursor=Cursors.Hand};b.FlatAppearance.BorderColor=Rim;b.FlatAppearance.MouseOverBackColor=Color.FromArgb(65,58,44);return b;}
  static TextBox Field(){return new TextBox{BackColor=Well,ForeColor=Ink,BorderStyle=BorderStyle.FixedSingle};}
#if LOAD_BROWSER_TEST
  protected override bool ShowWithoutActivation{get{return true;}}
#endif
  public LoadBrowser(SaveSession model){session=model;Text=model.Saving?"Save game":"Load game";AutoScaleMode=AutoScaleMode.None;Font=new Font("Segoe UI",16,FontStyle.Regular,GraphicsUnit.Pixel);BackColor=Ground;ForeColor=Ink;Cursor=Cursors.Arrow;FormBorderStyle=FormBorderStyle.None;MaximizeBox=false;MinimizeBox=false;ShowInTaskbar=false;DoubleBuffered=true;KeyPreview=true;
   var screen=Screen.FromPoint(Cursor.Position).WorkingArea;ClientSize=new Size(Math.Min(1440,Math.Max(640,screen.Width-60)),Math.Min(920,Math.Max(480,screen.Height-80)));StartPosition=FormStartPosition.Manual;Location=new Point(screen.Left+(screen.Width-Width)/2,screen.Top+(screen.Height-Height)/2);
   var title=new Label{Text=model.Saving?"Save game":"Load game",ForeColor=Ink,AutoSize=true,Location=new Point(28,26)};Controls.Add(title);var rule=new Panel{BackColor=Rim,Location=new Point(28,60),Size=new Size(ClientSize.Width-56,1),Anchor=AnchorStyles.Top|AnchorStyles.Left|AnchorStyles.Right};Controls.Add(rule);
   var folderLabel=new Label{Text="Folder",AutoSize=true,Location=new Point(28,84)};Controls.Add(folderLabel);path.ReadOnly=true;path.BackColor=Well;path.ForeColor=Ink;path.BorderStyle=BorderStyle.FixedSingle;path.SetBounds(104,80,ClientSize.Width-132,30);path.Anchor=AnchorStyles.Top|AnchorStyles.Left|AnchorStyles.Right;Controls.Add(path);
   up=ActionButton("Up one folder");up.SetBounds(28,126,150,36);create=ActionButton("New folder");create.SetBounds(190,126,140,36);delete=ActionButton("Delete");delete.SetBounds(342,126,110,36);Controls.AddRange(new Control[]{up,create,delete});
   if(!model.Saving){var typeLabel=new Label{Text="Save type",AutoSize=true,Location=new Point(28,184)};saveType.DropDownStyle=ComboBoxStyle.DropDownList;saveType.BackColor=Well;saveType.ForeColor=Ink;saveType.SetBounds(130,180,240,30);saveType.Items.AddRange(new object[]{"All saves","Campaign","Skirmish","Last Stand","Convoy"});saveType.SelectedIndex=0;Controls.AddRange(new Control[]{typeLabel,saveType});saveType.SelectedIndexChanged+=(s,e)=>{if(syncing||saveType.SelectedIndex<0)return;Run(()=>{session.TypeFilter=(string)saveType.SelectedItem;session.Navigate(session.Folder);});};}
   int right=ClientSize.Width-342;int listTop=model.Saving?182:230;list.SetBounds(28,listTop,right-48,ClientSize.Height-(model.Saving?328:330));list.Anchor=AnchorStyles.Top|AnchorStyles.Bottom|AnchorStyles.Left|AnchorStyles.Right;list.BackColor=Well;list.ForeColor=Ink;list.BorderStyle=BorderStyle.FixedSingle;list.DrawMode=DrawMode.OwnerDrawFixed;list.ItemHeight=32;list.IntegralHeight=false;Controls.Add(list);
   var selected=new GroupBox{Text="Selected save",ForeColor=Muted,BackColor=Ground};selected.SetBounds(right,listTop,314,ClientSize.Height-(model.Saving?328:330));selected.Anchor=AnchorStyles.Top|AnchorStyles.Bottom|AnchorStyles.Right;detail.Dock=DockStyle.Fill;detail.Padding=new Padding(18,26,18,18);detail.ForeColor=Ink;selected.Controls.Add(detail);Controls.Add(selected);
   if(model.Saving){var nameLabel=new Label{Text="Save name",AutoSize=true,Location=new Point(28,ClientSize.Height-128),Anchor=AnchorStyles.Bottom|AnchorStyles.Left};saveName.BackColor=Well;saveName.ForeColor=Ink;saveName.BorderStyle=BorderStyle.FixedSingle;saveName.MaxLength=60;saveName.SetBounds(130,ClientSize.Height-132,right-150,30);saveName.Anchor=AnchorStyles.Bottom|AnchorStyles.Left|AnchorStyles.Right;Controls.AddRange(new Control[]{nameLabel,saveName});saveName.TextChanged+=(s,e)=>{if(syncing)return;session.Name=saveName.Text;session.Editing=true;session.Overwrite=false;session.Notice="";if(session.Selection>=0&&session.Selection<session.Entries.Count&&session.Entries[session.Selection].Folder)session.Selection=-1;Sync();};}
   notice.SetBounds(28,ClientSize.Height-82,ClientSize.Width-390,56);notice.Anchor=AnchorStyles.Bottom|AnchorStyles.Left|AnchorStyles.Right;notice.ForeColor=Muted;Controls.Add(notice);load=ActionButton("Load");load.SetBounds(ClientSize.Width-342,ClientSize.Height-66,150,38);load.Anchor=AnchorStyles.Bottom|AnchorStyles.Right;cancel=ActionButton("Cancel");cancel.SetBounds(ClientSize.Width-178,ClientSize.Height-66,150,38);cancel.Anchor=AnchorStyles.Bottom|AnchorStyles.Right;Controls.AddRange(new Control[]{load,cancel});AcceptButton=load;CancelButton=cancel;
   prompt.BackColor=Ground;prompt.BorderStyle=BorderStyle.FixedSingle;prompt.Size=new Size(540,220);prompt.Location=new Point((ClientSize.Width-prompt.Width)/2,(ClientSize.Height-prompt.Height)/2);prompt.Visible=false;promptTitle.SetBounds(22,20,494,64);promptTitle.ForeColor=Ink;folderName.BackColor=Well;folderName.ForeColor=Ink;folderName.BorderStyle=BorderStyle.FixedSingle;folderName.MaxLength=32;folderName.SetBounds(22,90,494,30);confirm=ActionButton("Create");confirm.SetBounds(210,160,145,38);promptCancel=ActionButton("Cancel");promptCancel.SetBounds(370,160,145,38);prompt.Controls.AddRange(new Control[]{promptTitle,folderName,confirm,promptCancel});Controls.Add(prompt);
   list.DrawItem+=(s,e)=>{if(e.Index<0||e.Index>=list.Items.Count)return;bool selectedRow=(e.State&DrawItemState.Selected)!=0;using(var brush=new SolidBrush(selectedRow?Color.FromArgb(80,72,49):Well))e.Graphics.FillRectangle(brush,e.Bounds);var entry=(SaveEntry)list.Items[e.Index];string text=entry.Display=="[..]"?"[..]  Parent folder":entry.Display;TextRenderer.DrawText(e.Graphics,text,Font,new Rectangle(e.Bounds.X+10,e.Bounds.Y,e.Bounds.Width-20,e.Bounds.Height),selectedRow?Ink:Muted,TextFormatFlags.Left|TextFormatFlags.VerticalCenter|TextFormatFlags.EndEllipsis|TextFormatFlags.NoPrefix);if((e.State&DrawItemState.Focus)!=0)e.DrawFocusRectangle();};
   list.SelectedIndexChanged+=(s,e)=>{if(!syncing&&list.SelectedIndex>=0){session.Select(list.SelectedIndex);Sync();}};list.MouseDoubleClick+=(s,e)=>{if(list.IndexFromPoint(e.Location)>=0)ActivateSelection();};load.Click+=(s,e)=>ActivateSelection();cancel.Click+=(s,e)=>{session.SelectedPath=null;session.Finished=true;Close();};up.Click+=(s,e)=>GoUp();create.Click+=(s,e)=>Run(session.StartCreate);delete.Click+=(s,e)=>Run(session.AskDelete);confirm.Click+=(s,e)=>{session.FolderName=folderName.Text;Run(()=>session.Key(13));};promptCancel.Click+=(s,e)=>Run(()=>session.Key(27));folderName.TextChanged+=(s,e)=>{if(!syncing&&session.Creating)session.FolderName=folderName.Text;};FormClosing+=(s,e)=>{if(!session.Finished){session.SelectedPath=null;session.Finished=true;}};Shown+=(s,e)=>{
#if !LOAD_BROWSER_TEST
 Activate();list.Focus();
#endif
 };Sync();
  }
  protected override void OnPaint(PaintEventArgs e){base.OnPaint(e);using(var pen=new Pen(Rim))e.Graphics.DrawRectangle(pen,0,0,ClientSize.Width-1,ClientSize.Height-1);}
  void Run(Action action){try{action();}catch(IOException ex){session.Notice="Cannot access folder: "+ex.Message;}catch(UnauthorizedAccessException){session.Notice="Cannot access this folder.";}Sync();}
  void GoUp(){var parent=Directory.GetParent(session.Folder);if(parent!=null)Run(()=>session.Navigate(parent.FullName));}
  void ActivateSelection(){Run(session.Accept);}
  protected override bool ProcessCmdKey(ref Message msg,Keys key){if(key==Keys.Escape){if(session.Creating||session.Deleting||session.Overwrite)Run(()=>session.Key(27));else{session.SelectedPath=null;session.Finished=true;Close();}return true;}if(key==Keys.F1){if(!session.Creating&&!session.Deleting)Run(session.StartCreate);return true;}if(key==Keys.Delete&&!session.Creating&&!session.Deleting&&!saveName.Focused){Run(session.AskDelete);return true;}if(key==Keys.Back&&!session.Creating&&!session.Deleting&&!saveName.Focused){GoUp();return true;}return base.ProcessCmdKey(ref msg,key);}
  public void Sync(){if(IsDisposed)return;syncing=true;try{bool modal=session.Creating||session.Deleting;var paths=session.Entries.Select(e=>e.Path).ToArray();if(listedFolder!=session.Folder||!listedPaths.SequenceEqual(paths)){list.BeginUpdate();try{list.Items.Clear();list.Items.AddRange(session.Entries.Cast<object>().ToArray());listedPaths=paths;listedFolder=session.Folder;}finally{list.EndUpdate();}}int index=session.Entries.Count==0||(session.Saving&&session.Selection<0)?-1:Math.Max(0,Math.Min(session.Entries.Count-1,session.Selection));if(list.SelectedIndex!=index)list.SelectedIndex=index;if(path.Text!=session.Folder)path.Text=session.Folder;bool opening=index>=0&&session.Entries[index].Folder;load.Text=opening?"Open folder":session.Saving?(session.Overwrite?"Overwrite":"Save"):"Load";load.Enabled=(index>=0||(session.Saving&&session.Name.Trim().Length>0))&&!modal;if(session.Saving&&saveName.Text!=session.Name)saveName.Text=session.Name;up.Enabled=Directory.GetParent(session.Folder)!=null&&!modal;create.Enabled=!modal;delete.Enabled=index>=0&&!modal&&session.Entries[index].Display!="[..]";list.Enabled=!modal;saveType.Enabled=!modal;
    string details="Choose a saved game.";if(index>=0){var entry=session.Entries[index];details=entry.Display+"\n\n"+(entry.Folder?"Folder":"Saved game");if(!entry.Folder){try{var file=new FileInfo(entry.Path);details+="\n\nModified\n"+file.LastWriteTime.ToString("g")+"\n\nSize\n"+file.Length.ToString("N0")+" bytes";}catch(IOException){}}}if(detail.Text!=details)detail.Text=details;if(notice.Text!=session.Notice)notice.Text=session.Notice;
    bool showing=prompt.Visible;prompt.Visible=modal;if(modal){prompt.BringToFront();promptTitle.Text=session.Deleting?session.Lines()[12]:"New folder";folderName.Visible=session.Creating;if(folderName.Text!=session.FolderName)folderName.Text=session.FolderName;confirm.Text=session.Deleting?"Delete":"Create";AcceptButton=confirm;CancelButton=promptCancel;if(!showing){if(session.Creating)folderName.Focus();else promptCancel.Focus();}}else{AcceptButton=load;CancelButton=cancel;if(showing)list.Focus();}
   }finally{syncing=false;}}
 }

 sealed class MapFolderBrowser:Form {
  static readonly Color Ground=Color.FromArgb(45,39,31),Well=Color.FromArgb(22,21,16),Ink=Color.FromArgb(219,222,173),Muted=Color.FromArgb(158,165,122),Rim=Color.FromArgb(154,151,135);
  readonly ListBox list=new ListBox();readonly TextBox path=new TextBox();readonly Label detail=new Label(),notice=new Label();readonly Button up,open;string folder;readonly List<string> entries=new List<string>();
  static Button ActionButton(string text){var b=new Button{Text=text,FlatStyle=FlatStyle.Flat,BackColor=Ground,ForeColor=Ink,UseVisualStyleBackColor=false,Cursor=Cursors.Hand};b.FlatAppearance.BorderColor=Rim;b.FlatAppearance.MouseOverBackColor=Color.FromArgb(65,58,44);return b;}
  public MapFolderBrowser(string initial){Text="Map folders";AutoScaleMode=AutoScaleMode.None;Font=new Font("Segoe UI",16,FontStyle.Regular,GraphicsUnit.Pixel);BackColor=Ground;ForeColor=Ink;Cursor=Cursors.Arrow;FormBorderStyle=FormBorderStyle.None;ShowInTaskbar=false;DoubleBuffered=true;
   var screen=Screen.FromPoint(Cursor.Position).WorkingArea;ClientSize=new Size(Math.Min(1440,Math.Max(640,screen.Width-60)),Math.Min(920,Math.Max(480,screen.Height-80)));StartPosition=FormStartPosition.Manual;Location=new Point(screen.Left+(screen.Width-Width)/2,screen.Top+(screen.Height-Height)/2);
   Controls.Add(new Label{Text="Map folders",AutoSize=true,Location=new Point(28,26)});Controls.Add(new Panel{BackColor=Rim,Location=new Point(28,60),Size=new Size(ClientSize.Width-56,1)});Controls.Add(new Label{Text="Folder",AutoSize=true,Location=new Point(28,84)});
   path.ReadOnly=true;path.BackColor=Well;path.ForeColor=Ink;path.BorderStyle=BorderStyle.FixedSingle;path.SetBounds(104,80,ClientSize.Width-132,30);Controls.Add(path);
   up=ActionButton("Up one folder");up.SetBounds(28,126,150,36);up.Click+=(sender,e)=>GoUp();var refresh=ActionButton("Refresh");refresh.SetBounds(190,126,140,36);refresh.Click+=(sender,e)=>Navigate(folder);Controls.AddRange(new Control[]{up,refresh});
   int right=ClientSize.Width-342;list.SetBounds(28,182,right-48,ClientSize.Height-290);list.BackColor=Well;list.ForeColor=Ink;list.BorderStyle=BorderStyle.FixedSingle;list.DrawMode=DrawMode.OwnerDrawFixed;list.ItemHeight=32;list.IntegralHeight=false;Controls.Add(list);
   var selected=new GroupBox{Text="Selected item",ForeColor=Muted,BackColor=Ground};selected.SetBounds(right,182,314,ClientSize.Height-290);detail.Dock=DockStyle.Fill;detail.Padding=new Padding(18,26,18,18);selected.Controls.Add(detail);Controls.Add(selected);
   notice.ForeColor=Muted;notice.SetBounds(28,ClientSize.Height-82,ClientSize.Width-390,56);Controls.Add(notice);open=ActionButton("Open folder");open.SetBounds(ClientSize.Width-342,ClientSize.Height-66,150,38);open.Click+=(sender,e)=>OpenSelection();var close=ActionButton("Close");close.SetBounds(ClientSize.Width-178,ClientSize.Height-66,150,38);close.Click+=(sender,e)=>Close();Controls.AddRange(new Control[]{open,close});AcceptButton=open;CancelButton=close;
   list.DrawItem+=(sender,e)=>{if(e.Index<0||e.Index>=list.Items.Count)return;bool active=(e.State&DrawItemState.Selected)!=0;using(var brush=new SolidBrush(active?Color.FromArgb(80,72,49):Well))e.Graphics.FillRectangle(brush,e.Bounds);TextRenderer.DrawText(e.Graphics,(string)list.Items[e.Index],Font,new Rectangle(e.Bounds.X+10,e.Bounds.Y,e.Bounds.Width-20,e.Bounds.Height),active?Ink:Muted,TextFormatFlags.Left|TextFormatFlags.VerticalCenter|TextFormatFlags.EndEllipsis|TextFormatFlags.NoPrefix);};
   list.SelectedIndexChanged+=(sender,e)=>SelectionChanged();list.MouseDoubleClick+=(sender,e)=>{if(list.IndexFromPoint(e.Location)>=0)OpenSelection();};Shown+=(sender,e)=>list.Focus();Navigate(initial);
  }
  protected override void OnPaint(PaintEventArgs e){base.OnPaint(e);using(var pen=new Pen(Rim))e.Graphics.DrawRectangle(pen,0,0,ClientSize.Width-1,ClientSize.Height-1);}
  void Navigate(string target){try{string full=System.IO.Path.GetFullPath(target);var dirs=Directory.GetDirectories(full).OrderBy(x=>x,StringComparer.OrdinalIgnoreCase).ToArray();var files=Directory.GetFiles(full).OrderBy(x=>x,StringComparer.OrdinalIgnoreCase).ToArray();entries.Clear();list.Items.Clear();var parent=Directory.GetParent(full);if(parent!=null){entries.Add(parent.FullName);list.Items.Add("[..]  Parent folder");}foreach(string d in dirs){entries.Add(d);list.Items.Add("["+System.IO.Path.GetFileName(d)+"]");}foreach(string f in files){entries.Add(f);list.Items.Add(System.IO.Path.GetFileName(f));}folder=full;path.Text=full;up.Enabled=parent!=null;notice.Text=files.Length+" files, "+dirs.Length+" folders";if(entries.Count>0)list.SelectedIndex=0;else SelectionChanged();}catch(IOException error){notice.Text="Cannot open folder: "+error.Message;}catch(UnauthorizedAccessException){notice.Text="Cannot access this folder.";}}
  void SelectionChanged(){int i=list.SelectedIndex;open.Enabled=i>=0&&i<entries.Count&&Directory.Exists(entries[i]);detail.Text="Choose a folder or map file.";if(i<0||i>=entries.Count)return;string selected=entries[i];detail.Text=System.IO.Path.GetFileName(selected)+"\n\n"+(Directory.Exists(selected)?"Folder":"Map file");if(File.Exists(selected)){try{var info=new FileInfo(selected);detail.Text+="\n\nModified\n"+info.LastWriteTime.ToString("g")+"\n\nSize\n"+info.Length.ToString("N0")+" bytes";}catch(IOException){}}}
  void OpenSelection(){int i=list.SelectedIndex;if(i>=0&&i<entries.Count&&Directory.Exists(entries[i]))Navigate(entries[i]);}
  void GoUp(){if(folder==null)return;var parent=Directory.GetParent(folder);if(parent!=null)Navigate(parent.FullName);}
  protected override bool ProcessCmdKey(ref Message msg,Keys key){if(key==Keys.Escape){Close();return true;}if(key==Keys.Back){GoUp();return true;}return base.ProcessCmdKey(ref msg,key);}
 }

 sealed class SaveController {

  const int State=0x652000;readonly IntPtr process;readonly Process game;readonly string gameFolder;SaveSession session;int ofn;byte[] lastLines;LoadBrowser browser;IntPtr browserOwner;bool browserOwnerWasEnabled;
  [DllImport("user32.dll")]static extern bool IsWindowEnabled(IntPtr w);
  [DllImport("user32.dll")]static extern bool IsWindow(IntPtr w);
  [DllImport("user32.dll")]static extern bool EnableWindow(IntPtr w,bool enabled);
  [DllImport("user32.dll")]static extern IntPtr SendMessage(IntPtr w,uint message,IntPtr p,IntPtr l);
  [DllImport("user32.dll")]static extern bool SetForegroundWindow(IntPtr w);
  [DllImport("user32.dll")]static extern bool AttachThreadInput(uint a,uint b,bool attach);
  [DllImport("kernel32.dll")]static extern uint GetCurrentThreadId();
  void OpenBrowser(){
   int replay=Int(State+52);
   if(!session.Saving&&replay!=0&&Int(replay)==0x4c525757&&ReplayCheckpointOffset(Int(replay+4),Int(replay+16))>0&&(Int(replay+8)==1||Int(replay+8)==3)){
    string chosen=Encoding.Default.GetString(Read(process,replay+ReplayCheckpointOffset(Int(replay+4),Int(replay+16)),1024)).Split('\0')[0];
    if(File.Exists(chosen)&&InspectSave(chosen).Kind==1){session.SelectedPath=chosen;session.Finished=true;Finish();return;}
   }
game.Refresh();browserOwner=new IntPtr(Int(0x4c2c20));if(!IsWindow(browserOwner))browserOwner=game.MainWindowHandle;browserOwnerWasEnabled=browserOwner!=IntPtr.Zero&&IsWindowEnabled(browserOwner);
   // A menu click can leave capture on the game while its picker pumps input.
   // Suspend the owner and cancel its mouse operation before showing the browser.
   if(browserOwner!=IntPtr.Zero){SendMessage(browserOwner,0x1f,IntPtr.Zero,IntPtr.Zero);EnableWindow(browserOwner,false);}
   browser=new LoadBrowser(session);Set(State+36,1);browser.Show(new GameWindowOwner(browserOwner));
#if !LOAD_BROWSER_TEST
   if(!SetForegroundWindow(browser.Handle)){uint ownerProcess;uint ownerThread=GetWindowThreadProcessId(browserOwner,out ownerProcess),current=GetCurrentThreadId();bool attached=ownerThread!=0&&ownerThread!=current&&AttachThreadInput(current,ownerThread,true);try{SetForegroundWindow(browser.Handle);browser.Activate();}finally{if(attached)AttachThreadInput(current,ownerThread,false);}}
#endif
  }
  void CloseBrowser(){var old=browser;browser=null;if(browserOwner!=IntPtr.Zero){if(browserOwnerWasEnabled&&IsWindow(browserOwner))EnableWindow(browserOwner,true);browserOwner=IntPtr.Zero;browserOwnerWasEnabled=false;}if(old!=null){old.Close();old.Dispose();}}
  public void Dispose(){CloseMapFolderBrowser();CloseGenerator();CloseBrowser();}

  Form generator;IntPtr generatorOwner;bool generatorOwnerEnabled;readonly HashSet<string> generatedFolders=new HashSet<string>(StringComparer.OrdinalIgnoreCase);
  [DllImport("kernel32.dll",SetLastError=true)]static extern bool VirtualFreeEx(IntPtr process,IntPtr address,UIntPtr size,uint kind);
  void CloseGenerator(){var view=generator;generator=null;if(view!=null&&!view.IsDisposed)view.Close();if(generatorOwner!=IntPtr.Zero){if(IsWindow(generatorOwner)){SendMessage(generatorOwner,0x1f,IntPtr.Zero,IntPtr.Zero);if(generatorOwnerEnabled)EnableWindow(generatorOwner,true);SetForegroundWindow(generatorOwner);SendMessage(generatorOwner,0x8142,IntPtr.Zero,IntPtr.Zero);}generatorOwner=IntPtr.Zero;}}
  void OpenGenerator(IntPtr owner){if(generator!=null&&!generator.IsDisposed){generator.Activate();return;}if(!IsWindow(owner))return;string path=System.IO.Path.Combine(AppDomain.CurrentDomain.BaseDirectory,"War Wind - Map generator","WarWind-Map-Generator.exe");if(!File.Exists(path))throw new FileNotFoundException("Keep the War Wind - Map generator folder beside Yavaun Unbound.",path);var assembly=System.Reflection.Assembly.LoadFrom(path);var type=assembly.GetType("WarWindMaps.GeneratorWindow",true);var view=(Form)Activator.CreateInstance(type,true);try{type.GetMethod("UseGameFolder").Invoke(view,new object[]{gameFolder});type.GetProperty("Hosted").SetValue(view,true,null);view.ShowInTaskbar=false;generatorOwner=owner;generatorOwnerEnabled=IsWindowEnabled(owner);SendMessage(owner,0x8141,IntPtr.Zero,IntPtr.Zero);SendMessage(owner,0x1f,IntPtr.Zero,IntPtr.Zero);EnableWindow(owner,false);generator=view;type.GetEvent("MapExported").AddEventHandler(view,new EventHandler((sender,args)=>{try{string folder=(string)type.GetProperty("LastExportFolder").GetValue(view,null),scenario=(string)type.GetProperty("LastExportScenario").GetValue(view,null);generatedFolders.Add(folder);RefreshGeneratorMaps(owner,scenario);type.GetProperty("HostExportStatus").SetValue(view,"Map exported and selected in Yavaun Unbound. Close the generator to return to map setup.",null);}catch(Exception error){type.GetProperty("HostExportStatus").SetValue(view,"Map exported, but the list could not be refreshed: "+error.Message,null);}}));view.FormClosed+=(sender,args)=>{if(generator==view)generator=null;if(generatorOwner==owner){if(IsWindow(owner)){SendMessage(owner,0x1f,IntPtr.Zero,IntPtr.Zero);if(generatorOwnerEnabled)EnableWindow(owner,true);SetForegroundWindow(owner);SendMessage(owner,0x8142,IntPtr.Zero,IntPtr.Zero);}generatorOwner=IntPtr.Zero;}view.Dispose();};
#if LOAD_BROWSER_TEST
view.WindowState=FormWindowState.Normal;view.StartPosition=FormStartPosition.Manual;view.Location=new Point(-10000,-10000);view.Size=new Size(1600,900);
#endif
view.Show(new GameWindowOwner(owner));
#if !LOAD_BROWSER_TEST
view.Activate();
#endif
}catch{view.Dispose();CloseGenerator();throw;}}
  void RefreshGeneratorMaps(IntPtr owner,string scenario){int slot=Int(State+44);if(slot==0||!IsWindow(owner))throw new IOException("Map setup is no longer available.");byte[] bytes=CommunityMaps.CatalogFolders(CommunityMaps.AllFolders.Concat(generatedFolders).Distinct(StringComparer.OrdinalIgnoreCase).ToArray());int wanted=-1,count=BitConverter.ToInt32(bytes,0);for(int i=0;i<count;i++){string path=Encoding.Default.GetString(bytes,4+i*814+294,260).TrimEnd('\0');if(String.Equals(System.IO.Path.GetFileName(path),scenario,StringComparison.OrdinalIgnoreCase))wanted=i;}IntPtr memory=VirtualAllocEx(process,IntPtr.Zero,(UIntPtr)bytes.Length,0x3000,0x04);if(memory==IntPtr.Zero)throw new IOException("Cannot prepare the updated map list.");int previous=Int(slot);Write(process,memory.ToInt32(),bytes);IntPtr reply=SendMessage(owner,0x8140,memory,new IntPtr(wanted));int committed=Int(slot);if(reply==IntPtr.Zero){if(committed!=memory.ToInt32())VirtualFreeEx(process,memory,UIntPtr.Zero,0x8000);throw new IOException(committed==memory.ToInt32()?"The updated map list was installed without an acknowledgment; it has been kept in memory safely.":"The game could not refresh its map list.");}if(committed!=memory.ToInt32())throw new IOException("The game returned an inconsistent map-list acknowledgment; catalog memory has been retained.");if(previous!=0&&previous!=memory.ToInt32())VirtualFreeEx(process,new IntPtr(previous),UIntPtr.Zero,0x8000);}
  internal static string MapFoldersParent{get{return System.IO.Path.GetDirectoryName(CommunityMaps.Folder);}}
  MapFolderBrowser mapFolderBrowser;IntPtr mapFolderOwner;bool mapFolderOwnerEnabled;
  void CloseMapFolderBrowser(){if(mapFolderBrowser!=null&&!mapFolderBrowser.IsDisposed)mapFolderBrowser.Close();}
  void OpenMapFolderBrowser(IntPtr owner){if(mapFolderBrowser!=null&&!mapFolderBrowser.IsDisposed){mapFolderBrowser.Activate();return;}if(!IsWindow(owner))return;Directory.CreateDirectory(MapFoldersParent);var view=new MapFolderBrowser(MapFoldersParent);mapFolderBrowser=view;mapFolderOwner=owner;mapFolderOwnerEnabled=IsWindowEnabled(owner);
   SendMessage(owner,0x8141,IntPtr.Zero,IntPtr.Zero);SendMessage(owner,0x1f,IntPtr.Zero,IntPtr.Zero);EnableWindow(owner,false);
   view.FormClosed+=(sender,args)=>{mapFolderBrowser=null;mapFolderOwner=IntPtr.Zero;if(IsWindow(owner)){SendMessage(owner,0x1f,IntPtr.Zero,IntPtr.Zero);if(mapFolderOwnerEnabled)EnableWindow(owner,true);SetForegroundWindow(owner);SendMessage(owner,0x8142,IntPtr.Zero,IntPtr.Zero);}view.Dispose();};
#if LOAD_BROWSER_TEST
   view.Location=new Point(-10000,-10000);
#endif
   try{view.Show(new GameWindowOwner(owner));
#if !LOAD_BROWSER_TEST
   SetForegroundWindow(view.Handle);view.Activate();
#endif
   }catch{view.Close();throw;}
  }
  void PollGenerator(){int folderRequest=Int(State+48);if(folderRequest!=0){Set(State+48,0);try{OpenMapFolderBrowser(new IntPtr(folderRequest));}catch(Exception error){MessageBox.Show("Cannot open map folders: "+error.Message,"Map folders");}}if(mapFolderBrowser!=null&&!IsWindow(mapFolderOwner))CloseMapFolderBrowser();int request=Int(State+40);if(request!=0){Set(State+40,0);try{OpenGenerator(new IntPtr(request));}catch(Exception error){MessageBox.Show("Cannot open Map generator: "+error.Message,"Map generator");}}if(generator!=null&&!IsWindow(generatorOwner))CloseGenerator();}

  public SaveController(IntPtr p,Process g,string folder){process=p;game=g;gameFolder=folder;}

  int Int(int address){return BitConverter.ToInt32(Read(process,address,4),0);}void Set(int address,int value){Write(process,address,BitConverter.GetBytes(value));}

  string Ansi(int address,int limit){if(address==0)return "";var data=new List<byte>();for(int i=0;i<limit;i++){byte c=Read(process,address+i,1)[0];if(c==0)break;data.Add(c);}return Encoding.Default.GetString(data.ToArray());}

  public void Tick(){

   try{

    PollGenerator();int state=Int(State);if(state!=1&&state!=2){CloseBrowser();session=null;return;}Set(State+24,Environment.TickCount);

    if(state==1){ofn=Int(State+8);int mode=Int(State+12);string folder=System.IO.Path.Combine(gameFolder,"Saves");Directory.CreateDirectory(folder);

     session=new SaveSession(mode!=0,folder,Int(0x4b66ec)==1);lastLines=null;OpenBrowser();if(Int(State)==1)Set(State,2);return;}

    if(session==null){CloseBrowser();Set(State+4,0);Set(State,3);return;}
    if(browser!=null){Set(State+20,Int(State+16));if(session.Finished){Finish();if(browser!=null)browser.Sync();}return;}

    int tail=Int(State+20),head=Int(State+16);while(tail!=head&&!session.Finished){byte[] evt=Read(process,0x653000+tail*16,12);int message=BitConverter.ToInt32(evt,0),wp=BitConverter.ToInt32(evt,4),lp=BitConverter.ToInt32(evt,8);tail=(tail+1)&63;Set(State+20,tail);

     try{if(message==0x100||message==0x104)session.Key(wp);else if(message==0x102)session.Character(wp);else if(message==0x20a)session.Select(session.Selection+(((short)(wp>>16))>0?-3:3));else if(message==0x201||message==0x203)Click(lp,message==0x203);}catch(IOException ex){session.Notice="Cannot access folder: "+ex.Message;}catch(UnauthorizedAccessException){session.Notice="Cannot access this folder.";}

    }

    if(session.Finished){Finish();return;}Render();

   }catch(Exception ex){
#if LOAD_BROWSER_TEST
 Console.Error.WriteLine(ex);
#endif
 if(ex is System.OutOfMemoryException||ex is StackOverflowException)throw;try{Set(State+4,0);Set(State,3);}catch{}CloseBrowser();session=null;}

  }

  void Click(int packed,bool twice){game.Refresh();ScreenRect rect;if(!GetClientRect(game.MainWindowHandle,out rect))return;int width=rect.Right-rect.Left,height=rect.Bottom-rect.Top;if(width<=0||height<=0)return;int x=(short)(packed&65535)*640/width,y=(short)(packed>>16)*480/height;

   session.Click(x,y,twice);

  }

  void Finish(){if(session.SelectedPath==null){CloseBrowser();Set(State+36,0);Set(State+4,0);Set(State,3);return;}string path=session.SelectedPath;SaveInfo loadInfo=null;if(!session.Saving){loadInfo=InspectSave(path);if(loadInfo.Kind<0){session.Finished=false;session.Notice="Save changed or is not a supported War Wind save.";return;}}byte[] bytes=Encoding.Default.GetBytes(path+"\0");int buffer=Int(ofn+28),capacity=Int(ofn+32);

   if(buffer==0||bytes.Length>capacity){session.Finished=false;session.Overwrite=false;session.Notice="Save path is too long. Choose a shorter name.";return;}

   Write(process,buffer,bytes);int title=Int(ofn+36),titleSize=Int(ofn+40);byte[] name=Encoding.Default.GetBytes(System.IO.Path.GetFileName(path)+"\0");if(title!=0&&titleSize>0&&name.Length<=titleSize)Write(process,title,name);

   int offset=Encoding.Default.GetByteCount(path.Substring(0,path.LastIndexOf(System.IO.Path.DirectorySeparatorChar)+1));int dot=path.LastIndexOf('.');byte[] offsets=new byte[4];Buffer.BlockCopy(BitConverter.GetBytes((ushort)offset),0,offsets,0,2);Buffer.BlockCopy(BitConverter.GetBytes((ushort)(dot<0?0:Encoding.Default.GetByteCount(path.Substring(0,dot+1)))),0,offsets,2,2);Write(process,ofn+56,offsets);if(loadInfo!=null)PrepareOfflineLoad(process,loadInfo);CloseBrowser();Set(State+36,0);Set(State+4,1);Set(State,3);

  }

  void Render(){var data=new byte[17*80];string[] lines=session.Lines();for(int i=0;i<lines.Length;i++){string text=lines[i];if(text.Length>54)text=text.Substring(0,51)+"...";byte[] line=Encoding.ASCII.GetBytes(text);Buffer.BlockCopy(line,0,data,i*80,line.Length);}if(lastLines!=null&&lastLines.SequenceEqual(data))return;Set(State+36,1);try{Write(process,0x654000,data);lastLines=data;}finally{Set(State+36,0);}}

 }



 static readonly byte[] SavePickerCode=Convert.FromBase64String("McDpBQAAALgBAAAAVYnlU1ZXg+xAowwgZQCLRQijCCBlAKGAaVUAoyAgZQChMCtMAA+2Fa4tTADoAyzc/w+2BSQsTACjMCBlAIA9JCxMAAAPjgoAAADobS/c/+np////aAB/AABqAP8V9ANiAKMoIGUAUP8VGARiAKMsIGUAxwUEIGUAAAAAAMcFECBlAAAAAADHBRQgZQAAAAAAxwUYIGUAAAAAAMcFJCBlAAAAAAD/FWABYgCJReTHRegAAAAAxwUAIGUAAQAAAKEAIGUAg/gDD4TfAQAAoRggZQA7RegPhBEAAACJRej/FWABYgCJReTpFAAAAP8VYAFiACtF5D2IEwAAD4eiAQAAagFqAGoAagCNRcBQ/xUABGIAhcAPhPYAAACLRcSD+BIPhHQBAACD+CAPhIcAAAA9AAEAAA+EjQAAAD0EAQAAD4SCAAAAPQIBAAAPhIEAAAA9AQIAAA+EdgAAAD0DAgAAD4RrAAAAPQoCAAAPhGAAAAA9AAEAAA+CIQAAAD0JAQAAD4Z5////PQACAAAPggsAAAA9DgIAAA+GY////41FwFD/FTwEYgCNRcBQ/xWsA2IA6Ur///+hKCBlAFD/FRgEYgDpOf///41FwFD/FTwEYgCLRcSLXciLVcyLDRAgZQCNcQGD5j87NRQgZQAPhA7///+Jz8HnBIHHADBlAIkHiV8EiVcIiTUQIGUA6fD+//+hACBlAIP4Ag+FbwAAAIM9FCxMAAAPhWIAAACDPSQgZQAAD4VVAAAAoSggZQBQ/xUYBGIAagC4RgAAALo8AAAAu/QBAAC5aAEAAOgiNNz/Mfa4ZAAAAGvWFIPCUOiw6t7/a8ZQBQBAZQDox+ve/0aD/hEPgtn////o8DLc/2oQ/xXEAmIA6SX+//9qAP8VCARiAMcFBCBlAAAAAAChMCBlAKIkLEwAoSwgZQBQ/xUYBGIAoSAgZQCjgGlVAMcFACBlAAAAAAChBCBlAIPEQF9eW13CBAA=");

 static void ConfigureSavePicker(){

 Patches.Add(new Patch(0x4466f,"e898c40500","e893c92000"));

 Patches.Add(new Patch(0x4473f,"e8c8c30500","e8c3c82000"));

 Patches.Add(new Patch(0x4480f,"e8f2c20500","e8ecc72000"));

 Patches.Add(new Patch(0x448df,"e822c20500","e81cc72000"));

 Patches.Add(new Patch(0x44667,"e808bcfcff","9090909090"));

 Patches.Add(new Patch(0x44737,"e838bbfcff","9090909090"));

 Patches.Add(new Patch(0x44807,"e868bafcff","9090909090"));

 Patches.Add(new Patch(0x448d7,"e898b9fcff","9090909090"));

 }

 // Double-click selection adapted from Artificial Remaster (MIT, Jean-Laurent Rouzies).

 // Native source is included in DoubleClick-Source.s; memory-only, independent of graphics.

 static readonly byte[] DoubleClickCode=Convert.FromBase64String("VYnlU1ZXg+wwi0UMPQABAAB1fYA92kBUAAAPhdQCAACBPaQlSwBY/UEAD4XEAgAAZoM9SCZLAAAPhbYCAABmgz3KJksAAA+FqAIAAIM9ACBlAAAPhZsCAACLRRA9/wAAAA+HjQIAAA+2gAACZQCD+HUPhX0CAAD3RRQAAABAD4VkAgAAgDUAkGUAAelYAgAAg/gIdD+D+Bx1BoN9EAB0ND0CAgAAdTmAPQBwZQAAD4RAAgAAxgUAcGUAAMcFxDNLAAAAAADHBcwzSwD/////6RQCAADGBQBwZQAA6RQCAAA9AwIAAA+FCQIAAIE9pCVLAFj9QQAPhfkBAABmgz1IJksAAA+F6wEAAGaDPcomSwAAD4XdAQAAgD3uYEsAAQ+H0AEAAIM9RCZLAAAPhcMBAACAPeBAVAAAD4W2AQAAD78FJSxMAD0GAgAAD4OkAQAAD78VJyxMAIH6xQEAAA+DkQEAADHb6C7E3P+FwA+EggEAAD0ACAAAD4N3AQAAa/B8gcagRFAAikYBPAJ0CDwDD4VfAQAAoCw0SwA4RhgPhVEBAABm90YQIAAPhUUBAAAPtwaJRfDHRdQACAAAD7cFQCZLAIXAdBw9AAgAAA+D4QAAAGDohGnc/2H/TdR13unQAAAAD7YF5UBUAIlF7IPAFj3AAAAAdgW4wAAAAIlF6A+2BeRAVACJReCDwBQ9wAAAAHYFuMAAAACJReSLReA7ReQPg4wAAACLReyJRdyLRdw7RehzdmlV4MAAAAABwg+3PFUoH08Agef/BwAAx0XYAAgAAIX/dE9r93yBxqBEUABmiwZmO0XwdS6gLDRLADhGGHUkZvdGECEAdRxgifgx0jHbuQEAAABqAA+2NSw0SwBW6Jpk3P9hD7d+DoHn/wcAAP9N2HWt/0Xc64L/ReDpaP///w+3BUAmSwCFwHQdPQAIAABzFGvQfGaDuuVEUAAAdAm4AQgAAOsCMcBmo0wnSwDGBQBwZQABMcCDxDBfXltdwhAAg8QwX15bXVNWV1WD7EDp7Ovb/w==");

 static void ConfigureDoubleClick(){Patches.Add(new Patch(0x14eec,"5356575583ec40","e90f1124009090"));}

 // Ctrl+1..9 assignment, adapted from Artificial Remaster controls.cpp (MIT).

 // Uses the game's original group storage / recall and the existing hotkey translation.

 static readonly byte[] ControlGroupsCode=Convert.FromBase64String("gD1tJ0sAAHU7D7bCg+gwg/gJdzCDPUQgZQAAdA5gUP8VRCBlAIPEBGHrGYA9bCdLAAB0C4XAdAzoby3i/+sF6Lwt4v/pwzTi/w==");

 static void ConfigureControlGroups(){Patches.Add(new Patch(0x7b4ee,"803d6d274b00007515","e90dcb1d0090909090"));}

 static readonly byte[] UnitHpCode=Convert.FromBase64String("gH4BAnURYOj0AAAA6G8CAABh6UVp3P+APbl2SwAA6d9n3P8AAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAACJRfSJyMHgBWDocgAAAOjtAQAAYenbatz/AAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAIA9AJBlAAAPhAMBAACBPaQlSwBY/UEAD4XzAAAAZoM9SCZLAAAPheUAAABmgz3KJksAAA+F1wAAAIM9ACBlAAAPhcoAAABm90YQIAAPhb4AAACgLDRLADhGGHQUifC6AQAAAOjIltz/hcAPhaAAAAAPt0YCD7YWgH4BAnUWa8B4D7eAsKdOAMHiBQ+3mjk8SwDrGoB+AQN1d2vAKA+2gBWYTgBr0hwPt5oESEsAhcB0X4XbdFs52HNXa8AYMdL384XAdQFAicGLRfQFmAAAAItV7IPCSIP4AXw2Pe0BAAB/L4P6AXwqgfrBAQAAfyJooCVUAGoGagFqGOijAAAAcwRqTesCagq7AgAAAOjIot7/wwAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAKFAIGUAhcB0F4tN9IHBmAAAAItV7IPCSFJRVv/Qg8QMw2APtgUsNEsAD7ZWGIP4AXI8g/gIdzeD+gFyMoP6CHctOdB0JkhKafgBAQAAD7afmEFUAA+j03MVafoBAQAAD7afmEFUAA+jw3MDYfnDYfjD");

 static void ConfigureUnitHp(){Patches.Add(new Patch(0x207fb,"803db9764b0000","e9009823009090"));Patches.Add(new Patch(0x20b6c,"8945f489c8c1e005","e90f952300909090"));}

 // Single-player custom scenarios: open eligible slots become computer players.

 // 0x612550 is the game's Single Player provider flag. Multiplayer is untouched.

 static readonly byte[] SoloScenarioCode=Convert.FromBase64String("YIM9UCVhAAAPhEQAAACAuMUnYQABD4UHAAAAxoDFJ2EAA/aAxSdhAAIPhCMAAAC5AwAAADHS9/GBuFqhYQD+AAAAD4UKAAAAx4BaoWEA/QAAAGGAuMUnYQAA6a3H4v8AAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAFNRUlaJxmCDPVAlYQAAD4SGAAAAMckx0vaCxSdhAAEPhGAAAACLmVqhYQCB+/0AAAAPhE4AAACB+/4AAAAPhEIAAACB+/8AAAAPhDYAAAAPtgVkJWEAg/gID4YFAAAAuAgAAAAx/zH2OcYPgxUAAAA5n2UlYQAPhB4AAACDxzxG6eP///+DwQ6DwiqD+XAPgoT///9h6X+54v9h6QK54v8=");

 static void ConfigureSoloScenarios(){
  // The wizard calls IDirectDraw::FlipToGDISurface before either scenario dialog.
  // Preserve the game's front buffer instead of explicitly switching to desktop.
  // Like the existing save/load fix, this changes game memory only.
  Patches.Add(new Patch(0x8647e,"e8f19df8ff","9090909090"));Patches.Add(new Patch(0x86a9c,"5351525689c6","e95f461d0090"));Patches.Add(new Patch(0x87805,"80b8c527610000","e9f6371d009090"));
  // Permit non-Shama'Li heroes in the native body-upgrade eligibility routine.
  // Preserve facility, research, existing-upgrade and cost checks downstream.
  Patches.Add(new Patch(0x50eb9,"0f8f73000000",BitConverter.ToString(JumpHook(0x50eb9,0x65b8c0,6)).Replace("-","")));}
 static readonly byte[] HeroBioUpgradeCode=Hex("6683fb0a7e0c6683fb0c750c807a2a03740668bf0e4500c368320f4500c3");

 // Military-first mouse box selection; vanilla and widescreen share native bounds.
 static readonly byte[] DragSelectionCode=Convert.FromBase64String("YMcFANhlAAAAAACBfCRMPdxBAHUwxwUA2GUAAQAAAA+/waME2GUAD79EJCijCNhlAA+/RCQwowzYZQAPv0QkLKMQ2GUAYQ+/wYlEJATpSe/b/5CQkJCQkJCQkJCQkJCQkJCQkJCQkJCQkJCQkJCQkJCQkJCQkJCQkJCQkJCQkJCQkJCQkJCQkJCQkJCQkJCQkJCQkJCQkJCQkJCQkJCQkJCQkJCQkJCQkJCQkJCQkJCQkJCQkJCQkJCQkJCQkJCQkJCQkJCQkJCQkJCQkJCQkJCQkJCQkJCQkJCQkJCQkJCQkJCQkJCQkJCQkJCQkJCQkJCQkJCQkJCQkJCQkJCQkGCDPQDYZQABD4UxAQAA6G0CAABmgz1AJksAAHVSiz0U2GUAg/8SD4cTAQAAMfY5/nMwD7cEdSDYZQBGhcB07z0ACAAAc+hgagAPthUsNEsAUjHSMdu5AQAAAOjR9dv/YevMhf8PhaQAAADp0AAAALkDAAAAD7c1QCZLAL8ACAAAhfZ0PoH+AAgAAA+DrwAAAE8PhKgAAABr7nyBxaBEUADorwAAAIXAdBPo3QAAAIXAeAo5yHMGicGFyXQLD7d1Reu+g/kDdHgPtzVAJksAvwAIAACF9nQ3gf4ACAAAcy9PdCxr7nyBxaBEUAAPt11F6GAAAACFwHQS6I4AAAA5yH4JYInw6FP52/9hid7rxQ+3BUAmSwCFwHQZPQAIAABzH2vQfGaDuuVEUAAAdAW4AQgAAGajTCdLAIANTCZLAA/HBRTYZQAAAAAAYb//////6T3u2/8xwIoVLDRLADhVGHUpD79VBDsVBNhlAHwdOxUI2GUAfxUPv1UGOxUM2GUAfAk7FRDYZQB/AUDDuAIAAACAfQEDdDm4/////4B9AQJ1LjHAilUAgPoNdCOA+hd0HoD6IXQZgPordBSA+g50D4D6GHQKgPoidAWA+ix1AUDDkJCQkJCQkJCQkJCQkJCQkJCQkJCQkJCQkJCQkJCQkJCQkJCQkJCQkJCQkJCQkJCQYMcFFNhlAAAAAACBfCRMPdxBAHU1D7c1QCZLADH/hfZ0IoH+AAgAAHMag/8ScxVmiTR9INhlAEdrxnwPt7DlRFAA69qJPRTYZQBhMcBmoUAmSwDpDuzb/5CQkJCQkJCQkJCQkJCQkJCQkJCQkJCQkJCQkJCQkJCQkJCQkJCQkJAPtzVAJksAvwAIAACF9nQ0gf4ACAAAcyxPdClr7nyBxaBEUAAPt11FgH0BAnUS90UQgAAAAHUJYInw6J332/9hid7ryMM=");
 static void ConfigureDragSelection(){
  Patches.Add(new Patch(0x1bf5e,"31c066a140264b00","e99d132400909090"));
  Patches.Add(new Patch(0x1bf94,"0fbfc189442404","e9671024009090"));
  Patches.Add(new Patch(0x1c08c,"bfffffffff","e96f102400"));
 }

 static byte[] JumpHook(int site,int destination,int length){byte[] bytes=CallHook(site,destination,length);bytes[0]=0xe9;return bytes;}
 // Fixed payload addresses are absolute; ordinary patch sites are executable RVAs.
 static byte[] AbsoluteJumpHook(int site,int destination,int length){return JumpHook(site-0x400000,destination,length);}
 static readonly byte[] GroupStopCode=Convert.FromBase64String("UInwZjs9QCZLAHQe6O/I//91FwuD9mBLAIPgBCOz9mBLAAnGWOlz8N7/I7P2YEsAWOln8N7/");
 static void ConfigureGroupStop(){Patches.Add(new Patch(0x4e897,"23b3f6604b00",BitConverter.ToString(JumpHook(0x4e897,0x65f800,6)).Replace("-","")));}
 static void ConfigureSharedVision(){
  int[] sites={0x294c0,0x29543,0x4b1f4,0x3f22f,0x55ca2,0x55ce5,0x2aa9c};
  int[] entries={0,0x80,0x100,0x200,0x300,0x380,0x400};
  string[] original={"8a1d2c344b003a5818","3a152c344b00","88c339d3743e","39c274336685d2","8a152c344b003a5718","8a47183a052c344b00","56575583ec04"};
  for(int i=0;i<sites.Length;i++)Patches.Add(new Patch(sites[i],original[i],BitConverter.ToString(JumpHook(sites[i],0x65f000+entries[i],original[i].Length/2)).Replace("-","")));
  // When a source also reveals local terrain, retain its native AI knowledge
  // update. The following native branch still checks whether its owner is AI.
  Patches.Add(new Patch(0x39f4d,"eb31","9090"));
  Patches.Add(new Patch(0x55d2b,"e82050fdff",BitConverter.ToString(JumpHook(0x55d2b,0x65f700,5)).Replace("-","")));
 }
 static void ConfigureLandRoutes(int address){
  Patches.Add(new Patch(0x43b78,"565783ec28",BitConverter.ToString(JumpHook(0x43b78,address+LandRoutesImage.EntryRva,5)).Replace("-","")));
  Patches.Add(new Patch(0x433ac,"56575583ec2c",BitConverter.ToString(JumpHook(0x433ac,address+LandRoutesImage.CoreRva,6)).Replace("-","")));
 }
 static readonly HashSet<int> vehicleGatherSites=new HashSet<int>();
 // The campaign list decrements EDX before drawing. Each racial sheet stores its
 // three heroes at zero-based frames 11, 12, 10 in native unit-type order.
 static byte[] CampaignPortraitCode(int address){
  byte[] code=Hex("663d34007210663d3f00770a0fb7d00fb692000000006878a54600c30c0d0b0c0d0b0c0d0b0c0d0b");
  const int tableOffset=28, firstHero=0x34;
  Buffer.BlockCopy(BitConverter.GetBytes(unchecked(address+tableOffset-firstHero)),0,code,18,4);
  return code;
 }
 static void ConfigureVehicleGather(int address){
  Patches.RemoveAll(p=>vehicleGatherSites.Contains(p.Rva));
  // Only worker construction HP updates; damage and other object construction are untouched.
  Patches.RemoveAll(p=>p.Rva==0xb4232||p.Rva==0xb4272||p.Rva==0xb4514||p.Rva==0x513bc||p.Rva==0x8c0ef||p.Rva==0xb4252||p.Rva==0x500b0||p.Rva==0x7a32c||p.Rva==0x74cb4||p.Rva==0x75527||p.Rva==0x75597||p.Rva==0x1365e||p.Rva==0x6a6d2||p.Rva==0x17534||p.Rva==0x17548||p.Rva==0x1758e||p.Rva==0x175f2||p.Rva==0x306d0||p.Rva==0x699d4||p.Rva==0x516e4||p.Rva==0x14eec||p.Rva==0xb5ea2||p.Rva==0xb5eba||p.Rva==0xb5ed2||p.Rva==0xb5f32||p.Rva==0xb5f4a||p.Rva==0xb5f62||p.Rva==0xb5fc2||p.Rva==0xb5fda||p.Rva==0xb5ff2||p.Rva==0xb6052||p.Rva==0xb606a||p.Rva==0xb6082||p.Rva==0x4aacc||p.Rva==0x36d4c||p.Rva==0x5486c||p.Rva==0x55674||p.Rva==0x13a98||p.Rva==0xb6520||p.Rva==0xb63cc||p.Rva==0xb41aa||p.Rva==0xb41ca||p.Rva==0xb41ea||p.Rva==0xb420a||p.Rva==0xb424a||p.Rva==0xb426a||p.Rva==0xb43ca||p.Rva==0xb450a||p.Rva==0x8c1bc||p.Rva==0x56681||p.Rva==0x56839||p.Rva==0x508dc||p.Rva==0x36acc||p.Rva==0x1fd58||p.Rva==0x1094c||p.Rva==0xb62ba||p.Rva==0x25568||p.Rva==0x3cae4||p.Rva==0x397e1||p.Rva==0x3eb06||p.Rva==0x5aa4c||p.Rva==0x1741a||p.Rva==0x1745f||p.Rva==0x1749e||p.Rva==0x17592||p.Rva==0x562e8||p.Rva==0x5654b||p.Rva==0x4442c||p.Rva==0x2048c||p.Rva==0x7adac||p.Rva==0x7aeb1||p.Rva==0x2c1da||p.Rva==0x2ec0a||p.Rva==0x2f077||p.Rva==0x44478||p.Rva==0x59d48||p.Rva==0x5994c||p.Rva==0x48ac6||p.Rva==0x48c24||p.Rva==0x35196||p.Rva==0x3553e||p.Rva==0x35b7e||p.Rva==0x35eed||p.Rva==0x86687||p.Rva==0x86ba8||p.Rva==0x86e24||p.Rva==0x86e93||p.Rva==0x8807c||p.Rva==0x87a88||p.Rva==0x884c0||p.Rva==0x3c008||p.Rva==0x3d234||p.Rva==0x3bebc||p.Rva==0x3c5f4||p.Rva==0x3d3e2||p.Rva==0x17f22||p.Rva==0x58e2f||p.Rva==0x58f12||p.Rva==0x58f4a||p.Rva==0x94d7a||p.Rva==0x5876d||p.Rva==0x5a8d4||p.Rva==0x5a8cb||p.Rva==0x58e2a||p.Rva==0x58f0d||p.Rva==0x58789||p.Rva==0x94de5||p.Rva==0x5a8c8||p.Rva==0x8a684||p.Rva==0x295bc||p.Rva==0x17f54||p.Rva==0x68abb||p.Rva==0x48de5||p.Rva==0x1f448||p.Rva==0x4ce00||p.Rva==0xb6532||p.Rva==0xb6544||p.Rva==0xb6545||p.Rva==0xb6548||p.Rva==0xb654c||p.Rva==0x53fb1||p.Rva==0x56c32||p.Rva==0xb5f1a||p.Rva==0xb61c2||p.Rva==0xb62a8||p.Rva==0xb62b0||p.Rva==0xb62c4||p.Rva==0xb62ce);
  int gatheringStart=Patches.Count;
  Patches.Add(new Patch(0x6b371,"e802f2ffff",BitConverter.ToString(CallHook(0x6b371,address+VehicleGatherImage.Size,5)).Replace("-","")));
  // Crumble now rolls 300..400 damage instead of 100..500.
  Patches.Add(new Patch(0x52f54,"91010000","65000000"));
  Patches.Add(new Patch(0x52f5d,"8d4264f7d831d2","052c010000f7d8"));
  Patches.Add(new Patch(0x508dc,"5156575583ec04",BitConverter.ToString(JumpHook(0x508dc,address+VehicleGatherImage.ForcefieldAvailabilityRva,7)).Replace("-","")));
  Patches.Add(new Patch(0x36acc,"56575583ec0c",BitConverter.ToString(JumpHook(0x36acc,address+VehicleGatherImage.ForcefieldConstructionRva,6)).Replace("-","")));
  Patches.Add(new Patch(0x1fd58,"5156575589c7",BitConverter.ToString(JumpHook(0x1fd58,address+VehicleGatherImage.WallInputRva,6)).Replace("-","")));
  Patches.Add(new Patch(0x1094c,"535289c281e20000ff7f",BitConverter.ToString(JumpHook(0x1094c,address+VehicleGatherImage.ForcefieldTextRva,10)).Replace("-","")));
  Patches.Add(new Patch(0x516e4,"5389d331d26689c2",BitConverter.ToString(JumpHook(0x516e4,address+VehicleGatherImage.InsightPriceRva,8)).Replace("-","")));
  Patches.Add(new Patch(0x5486c,"5189c189c2c1e0",BitConverter.ToString(JumpHook(0x5486c,address+VehicleGatherImage.InsightEffectRva,7)).Replace("-","")));
  // Regenerative Touch pulses three times as often without changing duration.
  Patches.Add(new Patch(0x398a6,"668b1455b2264b00",BitConverter.ToString(JumpHook(0x398a6,address+VehicleGatherImage.RegenerativeTouchIntervalRva,8)).Replace("-","")));
  // Shama'Li Herdmaster replaces its unavailable Summoning slot with deterministic Bonca taming.
  // Summoning has two independent native self-cast paths; taming must use target selection in both.
  Patches.Add(new Patch(0x54de8,"7410","9090"));
  Patches.Add(new Patch(0xb6543,"01","00"));
  Patches.Add(new Patch(0x4e530,"53515683ec04",BitConverter.ToString(JumpHook(0x4e530,address+VehicleGatherImage.BoncaTameMenuRva,6)).Replace("-","")));
  // Summoning slot now costs 20 mana; keep the native affordability gate aligned with metadata.
  Patches.Add(new Patch(0xb6532,"19","14"));Patches.Add(new Patch(0xb6544,"3c","14"));Patches.Add(new Patch(0xb6545,"03","02"));
  Patches.Add(new Patch(0xb6548,"cc4b4500",BitConverter.ToString(BitConverter.GetBytes(address+VehicleGatherImage.BoncaTameEffectRva)).Replace("-","")));
  Patches.Add(new Patch(0xb654c,"00000000",BitConverter.ToString(BitConverter.GetBytes(address+VehicleGatherImage.BoncaTameValidatorRva)).Replace("-","")));
  Patches.Add(new Patch(0x53fb1,"e816680400",BitConverter.ToString(CallHook(0x53fb1,address+VehicleGatherImage.BoncaTameChanceRva,5)).Replace("-","")));
  // Balance batch 1: +15 HP for every hero/special-character definition.
  // The four racial leaders (including The Minister) are role 1, not heroes.
  Patches.Add(new Patch(0xb3c38+52*32+1,"3c00","4b00"));Patches.Add(new Patch(0xb3c38+53*32+1,"5000","5f00"));Patches.Add(new Patch(0xb3c38+54*32+1,"2c01","3b01"));
  Patches.Add(new Patch(0xb3c38+55*32+1,"4100","5000"));Patches.Add(new Patch(0xb3c38+56*32+1,"3c00","4b00"));Patches.Add(new Patch(0xb3c38+57*32+1,"5500","6400"));
  Patches.Add(new Patch(0xb3c38+58*32+1,"4100","5000"));Patches.Add(new Patch(0xb3c38+59*32+1,"3700","4600"));Patches.Add(new Patch(0xb3c38+60*32+1,"e803","f703"));
  Patches.Add(new Patch(0xb3c38+61*32+1,"5f00","6e00"));Patches.Add(new Patch(0xb3c38+62*32+1,"4600","5500"));Patches.Add(new Patch(0xb3c38+63*32+1,"6400","7300"));
  Patches.Add(new Patch(0xb3c38+64*32+1,"1e00","2d00"));Patches.Add(new Patch(0xb3c38+65*32+1,"1e00","2d00"));Patches.Add(new Patch(0xb3c38+66*32+1,"3c00","4b00"));
  // Balance batch 4: reduce all four transformed War Machine speed ratings by 2.
  Patches.Add(new Patch(0xb3c38+67*32+3,"0a","08"));Patches.Add(new Patch(0xb3c38+68*32+3,"07","05"));Patches.Add(new Patch(0xb3c38+69*32+3,"06","04"));Patches.Add(new Patch(0xb3c38+70*32+3,"09","07"));
  // Balance batch 5: Shama'Li Defender becomes melee-only; Grand Master keeps its native ranged attack.
  // Five fewer recovery ticks improves both units' melee cadence.
  Patches.Add(new Patch(0xb3c38+47*32+10,"19","14"));
  Patches.Add(new Patch(0xb3c38+48*32+7,"010a00","000000"));Patches.Add(new Patch(0xb3c38+48*32+10,"19","14"));
  // Balance batch 6: Herdmaster (formerly Cavalier) new base definition.
  Patches.Add(new Patch(0xb3c38+45*32+1,"3700","5a00"));Patches.Add(new Patch(0xb3c38+45*32+3,"0a","06"));Patches.Add(new Patch(0xb3c38+45*32+4,"03","05"));
  Patches.Add(new Patch(0xb3c38+45*32+15,"05","07"));Patches.Add(new Patch(0xb3c38+45*32+23,"2003","9808"));
  // Obblinox Sorceror and Warlock receive +10 maximum HP.
  Patches.Add(new Patch(0xb3c38+30*32+1,"3c00","4600"));Patches.Add(new Patch(0xb3c38+31*32+1,"4600","5000"));
  // Balance batch 7: Biker sight and hiring cost; its death burst is in the
  // native damage hook and applies 5-9 damage to adjacent living units.
  Patches.Add(new Patch(0xb3c38+25*32+15,"04","05"));Patches.Add(new Patch(0xb3c38+25*32+23,"2003","e803"));
  // Balance batch 8: Templar is also melee-only, with 15 recovery ticks.
  // Defender's matching values were already applied in batch 5.
  Patches.Add(new Patch(0xb3c38+49*32+7,"010c00","000000"));Patches.Add(new Patch(0xb3c38+49*32+10,"14","0f"));
  // Balance batch 9: Eaggra Squires and Knights use melee attacks only.
  // Native normal attacks use reach for the strike distance check. Reach 1
  // preserves adjacent melee; the separate ranged damage entries stay zero.
  Patches.Add(new Patch(0xb3c38+38*32+7,"010c00","000000"));
  Patches.Add(new Patch(0xb3c38+39*32+7,"010c00","000000"));
  Patches.Add(new Patch(0xb3c38+38*32+13,"05","01"));
  Patches.Add(new Patch(0xb3c38+39*32+13,"06","01"));
  Patches.Add(new Patch(0xb3c38+48*32+13,"03","01"));
  Patches.Add(new Patch(0xb3c38+49*32+13,"04","01"));
  // Balance batch 10: requested movement ratings for Squire, Knight, Rover
  // and Biker. Cruiser uses the separate vehicle definition table below.
  // The offsets below target the original game data values.
  Patches.Add(new Patch(0xb3c38+38*32+3,"06","07"));
  Patches.Add(new Patch(0xb3c38+39*32+3,"07","08"));
  Patches.Add(new Patch(0xb3c38+15*32+3,"0a","0b"));
  Patches.Add(new Patch(0xb3c38+25*32+3,"0a","09"));
  Patches.Add(new Patch(0xb4804+2*28+2,"0a","0b")); // Cruiser speed +1.
  // Balance batch 11: Fiery Bolt scans a 7x7 tile area, and Personal Vision
  // Quest retains its buffs without restoring the target's hit points.
  Patches.Add(new Patch(0x52c33,"02","03"));Patches.Add(new Patch(0x52c3b,"fe","fd"));
  Patches.Add(new Patch(0x52c3e,"fe","fd"));Patches.Add(new Patch(0x52c41,"02","03"));
  Patches.Add(new Patch(0x54af5,"668914c5b0a74e00","9090909090909090"));
  // Obblinox Veteran movement speed: 6 -> 7.
  Patches.Add(new Patch(0xb3c38+28*32+3,"06","07"));
  // Accuracy is shared by melee and ranged attacks for these three units;
  // their evasion/dodge is applied to attacks against them in the hit hook.
  Patches.Add(new Patch(0xb3c38+16*32+11,"00","14"));
  Patches.Add(new Patch(0xb3c38+17*32+11,"01","19"));
  Patches.Add(new Patch(0xb3c38+37*32+11,"00","0a"));
  // Native hit calculation adds the attacker's +11 Accuracy and subtracts the target's +12 Evasion.
  Patches.Add(new Patch(0xb3c38+16*32+12,"01","0a"));
  Patches.Add(new Patch(0xb3c38+17*32+12,"01","0f"));
  Patches.Add(new Patch(0xb3c38+48*32+12,"02","0f"));
  Patches.Add(new Patch(0xb3c38+49*32+12,"02","14"));
  // Forest movement uses a replacement for the native terrain-speed helper.
  // Non-Eaggra units lose two speed points in forests; Eaggra retain immunity
  // except Grenadiers, matching the existing race rule.
  Patches.Add(new Patch(0x7daa8,"535231db6689c3",BitConverter.ToString(JumpHook(0x7daa8,address+VehicleGatherImage.ForestSpeedRva,7)).Replace("-","")));
  // Obblinox health regeneration is handled by HealthRegenerationTick;
  // leave the native definition bytes (including mana regeneration) unchanged.
  // Basic and advanced Scouts/Warriors need no research; advanced unit counts remain in byte +25.
  foreach(int type in new[]{17,19,27,39,47,48,49})Patches.Add(new Patch(0xb3c38+type*32+26,type==17||type==39||type==47?"0100":type==19||type==27||type==48?"0200":"0400","0000"));
  Patches.Add(new Patch(0xb4514,"10400000","40000000")); // Elemental: Temple replaces old building/unit dependency mask.
  Patches.Add(new Patch(0x513bc,"53515689c3",BitConverter.ToString(JumpHook(0x513bc,address+VehicleGatherImage.ElementalTransformRva,5)).Replace("-","")));
  Patches.Add(new Patch(0x8c0ef,"e85057f9ff",BitConverter.ToString(CallHook(0x8c0ef,address+VehicleGatherImage.RacialResearchPriceRva,5)).Replace("-","")));

  Patches.Add(new Patch(0x500b0,"51565583ec04",BitConverter.ToString(JumpHook(0x500b0,address+VehicleGatherImage.RacialResearchRva,6)).Replace("-","")));
  Patches.Add(new Patch(0x7a32c,"5351565755",BitConverter.ToString(JumpHook(0x7a32c,address+VehicleGatherImage.ReplayEligibilityRva,5)).Replace("-","")));
  Patches.Add(new Patch(0x74cb4,"5351565755",BitConverter.ToString(JumpHook(0x74cb4,address+VehicleGatherImage.ReplayQueueRva,5)).Replace("-","")));
  Patches.Add(new Patch(0x75527,"e85cf3ffff",BitConverter.ToString(CallHook(0x75527,address+VehicleGatherImage.AiPromotionFacilityRva,5)).Replace("-","")));
  Patches.Add(new Patch(0x75597,"e8bcf4ffff",BitConverter.ToString(CallHook(0x75597,address+VehicleGatherImage.AiPromotionSiteRva,5)).Replace("-","")));
  Patches.Add(new Patch(0x1365e,"8b0485002a4c0003049a",BitConverter.ToString(CallHook(0x1365e,address+VehicleGatherImage.HallRawResourceRva,10)).Replace("-","")));
  Patches.Add(new Patch(0x6a6d2,"e8a1feffff",BitConverter.ToString(CallHook(0x6a6d2,address+VehicleGatherImage.HallPortraitRva,5)).Replace("-","")));
  Patches.Add(new Patch(0x175f2,"e859880200",BitConverter.ToString(CallHook(0x175f2,address+VehicleGatherImage.PreciseHitpointsRva,5)).Replace("-","")));
  Patches.Add(new Patch(0x306d0,"5351565755",BitConverter.ToString(JumpHook(0x306d0,address+VehicleGatherImage.CompletionRunRva,5)).Replace("-","")));
  Patches.Add(new Patch(0x699d4,"5351525689c3",BitConverter.ToString(JumpHook(0x699d4,address+VehicleGatherImage.CarryCycleRva,6)).Replace("-","")));
  Patches.Add(new Patch(0x55674,"5156575583ec10",BitConverter.ToString(JumpHook(0x55674,address+VehicleGatherImage.InsightLearningRva,7)).Replace("-","")));
  Patches.Add(new Patch(0x13a98,"56576aff6a00",BitConverter.ToString(JumpHook(0x13a98,address+VehicleGatherImage.InsightIconRva,6)).Replace("-","")));
  Patches.Add(new Patch(0xb6520,"55","14"));
  Patches.Add(new Patch(0xb63cc,"55","14"));
  Patches.Add(new Patch(0xb41aa,"00","14"));
  Patches.Add(new Patch(0xb41ca,"00","14"));
  Patches.Add(new Patch(0xb41ea,"00","14"));
  Patches.Add(new Patch(0xb420a,"00","14"));
  Patches.Add(new Patch(0xb424a,"00","14"));
  Patches.Add(new Patch(0xb426a,"00","14"));
  Patches.Add(new Patch(0xb43ca,"00","14"));
  Patches.Add(new Patch(0xb450a,"00","14"));
  Patches.Add(new Patch(0x4aacc,"5156575589d1",BitConverter.ToString(JumpHook(0x4aacc,address+VehicleGatherImage.ConstructionFacilityRva,6)).Replace("-","")));Patches.Add(new Patch(0x4ae20,"5d5f5e59c3",BitConverter.ToString(JumpHook(0x4ae20,address+VehicleGatherImage.ConstructionFacilityPostRva,5)).Replace("-","")));Patches.Add(new Patch(0x4ae3e,"5d5f5e59c3",BitConverter.ToString(JumpHook(0x4ae3e,address+VehicleGatherImage.ConstructionFacilityPostRva,5)).Replace("-","")));
  Patches.Add(new Patch(0x36d4c,"56575583ec0c",BitConverter.ToString(JumpHook(0x36d4c,address+VehicleGatherImage.ConstructionTaskRva,6)).Replace("-","")));
  // Requested balance tables: Obblinox Dormitory 450R; Obblinox spell research 900R;
  // Landmine 320R; all solid walls 25R; Paved Roads 25R; Rock Roads 15R.
  Patches.Add(new Patch(0xb5f1a,"5802","c201"));
  Patches.Add(new Patch(0xb61c2,"d007","8403"));
  Patches.Add(new Patch(0xb62a8,"5802","4001"));
  Patches.Add(new Patch(0xb62b0,"3c00320023003200","1900190019001900"));
  Patches.Add(new Patch(0xb62c4,"55004b003c004b00","1900190019001900"));
  Patches.Add(new Patch(0xb62ce,"3200280023003200","0f000f000f000f00"));
  // War College, Tech Facility and Arcanery: -500 resources in every racial definition.
  Patches.Add(new Patch(0xb5ea2,"d007","dc05"));
  Patches.Add(new Patch(0xb5eba,"d606","e204"));
  Patches.Add(new Patch(0xb5ed2,"d007","dc05"));
  Patches.Add(new Patch(0xb5f32,"d007","dc05"));
  Patches.Add(new Patch(0xb5f4a,"d606","e204"));
  Patches.Add(new Patch(0xb5f62,"b80b","c409"));
  Patches.Add(new Patch(0xb5fc2,"d007","dc05"));
  Patches.Add(new Patch(0xb5fda,"dc05","e803"));
  Patches.Add(new Patch(0xb5ff2,"ca08","d606"));
  Patches.Add(new Patch(0xb6052,"d007","dc05"));
  Patches.Add(new Patch(0xb606a,"d606","e204"));
  Patches.Add(new Patch(0xb6082,"ca08","d606"));
  Patches.Add(new Patch(0x14eec,"5356575583ec40",BitConverter.ToString(JumpHook(0x14eec,address+VehicleGatherImage.ReplayWindowRva,7)).Replace("-","")));
  // Actual racial construction prices, not only the hover text: solid wall +10R.
  Patches.Add(new Patch(0xb62ba,"7d0064004b006400","46003c002d003c00"));
  // Ownership-aware forcefield collision; keep native terrain and other objects intact.
  Patches.Add(new Patch(0x25568,"5156575583ec18",BitConverter.ToString(JumpHook(0x25568,address+VehicleGatherImage.ForcefieldStepRva,7)).Replace("-","")));
  // Limit Shama'Li to one living Guru per clan in human and AI training availability.
  // Give Rover Cruiser-like land and water movement while preserving Foul Fess Waterborn behavior.
  Patches.Add(new Patch(0x2562c,"80baa0445000047530bb01000000eb29",BitConverter.ToString(JumpHook(0x2562c,address+VehicleGatherImage.RoverMovementClassRva,16)).Replace("-","")));
  Patches.Add(new Patch(0x3cae4,"56575583ec1c",BitConverter.ToString(JumpHook(0x3cae4,address+VehicleGatherImage.ForcefieldVehicleRva,6)).Replace("-","")));
  Patches.Add(new Patch(0x397e1,"e866120200","31c0909090"));
  Patches.Add(new Patch(0x3eb06,"e841bf0100","31c0909090"));
  Patches.Add(new Patch(0x5aa4c,"56575583ec1c",BitConverter.ToString(JumpHook(0x5aa4c,address+VehicleGatherImage.ReplayDamageRva,6)).Replace("-","")));
  byte[] fireCall=JumpHook(0x52cf3,address+VehicleGatherImage.FieryDamageRva,5);fireCall[0]=0xe8;
  Patches.Add(new Patch(0x52cf3,"e8547d0000",BitConverter.ToString(fireCall).Replace("-","")));
  Patches.Add(new Patch(0x5ab56,"807e01080f85cd0d0000",BitConverter.ToString(JumpHook(0x5ab56,address+VehicleGatherImage.BikerDamageSourceRva,10)).Replace("-","")));
  Patches.Add(new Patch(0x29a3a,"f7fe428d040a01d8",BitConverter.ToString(JumpHook(0x29a3a,address+VehicleGatherImage.RandomRangeRva,8)).Replace("-","")));
  Patches.Add(new Patch(0x29654,"e8677effff",BitConverter.ToString(CallHook(0x29654,address+VehicleGatherImage.MinimapBuildingRva,5)).Replace("-","")));
  Patches.Add(new Patch(0x1741a,"e8bd890200",BitConverter.ToString(CallHook(0x1741a,address+VehicleGatherImage.PreciseMeleeRva,5)).Replace("-","")));
  Patches.Add(new Patch(0x1745f,"e878890200",BitConverter.ToString(CallHook(0x1745f,address+VehicleGatherImage.PreciseRangedRva,5)).Replace("-","")));
  Patches.Add(new Patch(0x1749e,"e839890200",BitConverter.ToString(CallHook(0x1749e,address+VehicleGatherImage.PreciseArmorRva,5)).Replace("-","")));
  Patches.Add(new Patch(0x17592,"e845880200",BitConverter.ToString(CallHook(0x17592,address+VehicleGatherImage.PreciseStealthRva,5)).Replace("-","")));
  Patches.Add(new Patch(0x8c1bc,"31c0668b45f8",BitConverter.ToString(JumpHook(0x8c1bc,address+VehicleGatherImage.HeroRejectRva,6)).Replace("-","")));
  Patches.Add(new Patch(0x56681,"6683bd904154000a7d08","90909090909090909090"));
  Patches.Add(new Patch(0x56c32,"6685db7415",BitConverter.ToString(JumpHook(0x56c32,address+VehicleGatherImage.HelperHireRva,5)).Replace("-","")));
  Patches.Add(new Patch(0x56839,"8b04248b5c2408",BitConverter.ToString(JumpHook(0x56839,address+VehicleGatherImage.HelperRecruitRva,7)).Replace("-","")));
  Patches.Add(new Patch(0x562e8,"53515289c2",BitConverter.ToString(JumpHook(0x562e8,address+VehicleGatherImage.HeroInnAvailableRva,5)).Replace("-","")));
  Patches.Add(new Patch(0x5654b,"803d2e344b0001",BitConverter.ToString(JumpHook(0x5654b,address+VehicleGatherImage.HeroCampaignGateRva,7)).Replace("-","")));
  Patches.Add(new Patch(0x4442c,"5351525657",BitConverter.ToString(JumpHook(0x4442c,address+VehicleGatherImage.BuildingOverlayRva,5)).Replace("-","")));
  Patches.Add(new Patch(0x2048c,"56575589e583ec2c",BitConverter.ToString(JumpHook(0x2048c,address+VehicleGatherImage.InnProgressRva,8)).Replace("-","")));
  Patches.Add(new Patch(0x7adac,"535289c389da",BitConverter.ToString(JumpHook(0x7adac,address+VehicleGatherImage.GroupAssignRva,6)).Replace("-","")));
  Patches.Add(new Patch(0x7aeb1,"e8b66afaff",BitConverter.ToString(CallHook(0x7aeb1,address+VehicleGatherImage.GroupCenterRva,5)).Replace("-","")));
  Patches.Add(new Patch(0x2ec0a,"e819d40100",BitConverter.ToString(CallHook(0x2ec0a,address+VehicleGatherImage.BuildingConstructionRva,5)).Replace("-","")));
  Patches.Add(new Patch(0x2f077,"e8accf0100",BitConverter.ToString(CallHook(0x2f077,address+VehicleGatherImage.BuildingConstructionRva,5)).Replace("-","")));
  Patches.Add(new Patch(0x35196,"31d2668b11",BitConverter.ToString(JumpHook(0x35196,address+VehicleGatherImage.CrystalFirstRva,5)).Replace("-","")));
  Patches.Add(new Patch(0x3553e,"31d2668b11",BitConverter.ToString(JumpHook(0x3553e,address+VehicleGatherImage.CrystalSecondRva,5)).Replace("-","")));
  Patches.Add(new Patch(0x35b7e,"31d2668b11",BitConverter.ToString(JumpHook(0x35b7e,address+VehicleGatherImage.CrystalAltFirstRva,5)).Replace("-","")));
  Patches.Add(new Patch(0x35eed,"31d2668b11",BitConverter.ToString(JumpHook(0x35eed,address+VehicleGatherImage.CrystalAltSecondRva,5)).Replace("-","")));
  Patches.Add(new Patch(0x48ac6,"b801000000",BitConverter.ToString(JumpHook(0x48ac6,address+VehicleGatherImage.LastStandSaveRva,5)).Replace("-","")));
  Patches.Add(new Patch(0x48c24,"b801000000",BitConverter.ToString(JumpHook(0x48c24,address+VehicleGatherImage.LastStandAutoSaveRva,5)).Replace("-","")));
  Patches.Add(new Patch(0x44478,"565789c789d6",BitConverter.ToString(JumpHook(0x44478,address+VehicleGatherImage.ColourSpriteRva,6)).Replace("-","")));
  // Unit removal also sends local leader defeat directly, outside the victory predicate.
  Patches.Add(new Patch(0x2c1da,"e8a5e40500",BitConverter.ToString(CallHook(0x2c1da,address+VehicleGatherImage.GoalLeaderLossRva,5)).Replace("-","")));
  Patches.Add(new Patch(0x59d48,"5351525689c2",BitConverter.ToString(JumpHook(0x59d48,address+VehicleGatherImage.GoalVictoryRva,6)).Replace("-","")));
  Patches.Add(new Patch(0x5994c,"535152565755",BitConverter.ToString(JumpHook(0x5994c,address+VehicleGatherImage.LastStandVictoryRva,6)).Replace("-","")));
  Patches.Add(new Patch(0x86ba8,"535152565755",BitConverter.ToString(JumpHook(0x86ba8,address+VehicleGatherImage.CommunityScanRva,6)).Replace("-","")));
  Patches.Add(new Patch(0x86e24,"5351525657",BitConverter.ToString(JumpHook(0x86e24,address+VehicleGatherImage.CommunityReadRva,5)).Replace("-","")));
  Patches.Add(new Patch(0x86e93,"89e0506a00",BitConverter.ToString(JumpHook(0x86e93,address+VehicleGatherImage.CommunityPathRva,5)).Replace("-","")));

  Patches.Add(new Patch(0x8807c,"5351525657",BitConverter.ToString(JumpHook(0x8807c,address+VehicleGatherImage.ScenarioMapListRva,5)).Replace("-","")));
  Patches.Add(new Patch(0x87a88,"535152565755",BitConverter.ToString(JumpHook(0x87a88,address+VehicleGatherImage.ScenarioRaceRva,6)).Replace("-","")));
  Patches.Add(new Patch(0x86687,"2eff1570046200",BitConverter.ToString(CallHook(0x86687,address+VehicleGatherImage.SetupWizardRva,7)).Replace("-","")));
  Patches.Add(new Patch(0x884c0,"535657558b6c2414",BitConverter.ToString(JumpHook(0x884c0,address+VehicleGatherImage.ScenarioDialogRva,8)).Replace("-","")));
  Patches.Add(new Patch(0x3c008,"53515689c1",BitConverter.ToString(JumpHook(0x3c008,address+VehicleGatherImage.BoardRva,5)).Replace("-","")));
  Patches.Add(new Patch(0x3d234,"56575583ec14",BitConverter.ToString(JumpHook(0x3d234,address+VehicleGatherImage.UnloadRva,6)).Replace("-","")));
  Patches.Add(new Patch(0x3bebc,"5351525657",BitConverter.ToString(JumpHook(0x3bebc,address+VehicleGatherImage.PassengerCleanupRva,5)).Replace("-","")));
  Patches.Add(new Patch(0x3c5f4,"53515289c2",BitConverter.ToString(JumpHook(0x3c5f4,address+VehicleGatherImage.ContainingVehicleRva,5)).Replace("-","")));
  Patches.Add(new Patch(0x3d3e2,"8b1c2430e4",BitConverter.ToString(JumpHook(0x3d3e2,address+VehicleGatherImage.UnloadPresenceRva,5)).Replace("-","")));
  Patches.Add(new Patch(0x17f22,"b932000000",BitConverter.ToString(JumpHook(0x17f22,address+VehicleGatherImage.CargoListRva,5)).Replace("-","")));
  Patches.Add(new Patch(0x58e2f,"668b9a0c984e00",BitConverter.ToString(JumpHook(0x58e2f,address+VehicleGatherImage.ScenarioCountRva,7)).Replace("-","")));
  Patches.Add(new Patch(0x58f12,"668b9a0c984e00",BitConverter.ToString(JumpHook(0x58f12,address+VehicleGatherImage.ScenarioLoadARva,7)).Replace("-","")));
  Patches.Add(new Patch(0x58f4a,"668b9a0c984e00",BitConverter.ToString(JumpHook(0x58f4a,address+VehicleGatherImage.ScenarioLoadBRva,7)).Replace("-","")));
  Patches.Add(new Patch(0x94d7a,"668bbc2b0c984e00",BitConverter.ToString(JumpHook(0x94d7a,address+VehicleGatherImage.ScriptPassengerRva,8)).Replace("-","")));
  Patches.Add(new Patch(0x5876d,"668b700c6685f6",BitConverter.ToString(JumpHook(0x5876d,address+VehicleGatherImage.PassengerExistsRva,7)).Replace("-","")));
  Patches.Add(new Patch(0x5a8d4,"668b430c6bc07c",BitConverter.ToString(JumpHook(0x5a8d4,address+VehicleGatherImage.DeathPassengerRva,7)).Replace("-","")));
  Patches.Add(new Patch(0x5a8cb,"66837b0c00",BitConverter.ToString(JumpHook(0x5a8cb,address+VehicleGatherImage.DeathPresenceRva,5)).Replace("-","")));
  Patches.Add(new Patch(0x58e2a,"83c608","83c60a"));
  Patches.Add(new Patch(0x58f0d,"83c608","83c60a"));
  Patches.Add(new Patch(0x58789,"83fa04","83fa05"));
  Patches.Add(new Patch(0x94de5,"83fe04","83fe05"));
  Patches.Add(new Patch(0x5a8c8,"8d4d08","8d4d0a"));
  Patches.Add(new Patch(0x8a684,"56575589e583ec68",BitConverter.ToString(JumpHook(0x8a684,address+VehicleGatherImage.ActionRva,8)).Replace("-","")));
  Patches.Add(new Patch(0x295bc,"e897d9ffff",BitConverter.ToString(CallHook(0x295bc,address+VehicleGatherImage.TickRva,5)).Replace("-","")));
  Patches.Add(new Patch(0x17f54,"89fa81e2ffff0000",BitConverter.ToString(JumpHook(0x17f54,address+VehicleGatherImage.CargoNameRva,8)).Replace("-","")));
  Patches.Add(new Patch(0x68abb,"e874610000",BitConverter.ToString(CallHook(0x68abb,address+VehicleGatherImage.MainMenuLoadRva,5)).Replace("-","")));
  Patches.Add(new Patch(0x48de5,"b801000000",BitConverter.ToString(JumpHook(0x48de5,address+VehicleGatherImage.LoadSelectionRva,5)).Replace("-","")));
  Patches.Add(new Patch(0x1f448,"891d30255400",BitConverter.ToString(JumpHook(0x1f448,address+VehicleGatherImage.ResetRva,6)).Replace("-","")));
  Patches.Add(new Patch(0x4ce00,"535156575583ec24",BitConverter.ToString(JumpHook(0x4ce00,address+VehicleGatherImage.MaskRva,8)).Replace("-","")));
  vehicleGatherSites.Clear();for(int n=gatheringStart;n<Patches.Count;++n)vehicleGatherSites.Add(Patches[n].Rva);
 }

 static void Launch(string path, byte[] map){

  ConfigureHotkeys(map);Patches.Add(new Patch(0xb650e,"0a","0c"));Patches.Add(new Patch(0x54670,"0a","08"));ConfigureSavePicker();ConfigureDoubleClick();ConfigureControlGroups();ConfigureUnitHp();ConfigureSoloScenarios();ConfigureDragSelection();ConfigureSharedVision();ConfigureGroupStop();

  if(Process.GetProcessesByName("WW").Length>0)throw new Exception("War Wind is already running. Close it before starting another session.");

  StartupInfo si=new StartupInfo();si.cb=Marshal.SizeOf(si);ProcessInfo pi;

  // Media files stay beside this launcher. The existing display add-on
  // loads normally through DirectSound; no secondary DLL bootstrap is injected.
  Environment.SetEnvironmentVariable("CMDPAUSE_HD_VIDEO_ROOT",Path.Combine(AppDomain.CurrentDomain.BaseDirectory,@"Source\Videos"));
  if(!CreateProcess(path,new StringBuilder("\""+path+"\""),IntPtr.Zero,IntPtr.Zero,false,4,IntPtr.Zero,Path.GetDirectoryName(path),ref si,out pi))throw Error("Cannot start War Wind");

  bool resumed=false;

  try{

   BasicInfo info=new BasicInfo();int returned;

   if(NtQueryInformationProcess(pi.process,0,ref info,Marshal.SizeOf(info),out returned)!=0)throw new Exception("Cannot inspect the new game process.");

   int imageBase=BitConverter.ToInt32(Read(pi.process,info.peb.ToInt32()+8,4),0);

   if(imageBase!=0x400000)throw new Exception("War Wind loaded at an unsupported address (0x"+imageBase.ToString("X8")+"). Close the game and try again.");

   ConfigureLandRoutes(0);ConfigureVehicleGather(0);

   foreach(var patch in Patches){byte[] actual=Read(pi.process,imageBase+patch.Rva,patch.Before.Length);if(!actual.SequenceEqual(patch.Before))throw new Exception("The game code differs at address 0x"+(imageBase+patch.Rva).ToString("X8")+". Expected: "+BitConverter.ToString(patch.Before)+". Found: "+BitConverter.ToString(actual)+". No patch was applied.");}

   IntPtr allocation=VirtualAllocEx(pi.process,new IntPtr(0x650000),(UIntPtr)65536,0x3000,0x40);

   if(allocation!=new IntPtr(0x650000))throw new Exception("The tactical pause memory location is unavailable. Close the game and try again.");

   // Allocate a relocatable routing image; no extra installation or DLL is needed.
   IntPtr routes=VirtualAllocEx(pi.process,IntPtr.Zero,(UIntPtr)LandRoutesImage.Size,0x3000,0x40);
   if(routes==IntPtr.Zero)throw Error("Cannot allocate land-routing memory");
   int routeAddress=routes.ToInt32();
   Write(pi.process,routeAddress,LandRoutesImage.Build(routeAddress));
   Patches.RemoveAll(p=>p.Rva==0x43b78||p.Rva==0x433ac);ConfigureLandRoutes(routeAddress);
   IntPtr gathering=VirtualAllocEx(pi.process,IntPtr.Zero,(UIntPtr)(VehicleGatherImage.Size+CampaignPortraitCode(0).Length),0x3000,0x40);
   if(gathering==IntPtr.Zero)throw Error("Cannot allocate experimental gathering memory");
   int gatheringAddress=gathering.ToInt32();Write(pi.process,gatheringAddress,VehicleGatherImage.Build(gatheringAddress));
   int portraitAddress=gatheringAddress+VehicleGatherImage.Size;Write(pi.process,portraitAddress,CampaignPortraitCode(portraitAddress));
   Write(pi.process,0x65205c,BitConverter.GetBytes(ReadPreciseStats()?1:0));
   Write(pi.process,0x652060,BitConverter.GetBytes(gatheringAddress+VehicleGatherImage.AutocastRva));
   Write(pi.process,0x652054,BitConverter.GetBytes(gatheringAddress+VehicleGatherImage.AiDiagnosticsRva));
   Write(pi.process,0x652044,BitConverter.GetBytes(gatheringAddress+VehicleGatherImage.GroupKeyRva));
   Write(pi.process,0x652040,BitConverter.GetBytes(gatheringAddress+VehicleGatherImage.UnitProgressRva));
   Write(pi.process,0x65203c,BitConverter.GetBytes(gatheringAddress+VehicleGatherImage.ConvoyHudRva));
   Write(pi.process,0x652038,BitConverter.GetBytes(gatheringAddress+VehicleGatherImage.AllyRequestsRva));
   Write(pi.process,0x652080,System.Text.Encoding.ASCII.GetBytes("BID1"+GraphicsInstaller.Hash(System.Reflection.Assembly.GetExecutingAssembly().Location)));
   Write(pi.process,0x652068,BitConverter.GetBytes(gatheringAddress+VehicleGatherImage.ReplayWindowRva));
   Write(pi.process,0x652034,BitConverter.GetBytes(gatheringAddress+VehicleGatherImage.ReplayControlRva));
   Write(pi.process,0x65202c,BitConverter.GetBytes(gatheringAddress+VehicleGatherImage.CommunityCatalogRva));
   byte[] community=CommunityMaps.CatalogAll();
   if(community.Length>4){IntPtr catalog=VirtualAllocEx(pi.process,IntPtr.Zero,(UIntPtr)community.Length,0x3000,0x04);if(catalog==IntPtr.Zero)throw Error("Cannot prepare community maps");Write(pi.process,catalog.ToInt32(),community);Write(pi.process,gatheringAddress+VehicleGatherImage.CommunityCatalogRva,BitConverter.GetBytes(catalog.ToInt32()));}

  Patches.RemoveAll(p=>p.Rva==0x2ec0a||p.Rva==0x2f077||p.Rva==0x44478||p.Rva==0x59d48||p.Rva==0x5994c||p.Rva==0x48ac6||p.Rva==0x48c24||p.Rva==0x35196||p.Rva==0x3553e||p.Rva==0x35b7e||p.Rva==0x35eed||p.Rva==0x86687||p.Rva==0x884c0||p.Rva==0x48de5||p.Rva==0x8a684||p.Rva==0x295bc||p.Rva==0x17f54||p.Rva==0x1f448||p.Rva==0x4ce00||p.Rva==0x3c008||p.Rva==0x3d234||p.Rva==0x3bebc||p.Rva==0x3c5f4||p.Rva==0x3d3e2||p.Rva==0x17f22||p.Rva==0x58e2f||p.Rva==0x58f12||p.Rva==0x58f4a||p.Rva==0x94d7a||p.Rva==0x5876d||p.Rva==0x5a8d4||p.Rva==0x5a8cb||p.Rva==0x58e2a||p.Rva==0x58f0d||p.Rva==0x58789||p.Rva==0x94de5||p.Rva==0x5a8c8||p.Rva==0xb64a3||p.Rva==0xb64a6||p.Rva==0xb64aa);ConfigureVehicleGather(gatheringAddress);

   Write(pi.process,0x65e400,GatherSearchCode);Write(pi.process,0x65e100,PausedSpellsCode);Write(pi.process,0x65e000,MineVisibilityCode);Write(pi.process,0x65d000,DragSelectionCode);Write(pi.process,0x650000,Payload);Write(pi.process,0x65c100,PauseEligibilityCode);Write(pi.process,0x651000,SavePickerCode);Write(pi.process,0x656000,DoubleClickCode);Write(pi.process,0x658000,ControlGroupsCode);Write(pi.process,0x65a000,UnitHpCode);Write(pi.process,0x659000,new byte[]{1});Write(pi.process,0x65b000,SoloScenarioCode);Write(pi.process,0x65b8c0,HeroBioUpgradeCode);

   Write(pi.process,0x650004,AbsoluteJumpHook(0x650004,gatheringAddress+VehicleGatherImage.GroupInputRva,5));
   Write(pi.process,0x65003e,AbsoluteJumpHook(0x65003e,gatheringAddress+VehicleGatherImage.ReplayPauseToggleRva,5));
   Write(pi.process,0x650056,AbsoluteJumpHook(0x650056,gatheringAddress+VehicleGatherImage.ReplayFrameRva,5));
   Write(pi.process,0x65f000,SharedVisionImage.Code);Write(pi.process,0x65f800,GroupStopCode);
   byte[] forward=ForwardMap(map);

   Write(pi.process,0x652048,BitConverter.GetBytes(0x4b485757));Write(pi.process,0x65204c,new byte[8]);Write(pi.process,0x650200,forward);Write(pi.process,0x650300,PollMap(map));Write(pi.process,0x650400,KeyHooks);

   foreach(var patch in Patches){uint old,unused;IntPtr address=new IntPtr(imageBase+patch.Rva);

    if(!VirtualProtectEx(pi.process,address,(UIntPtr)patch.After.Length,0x40,out old))throw Error("Cannot prepare a game code page");

    Write(pi.process,imageBase+patch.Rva,patch.After);

    if(!VirtualProtectEx(pi.process,address,(UIntPtr)patch.After.Length,old,out unused))throw Error("Cannot restore a game code page");

   }

   if(!FlushInstructionCache(pi.process,IntPtr.Zero,UIntPtr.Zero))throw Error("Cannot finish applying the patch");

   if(ResumeThread(pi.thread)==0xffffffff)throw Error("Cannot resume War Wind");

   resumed=true;

   using(var indicator=new PauseIndicator(pi.process,pi.processId,Path.GetDirectoryName(path)))Application.Run(indicator);

  }finally{if(!resumed)TerminateProcess(pi.process,1);CloseHandle(pi.thread);CloseHandle(pi.process);}

 }

 sealed class KeyChoice {

  public int Code; public string Name;

  public KeyChoice(int code,string name){Code=code;Name=name;}

  public override string ToString(){return Name;}

 }

 static readonly KeyChoice[] Choices=MakeChoices();

 static KeyChoice[] MakeChoices(){

  var codes=new List<int>{32,38,37,40,39,16,17,18,8,9,13,19,20,27,33,34,35,36,45,46};

  codes.AddRange(Enumerable.Range(48,10));codes.AddRange(Enumerable.Range(65,26));codes.AddRange(Enumerable.Range(96,16));codes.AddRange(Enumerable.Range(112,12));

  codes.AddRange(new[]{144,145,186,187,188,189,190,191,192,219,220,221,222,226});

  return codes.Distinct().Select(k=>new KeyChoice(k,KeyName(k))).ToArray();

 }

 static string KeyName(int k){
  if(k==0)return "Unassigned";

  if(k>=65&&k<=90)return ((char)k).ToString();if(k>=48&&k<=57)return ((char)k).ToString();

  if(k>=112&&k<=123)return "F"+(k-111);if(k>=96&&k<=105)return "Numpad "+(k-96);

  switch(k){case 8:return "Backspace";case 9:return "Tab";case 13:return "Enter";case 16:return "Shift";case 17:return "Ctrl";case 18:return "Alt";case 19:return "Pause / Break";case 20:return "Caps Lock";case 27:return "Escape";case 32:return "Space";case 33:return "Page Up";case 34:return "Page Down";case 35:return "End";case 36:return "Home";case 37:return "Left arrow";case 38:return "Up arrow";case 39:return "Right arrow";case 40:return "Down arrow";case 45:return "Insert";case 46:return "Delete";case 106:return "Numpad *";case 107:return "Numpad +";case 108:return "Numpad separator";case 109:return "Numpad -";case 110:return "Numpad decimal";case 111:return "Numpad /";case 144:return "Num Lock";case 145:return "Scroll Lock";case 186:return "OEM ; (layout dependent)";case 187:return "OEM + (layout dependent)";case 188:return "OEM , (layout dependent)";case 189:return "OEM - (layout dependent)";case 190:return "OEM . (layout dependent)";case 191:return "OEM / (layout dependent)";case 192:return "OEM ` (layout dependent)";case 219:return "OEM [ (layout dependent)";case 220:return "OEM backslash (layout dependent)";case 221:return "OEM ] (layout dependent)";case 222:return "OEM quote (layout dependent)";case 226:return "OEM extra key (layout dependent)";default:return "Key "+k;}

 }

 static bool ShowAction(int k){if(k==113||k==114||k==115||k==119||k==117||k==116)return true;return !(new[]{9,19,20,35,36,45,81,90,144}.Contains(k)||(k>=113&&k<=119)||(k>=96&&k<=111)||k>=186);}
 static IEnumerable<KeyChoice> OrderedActions(){
  int[] pinned={32,66,67,83,8,113,114,85,79,116,117,115,119,37,38,39,40};
  int[] modifiers={18,17,16};
  return pinned.Select(k=>Choices.First(c=>c.Code==k))
   .Concat(Choices.Where(c=>ShowAction(c.Code)&&!pinned.Contains(c.Code)&&!modifiers.Contains(c.Code)).OrderBy(c=>c.Code>=120&&c.Code<=123?"Inn":Purpose(c.Code),StringComparer.CurrentCultureIgnoreCase).ThenBy(c=>c.Code==73?0:1).ThenBy(c=>Purpose(c.Code),StringComparer.CurrentCultureIgnoreCase))
   .Concat(modifiers.Select(k=>Choices.First(c=>c.Code==k)));
 }

 static string Purpose(int k){if(k==113)return "Guard";if(k==114)return "Patrol";if(k==116)return "Jump to last alert";if(k==117)return "Toggle health bars";if(k==119)return "Toggle Grid-based hotkeys";if(k==115)return "Toggle groups numbers";if(k==69)return "Stealth";if(k==76)return "Land Vision";if(k==73)return "Inn";if(k==70)return "Fiery Bolt";if(k>=48&&k<=57)return KeyName(k);switch(k){case 112:return "Help";case 120:return "Normal Inn recruiting";case 121:return "War Inn recruiting";case 122:return "Balanced Inn recruiting";case 123:return "Heroes Inn recruiting";case 8:return "Select All Units On Screen";case 13:return "Open Chat";case 33:return "Page Up";case 34:return "Page Down";case 46:return "Delete";case 78:return "Nature's Voice";case 79:return "Forcefield / Round of Drinks";case 86:return "Vision";case 81:return "Q";case 88:return "Force Melee Attack";case 90:return "Z";case 77:return "Move";case 65:return "Attack";case 83:return "Stop";case 66:return "Build / Bridge";case 68:return "Drop";case 85:return "Unload / Cruiser";case 71:return "Group move / Barge";case 67:return "Cast spell";case 89:return "Battle Cry";case 72:return "Hire";case 80:return "Paved road";case 75:return "Truck";case 74:return "Jump";case 84:return "Treatment";case 87:return "Train Warrior";case 27:return "Options screen / Menu panel";case 32:return "Tactical pause";case 37:return "Camera left";case 38:return "Camera up";case 39:return "Camera right";case 40:return "Camera down";case 16:return "Shift modifier";case 17:return "Ctrl modifier";case 18:return "Alt modifier";default:return "Existing "+KeyName(k)+" actions";}}

 static byte[] PollMap(byte[] map){byte[] polling=(byte[])map.Clone();polling[32]=map[88];return polling;}

 static byte[] ForwardMap(byte[] map){CheckMap(map);byte[] forward=new byte[256];for(int i=1;i<256;i++)if(map[i]!=0)forward[map[i]]=(byte)i;return forward;}

 static byte[] DefaultMap(){return Enumerable.Range(0,256).Select(i=>(byte)i).ToArray();}

 static void CheckMap(byte[] m){if(m.Length!=256||m[0]!=0||m.Where(k=>k!=0).Distinct().Count()!=m.Count(k=>k!=0))throw new Exception("Hotkey settings contain duplicate or invalid keys.");}

 static void Assign(byte[] map,int original,int physical){if(original<=0||original>255||physical<0||physical>255)throw new Exception("Invalid key assignment.");int owner=physical==0?-1:Array.IndexOf(map,(byte)physical);byte previous=map[original];map[original]=(byte)physical;if(owner>0&&owner!=original)map[owner]=previous;CheckMap(map);}

 static string SettingsPath {get{return Path.Combine(Environment.GetFolderPath(Environment.SpecialFolder.LocalApplicationData),"WarWindTacticalPause","hotkeys.ini");}}

 static byte[] LoadMap(string path){var m=DefaultMap();if(!File.Exists(path)){Assign(m,116,86);Assign(m,119,116);return m;}

  foreach(string raw in File.ReadAllLines(path)){string line=raw.Trim();if(line.Length==0||line.StartsWith("#"))continue;var parts=line.Split('=');int a,b;if(parts.Length!=2||!Int32.TryParse(parts[0],out a)||!Int32.TryParse(parts[1],out b)||a<0||a>255||b<0||b>255)throw new Exception("Cannot read hotkeys.ini. Restore or remove the settings file to reset hotkeys.");m[a]=(byte)b;}CheckMap(m);if(!File.ReadAllLines(path).Any(line=>line.Trim()=="# force-melee-v1"))Assign(m,88,88);if(!File.ReadAllLines(path).Any(line=>line.Trim()=="# grid-label-toggle-v1"))Assign(m,119,116);return m;

 }

 static void SaveMap(string path,byte[] map){CheckMap(map);Directory.CreateDirectory(Path.GetDirectoryName(path));File.WriteAllLines(path,new[]{"# War Wind: Yavaun Unbound - original virtual key = assigned virtual key","# force-melee-v1","# grid-label-toggle-v1"}.Concat(Enumerable.Range(0,256).Where(i=>map[i]!=i).Select(i=>i+"="+map[i])).ToArray());}

 sealed class AboutDialog:Form {

  public AboutDialog(){

   Text="About War Wind: Yavaun Unbound";StartPosition=FormStartPosition.CenterParent;FormBorderStyle=FormBorderStyle.FixedDialog;

   MaximizeBox=false;MinimizeBox=false;ShowInTaskbar=false;ClientSize=new System.Drawing.Size(680,500);

   Font=new System.Drawing.Font("Segoe UI",10);BackColor=System.Drawing.Color.FromArgb(246,247,249);

   var layout=new TableLayoutPanel{Dock=DockStyle.Fill,Padding=new Padding(24),ColumnCount=1,RowCount=7};

   layout.RowStyles.Add(new RowStyle(SizeType.Absolute,42));layout.RowStyles.Add(new RowStyle(SizeType.Absolute,34));layout.RowStyles.Add(new RowStyle(SizeType.Absolute,26));layout.RowStyles.Add(new RowStyle(SizeType.Absolute,128));layout.RowStyles.Add(new RowStyle(SizeType.Absolute,26));layout.RowStyles.Add(new RowStyle(SizeType.Percent,100));layout.RowStyles.Add(new RowStyle(SizeType.Absolute,42));Controls.Add(layout);
   layout.Controls.Add(new Label{Text="War Wind: Yavaun Unbound",Dock=DockStyle.Fill,Font=new System.Drawing.Font("Segoe UI",17,System.Drawing.FontStyle.Bold)},0,0);

   layout.Controls.Add(new Label{Text="Created by Sloul Des Tucs",Dock=DockStyle.Fill},0,1);

   layout.Controls.Add(new Label{Text="Disclaimer",Dock=DockStyle.Fill,Font=new System.Drawing.Font("Segoe UI",10,System.Drawing.FontStyle.Bold)},0,2);

   layout.Controls.Add(new Label{Text="War Wind is published by SNEG. All game copyrights and trademarks belong to their respective owners.\n\nWar Wind: Yavaun Unbound is an unofficial fan-made mod created by Sloul Des Tucs. It is not affiliated with, endorsed by, or sponsored by SNEG or the game's rights holders.",Dock=DockStyle.Fill},0,3);

   layout.Controls.Add(new Label{Text="Credits",Dock=DockStyle.Fill,Font=new System.Drawing.Font("Segoe UI",10,System.Drawing.FontStyle.Bold)},0,4);
   layout.Controls.Add(new Label{Text="Includes contributions adapted from WarWind Artificial Remaster by Jean-Laurent Rouzies, and cnc-ddraw by FunkyFr3sh and contributors.\nDeveloped with assistance from OpenAI Codex.\nSee Readme.txt and the Licenses folder for full credits and licence notices.",Dock=DockStyle.Fill},0,5);
   var close=new Button{Text="Close",Width=100,Height=34,Anchor=AnchorStyles.Right|AnchorStyles.Bottom,DialogResult=DialogResult.OK};layout.Controls.Add(close,0,6);AcceptButton=close;CancelButton=close;

  }

 }

 sealed class GraphicsInstaller {

  internal static readonly string[] Files={"ddraw.dll","ddraw.ini","dsound.dll",@"CmdPauseGraphics\wwfx.hlsl",@"CmdPauseGraphics\wwfx-wide.hlsl",@"CmdPauseGraphics\feature-hires_720.wwp"};

  const string BackupName="CmdPauseGraphics-Backup";

  internal static string Backup(string root){return Path.Combine(root,BackupName);}

  internal static string Hash(string path){using(var sha=SHA256.Create())using(var stream=File.OpenRead(path))return BitConverter.ToString(sha.ComputeHash(stream)).Replace("-","");}

  internal static bool Installed(string root){return Directory.Exists(Backup(root));}

  static void CheckRoot(string root){

   Validate(Path.Combine(root,"WW.EXE"));

   foreach(var p in Process.GetProcessesByName("WW")){p.Dispose();throw new Exception("Close War Wind before installing or uninstalling Modern Graphics.");}

   if((File.GetAttributes(root)&FileAttributes.ReparsePoint)!=0)throw new Exception("Choose a game folder that is not a symbolic link.");

   foreach(string name in new[]{BackupName,"CmdPauseGraphics"}){string p=Path.Combine(root,name);if(Directory.Exists(p)&&(File.GetAttributes(p)&FileAttributes.ReparsePoint)!=0)throw new Exception("A graphics folder is a symbolic link. No changes were made.");}

   foreach(string name in Files){string p=Path.Combine(root,name);if(File.Exists(p)&&(File.GetAttributes(p)&FileAttributes.ReparsePoint)!=0)throw new Exception("A graphics file is a symbolic link. No changes were made.");}

  }

  sealed class Record {internal string Name,Original,Added;}

  static void Manifest(string root,List<Record> records,string state){

   var doc=new System.Xml.XmlDocument();var top=doc.CreateElement("CmdPauseGraphics");doc.AppendChild(top);top.SetAttribute("state",state);top.SetAttribute("version","1");

   foreach(var r in records){var item=doc.CreateElement("File");item.SetAttribute("name",r.Name);item.SetAttribute("original",r.Original);item.SetAttribute("installed",r.Added);top.AppendChild(item);}

   string path=Path.Combine(Backup(root),"manifest.xml");doc.Save(path+".tmp");if(File.Exists(path))File.Delete(path);File.Move(path+".tmp",path);

  }

  static List<Record> ReadManifest(string root){

   var doc=new System.Xml.XmlDocument();doc.XmlResolver=null;using(var reader=System.Xml.XmlReader.Create(Path.Combine(Backup(root),"manifest.xml"),new System.Xml.XmlReaderSettings{DtdProcessing=System.Xml.DtdProcessing.Prohibit,XmlResolver=null}))doc.Load(reader);var top=doc.DocumentElement;

   if(top.Name!="CmdPauseGraphics"||top.GetAttribute("version")!="1"||(top.ChildNodes.Count!=4&&top.ChildNodes.Count!=Files.Length))throw new Exception("The graphics backup manifest is invalid. Keep the backup folder for recovery.");

   var records=new List<Record>();for(int i=0;i<top.ChildNodes.Count;i++){var item=top.ChildNodes[i] as System.Xml.XmlElement;if(item==null||item.GetAttribute("name")!=Files[i])throw new Exception("Invalid graphics backup file list.");

    var r=new Record{Name=Files[i],Original=item.GetAttribute("original"),Added=item.GetAttribute("installed")};

    if((r.Original!="absent"&&!IsHash(r.Original))||!IsHash(r.Added))throw new Exception("Invalid graphics backup checksum.");records.Add(r);

   }return records;

  }

  static bool IsHash(string s){return s.Length==64&&s.All(c=>"0123456789ABCDEF".IndexOf(c)>=0);}

  static void Restore(string root,List<Record> records){

   foreach(var r in records){string dest=Path.Combine(root,r.Name),saved=Path.Combine(Backup(root),r.Name);

    if(r.Original=="absent"){if(File.Exists(dest))File.Delete(dest);}

    else if(!File.Exists(dest)||Hash(dest)!=r.Original){Directory.CreateDirectory(Path.GetDirectoryName(dest));File.Copy(saved,dest,true);}

   }

   string shaderFolder=Path.Combine(root,"CmdPauseGraphics");if(Directory.Exists(shaderFolder)&&!Directory.EnumerateFileSystemEntries(shaderFolder).Any())Directory.Delete(shaderFolder);

  }

  static void RemoveBackup(string root,List<Record> records){

   // Delete only the files created by this installer, never an arbitrary folder tree.

   foreach(var r in records){string saved=Path.Combine(Backup(root),r.Name);if(File.Exists(saved))File.Delete(saved);}

   string shaderFolder=Path.Combine(Backup(root),"CmdPauseGraphics");if(Directory.Exists(shaderFolder)&&!Directory.EnumerateFileSystemEntries(shaderFolder).Any())Directory.Delete(shaderFolder);

   foreach(string name in new[]{"manifest.xml","manifest.xml.tmp"}){string p=Path.Combine(Backup(root),name);if(File.Exists(p))File.Delete(p);}

   if(!Directory.EnumerateFileSystemEntries(Backup(root)).Any())Directory.Delete(Backup(root));

  }

  internal static void Install(string root,string assets){

   CheckRoot(root);if(Installed(root))throw new Exception("A Modern Graphics backup already exists. Uninstall the previous installation first.");

   foreach(string name in Files)if(!File.Exists(Path.Combine(assets,name)))throw new Exception("Modern Graphics files are missing. Extract the complete Yavaun Unbound ZIP before installing.");

   string proxy=Path.Combine(root,"dsound.dll");if(File.Exists(proxy)&&Hash(proxy)==Hash(Path.Combine(assets,"dsound.dll")))throw new Exception("Modern Graphics appears to have been installed manually. Restore your original graphics files from your manual backup first, then use this button.");

   var records=Files.Select(name=>new Record{Name=name,Original=File.Exists(Path.Combine(root,name))?Hash(Path.Combine(root,name)):"absent",Added=Hash(Path.Combine(assets,name))}).ToList();

   bool ready=false;Directory.CreateDirectory(Backup(root));try{

    foreach(var r in records)if(r.Original!="absent"){string saved=Path.Combine(Backup(root),r.Name);Directory.CreateDirectory(Path.GetDirectoryName(saved));File.Copy(Path.Combine(root,r.Name),saved);if(Hash(saved)!=r.Original)throw new Exception("An original graphics file changed during backup. Try again with the game closed.");}

    Manifest(root,records,"installing");ready=true;

    foreach(var r in records){string dest=Path.Combine(root,r.Name);Directory.CreateDirectory(Path.GetDirectoryName(dest));File.Copy(Path.Combine(assets,r.Name),dest,true);if(Hash(dest)!=r.Added)throw new Exception("A graphics file could not be verified after copying.");}

    Manifest(root,records,"installed");

   }catch(Exception error){try{if(ready)Restore(root,records);RemoveBackup(root,records);}catch(Exception recovery){throw new Exception(error.Message+"\n\nRecovery needs attention. Keep this backup folder:\n"+Backup(root)+"\n"+recovery.Message);}throw;}

  }

  internal static void Uninstall(string root){

   CheckRoot(root);var records=ReadManifest(root);

   foreach(var r in records){string saved=Path.Combine(Backup(root),r.Name),dest=Path.Combine(root,r.Name);

    if(r.Original!="absent"&&(!File.Exists(saved)||Hash(saved)!=r.Original))throw new Exception("An original backup is missing or changed: "+r.Name+". No files were changed.");

    if(File.Exists(dest)){string actual=Hash(dest);if(r.Name!="ddraw.ini"&&actual!=r.Added&&actual!=r.Original)throw new Exception(r.Name+" has changed since installation, possibly by another mod. Keep your backup and restore that file before uninstalling. No files were changed.");}

   }

   Restore(root,records);RemoveBackup(root,records);

  }

  internal static bool Current(string root,string assets){return Installed(root)&&Files.All(n=>File.Exists(Path.Combine(root,n))&&File.Exists(Path.Combine(assets,n))&&(n=="ddraw.ini"||Hash(Path.Combine(root,n))==Hash(Path.Combine(assets,n))));}

  internal static void Upgrade(string root,string assets){foreach(string name in Files)if(!File.Exists(Path.Combine(assets,name)))throw new Exception("Display add-on files are missing. Extract the complete ZIP first.");string ini=Path.Combine(root,"ddraw.ini");byte[] preferences=Installed(root)&&File.Exists(ini)?File.ReadAllBytes(ini):null;if(Installed(root))Uninstall(root);Install(root,assets);if(preferences!=null)File.WriteAllBytes(ini,preferences);}

  internal static bool CanWrite(string root){string probe=Path.Combine(root,"Yavaun Unbound-write-test-"+Guid.NewGuid().ToString("N")+".tmp");try{using(File.Open(probe,FileMode.CreateNew,FileAccess.Write,FileShare.None)){}File.Delete(probe);return true;}catch(UnauthorizedAccessException){return false;}catch(System.Security.SecurityException){return false;}}

 }

 [DllImport("kernel32.dll",CharSet=CharSet.Unicode)] static extern uint GetPrivateProfileInt(string section,string key,int fallback,string file);

 [DllImport("kernel32.dll",CharSet=CharSet.Unicode,SetLastError=true)] static extern bool WritePrivateProfileString(string section,string key,string value,string file);

 static int ReplayCheckpointOffset(int abi,int capacity){if((abi==3&&capacity==65536)||(abi==4&&capacity==262144)||(abi==5&&capacity==1048576))return 64+capacity*32;return -1;}
 static string GraphicsSettingsPath{get{return Path.Combine(Path.GetDirectoryName(SettingsPath),"graphics.ini");}}

 static bool ReadPreciseStats(){return true;}
 static bool ReadWidescreen(){return GetPrivateProfileInt("Video","HiRes",1,GraphicsSettingsPath)!=0;}

 static void WriteWidescreen(bool value){Directory.CreateDirectory(Path.GetDirectoryName(GraphicsSettingsPath));if(!WritePrivateProfileString("Video","HiRes",value?"1":"0",GraphicsSettingsPath))throw Error("Cannot save widescreen setting");}

 static string GraphicsPathFile {get{return Path.Combine(Path.GetDirectoryName(SettingsPath),"graphics-game.txt");}}

 static string RememberedGraphicsPath(){try{string p=File.ReadAllText(GraphicsPathFile).Trim();return File.Exists(p)?p:null;}catch(IOException){return null;}catch(UnauthorizedAccessException){return null;}}

 static string IniValue(string file,string key,string fallback){var value=new StringBuilder(256);GetPrivateProfileString("ddraw",key,fallback,value,256,file);return value.ToString();}
 [DllImport("kernel32.dll",CharSet=CharSet.Unicode)] static extern uint GetPrivateProfileString(string section,string key,string fallback,StringBuilder value,uint size,string file);
 static void ApplyPresentation(string gamePath,int mode,int renderer){
  Validate(gamePath);string root=Path.GetDirectoryName(gamePath);if(!GraphicsInstaller.Installed(root))return;
  if(mode<0||mode>3||renderer<0||renderer>2)throw new Exception("Invalid display setting.");
  foreach(var process in Process.GetProcessesByName("WW")){process.Dispose();throw new Exception("Close War Wind before applying display settings.");}

  string ini=Path.Combine(root,"ddraw.ini");if((File.GetAttributes(ini)&FileAttributes.ReparsePoint)!=0)throw new Exception("The display settings file is a symbolic link.");
  string[] keys={"windowed","fullscreen","nonexclusive","renderer"};string[] values={mode==2?"false":"true",mode==0?"false":"true",mode==2?"false":"true",new[]{"auto","opengl","d3d9"}[renderer]};
  if (mode == 3) {
   keys = keys.Concat(new[]{"boxing","maintas","d3d9_filter"}).ToArray();
   values[3] = "d3d9";
   values = values.Concat(new[]{"true","true","0"}).ToArray();
  }
  if(Enumerable.Range(0,keys.Length).All(i=>IniValue(ini,keys[i],"").Equals(values[i],StringComparison.OrdinalIgnoreCase)))return;byte[] previous=File.ReadAllBytes(ini);
  try{for(int i=0;i<keys.Length;i++)if(!WritePrivateProfileString("ddraw",keys[i],values[i],ini))throw Error("Cannot apply display settings");}catch{File.WriteAllBytes(ini,previous);throw;}
 }
 static string EncodePath(string s){return Convert.ToBase64String(Encoding.Unicode.GetBytes(s));}

 static string DecodePath(string s){return Path.GetFullPath(Encoding.Unicode.GetString(Convert.FromBase64String(s)));}

 static void ChangeGraphics(string gamePath,bool remove){

  Validate(gamePath);string root=Path.GetDirectoryName(gamePath);

  if(GraphicsInstaller.CanWrite(root)){if(remove)GraphicsInstaller.Uninstall(root);else GraphicsInstaller.Upgrade(root,Path.Combine(AppDomain.CurrentDomain.BaseDirectory,@"Source\Optional-ModernGraphics\Files"));}

  else{

   var info=new ProcessStartInfo(Application.ExecutablePath,"--graphics-worker "+(remove?"uninstall":"install")+" "+EncodePath(gamePath)){UseShellExecute=true,Verb="runas"};

   try{using(var worker=Process.Start(info)){worker.WaitForExit();if(worker.ExitCode!=0)throw new Exception("The display add-on could not be changed. Check that War Wind is closed and the complete archive is extracted.");}}

   catch(System.ComponentModel.Win32Exception ex){if(ex.NativeErrorCode==1223)throw new Exception("Installation was cancelled at the Windows permission prompt. Your game files were not changed.");throw;}

  }

 }



 sealed class HotkeyEditor:Form,IMessageFilter {

  ComboBox presentationMode,presentationRenderer;Button advancedDisplay,resetDisplay;int openedMode,openedRenderer;ToolTip displayTips=new ToolTip();public string SelectedGamePath;Button graphicsButton;CheckBox widescreen,preciseStats,showClock;Label displayRequirement,graphicsIndicator;bool healthBarsAvailable;public byte[] Map;DataGridView grid,actionGrid,slotGrid;TabControl schemeTabs;FlowLayoutPanel tableButtons;TableLayoutPanel displayOptions;ComboBox activeScheme;byte[] slotKeys=new byte[15];Label status;int captureRow=-1;readonly HashSet<int> swallowed=new HashSet<int>();

  public HotkeyEditor(byte[] map):this(map,null){}

  public HotkeyEditor(byte[] map,string requestedPath):this(map,requestedPath,false){}
  readonly bool inGame;public Action LiveApply;
  public HotkeyEditor(byte[] map,string requestedPath,bool hosted){
   inGame=hosted;

   SelectedGamePath=requestedPath??RememberedGraphicsPath();

   Map=(byte[])map.Clone();Text="War Wind: Yavaun Unbound";StartPosition=FormStartPosition.CenterScreen;ClientSize=inGame?new System.Drawing.Size(860,790):new System.Drawing.Size(1070,1000);MinimumSize=inGame?new System.Drawing.Size(830,640):new System.Drawing.Size(320,240);Font=new System.Drawing.Font("Segoe UI",10);DoubleBuffered=true;

   BackColor=System.Drawing.Color.FromArgb(244,241,234);
   string launcherArt=Path.Combine(AppDomain.CurrentDomain.BaseDirectory,@"Source\Launcher-Background.jpg");
   using(var stream=System.Reflection.Assembly.GetExecutingAssembly().GetManifestResourceStream("LauncherArtwork")){if(stream!=null)using(var image=Image.FromStream(stream))BackgroundImage=new Bitmap(image);}

   var layout=new TableLayoutPanel{Dock=DockStyle.Fill,ColumnCount=1,RowCount=7,Padding=new Padding(inGame?22:34,22,inGame?22:34,22)};

   layout.RowStyles.Add(new RowStyle(SizeType.Absolute,86));layout.RowStyles.Add(new RowStyle(SizeType.Absolute,194));layout.RowStyles.Add(new RowStyle(SizeType.Absolute,30));layout.RowStyles.Add(new RowStyle(SizeType.Absolute,52));layout.RowStyles.Add(new RowStyle(SizeType.Absolute,34));layout.RowStyles.Add(new RowStyle(SizeType.Percent,100));layout.RowStyles.Add(new RowStyle(SizeType.Absolute,28));Controls.Add(layout);

   var header=new TableLayoutPanel{Dock=DockStyle.Fill,ColumnCount=2,RowCount=1,Margin=new Padding(0)};

   header.ColumnStyles.Add(new ColumnStyle(SizeType.Percent,100));header.ColumnStyles.Add(new ColumnStyle(SizeType.Absolute,150));
   var brand=new Panel{Dock=DockStyle.Fill,Margin=new Padding(0)};
   brand.Controls.Add(new Label{Text="W A R   W I N D",AutoSize=true,Location=new Point(0,3),Font=new Font("Segoe UI",9,FontStyle.Regular),ForeColor=Color.FromArgb(157,42,54)});
   brand.Controls.Add(new Label{Text="YAVAUN UNBOUND",AutoSize=true,Location=new Point(0,23),Font=new Font("Georgia",25,FontStyle.Regular),ForeColor=Color.FromArgb(49,43,55)});header.Controls.Add(brand,0,0);



   var about=new Button{Text="About",Width=140,Height=48,Anchor=AnchorStyles.Top|AnchorStyles.Right,Margin=new Padding(0)};

   about.Click+=(sender,e)=>{CancelCapture();using(var dialog=new AboutDialog())dialog.ShowDialog(this);};header.Controls.Add(about,1,0);
   var replayButton=new Button{Text="Replay Lab",Width=132,Height=42,Anchor=AnchorStyles.Top|AnchorStyles.Right,Margin=new Padding(0)};
   replayButton.Click+=(sender,e)=>{CancelCapture();try{Process.Start(new ProcessStartInfo{FileName=Path.Combine(AppDomain.CurrentDomain.BaseDirectory,@"Source\Replay-Lab.exe"),Arguments="--beside-launcher "+Left+" "+Top+" "+Width+" "+Height,WorkingDirectory=AppDomain.CurrentDomain.BaseDirectory,UseShellExecute=true});}catch(Exception ex){MessageBox.Show(this,ex.Message,"Cannot open Replay Lab",MessageBoxButtons.OK,MessageBoxIcon.Error);}};layout.Controls.Add(header,0,0);



   grid=new DataGridView{Dock=DockStyle.Fill,AllowUserToAddRows=false,AllowUserToDeleteRows=false,AllowUserToResizeRows=false,RowHeadersVisible=false,AutoSizeColumnsMode=DataGridViewAutoSizeColumnsMode.AllCells,BackgroundColor=System.Drawing.Color.White,BorderStyle=BorderStyle.None,SelectionMode=DataGridViewSelectionMode.FullRowSelect,MultiSelect=false,EditMode=DataGridViewEditMode.EditOnEnter};

   grid.ColumnHeadersHeight=inGame?35:44;grid.RowTemplate.Height=inGame?30:36;grid.SelectionMode=inGame?DataGridViewSelectionMode.CellSelect:DataGridViewSelectionMode.FullRowSelect;grid.Columns.Add(new DataGridViewTextBoxColumn{Name="action",HeaderText="Commands",ReadOnly=true,FillWeight=54});

   grid.Columns.Add(new DataGridViewButtonColumn{Name="assigned",HeaderText="Hotkeys",FillWeight=34,FlatStyle=FlatStyle.Standard});
   grid.Columns.Add(new DataGridViewButtonColumn{Name="clear",HeaderText="",Text="Clear",UseColumnTextForButtonValue=true,FillWeight=12,FlatStyle=FlatStyle.Standard});

   foreach(var c in OrderedActions()){int row=grid.Rows.Add(Purpose(c.Code),KeyName(Map[c.Code]));grid.Rows[row].Tag=c.Code;}

   grid.CellClick+=(sender,e)=>{if(e.RowIndex>=0&&e.ColumnIndex==1)BeginCapture(e.RowIndex);};

   grid.CellContentClick+=(sender,e)=>{if(e.RowIndex>=0&&e.ColumnIndex==1)BeginCapture(e.RowIndex);else if(e.RowIndex>=0&&e.ColumnIndex==2)ClearBinding(e.RowIndex);};

   actionGrid=grid;
   actionGrid.CellPainting+=(sender,e)=>{
    if(e.RowIndex<0||e.ColumnIndex<1||healthBarsAvailable||(int)actionGrid.Rows[e.RowIndex].Tag!=117)return;
    e.Paint(e.ClipBounds,DataGridViewPaintParts.Background|DataGridViewPaintParts.Border);
    Rectangle box=e.CellBounds;box.Inflate(-2,-2);ControlPaint.DrawButton(e.Graphics,box,ButtonState.Inactive);
    TextRenderer.DrawText(e.Graphics,Convert.ToString(e.FormattedValue),e.CellStyle.Font,box,SystemColors.GrayText,TextFormatFlags.HorizontalCenter|TextFormatFlags.VerticalCenter|TextFormatFlags.SingleLine);e.Handled=true;
   };
   var schemePanel=new TableLayoutPanel{Dock=DockStyle.Fill,ColumnCount=1,RowCount=3,Margin=new Padding(0)};schemePanel.ColumnStyles.Add(new ColumnStyle(SizeType.Percent,100));schemePanel.RowStyles.Add(new RowStyle(SizeType.Absolute,inGame?38:54));schemePanel.RowStyles.Add(new RowStyle(SizeType.Absolute,inGame?29:46));schemePanel.RowStyles.Add(new RowStyle(SizeType.Percent,100));var editorBody=new Panel{Dock=DockStyle.Fill,Margin=new Padding(0)};
   schemeTabs=new TabControl{Dock=DockStyle.Fill,Appearance=TabAppearance.FlatButtons,DrawMode=TabDrawMode.OwnerDrawFixed,ItemSize=new Size(230,40),SizeMode=TabSizeMode.Fixed};schemeTabs.DrawItem+=(sender,e)=>DrawSchemeTab(e);
   var originalTab=new TabPage("Original action-based");var gridTab=new TabPage("Grid-based");
   originalTab.Controls.Add(actionGrid);schemeTabs.TabPages.Add(originalTab);schemeTabs.TabPages.Add(gridTab);schemeTabs.SelectedIndex=0;
   activeScheme=new ComboBox{DropDownStyle=ComboBoxStyle.DropDownList,Width=205};activeScheme.Items.AddRange(new object[]{"Original action-based","Grid-based"});
   activeScheme.SelectedIndex=0;
   var selector=new FlowLayoutPanel{Dock=DockStyle.Fill,WrapContents=false,Margin=new Padding(0)};selector.Controls.Add(new Label{Text="Control scheme",AutoSize=true,Margin=new Padding(3,6,12,0)});selector.Controls.Add(activeScheme);
   slotGrid=new DataGridView{Dock=DockStyle.Fill,AllowUserToAddRows=false,AllowUserToDeleteRows=false,AllowUserToResizeRows=false,RowHeadersVisible=false,AutoSizeColumnsMode=DataGridViewAutoSizeColumnsMode.AllCells,BackgroundColor=Color.White,BorderStyle=BorderStyle.None,SelectionMode=DataGridViewSelectionMode.FullRowSelect,MultiSelect=false};
   slotGrid.ColumnHeadersHeight=inGame?35:44;slotGrid.RowTemplate.Height=inGame?30:36;slotGrid.SelectionMode=inGame?DataGridViewSelectionMode.CellSelect:DataGridViewSelectionMode.FullRowSelect;
   slotGrid.Columns.Add(new DataGridViewTextBoxColumn{Name="position",HeaderText="Grids",ReadOnly=true,FillWeight=54});
   slotGrid.Columns.Add(new DataGridViewButtonColumn{Name="assigned",HeaderText="Hotkeys",FillWeight=34});
   slotGrid.Columns.Add(new DataGridViewButtonColumn{Name="clear",HeaderText="",Text="Clear",UseColumnTextForButtonValue=true,FillWeight=12});
   FitHotkeyTable(actionGrid);FitHotkeyTable(slotGrid);
   string defaults="QWERTASDFGZXCVB";
   for(int i=0;i<15;i++){slotKeys[i]=(byte)GetPrivateProfileInt("Controls","Slot"+i,(int)defaults[i],GraphicsSettingsPath);int row=slotGrid.Rows.Add("Grid"+(i+1),KeyName(slotKeys[i]));slotGrid.Rows[row].Tag=i;}
   slotGrid.CellContentClick+=(sender,e)=>{if(e.RowIndex>=0&&e.ColumnIndex==1)BeginCapture(e.RowIndex);else if(e.RowIndex>=0&&e.ColumnIndex==2)ClearBinding(e.RowIndex);};
   gridTab.Controls.Add(slotGrid);
   schemeTabs.Selecting+=(sender,e)=>CancelCapture();schemeTabs.SelectedIndexChanged+=(sender,e)=>{foreach(Control control in editorBody.Controls.Cast<Control>().Where(c=>c is DataGridView).ToArray())editorBody.Controls.Remove(control);grid=schemeTabs.SelectedIndex==0?actionGrid:slotGrid;editorBody.Controls.Add(grid);};
   schemeTabs.Margin=new Padding(0);schemePanel.Controls.Add(selector,0,0);schemePanel.Controls.Add(schemeTabs,0,1);schemePanel.Controls.Add(editorBody,0,2);grid=actionGrid;editorBody.Controls.Add(actionGrid);layout.Controls.Add(new Label{Text="CONTROLS",Dock=DockStyle.Fill,Font=new Font("Segoe UI",9,FontStyle.Bold),TextAlign=ContentAlignment.MiddleLeft,Margin=new Padding(0),ForeColor=Color.FromArgb(119,109,124)},0,4);layout.Controls.Add(schemePanel,0,5);

   status=new Label{Text="",Dock=DockStyle.Fill,TextAlign=System.Drawing.ContentAlignment.MiddleLeft};var statusPanel=new FlowLayoutPanel{Dock=DockStyle.Fill,WrapContents=false};status.AutoSize=true;status.Dock=DockStyle.None;status.Visible=false;status.Margin=new Padding(0,10,15,0);statusPanel.Controls.Add(status);

   var displayPanel=new TableLayoutPanel{Dock=DockStyle.Fill,ColumnCount=4,RowCount=5,Margin=new Padding(0)};displayOptions=displayPanel;
   displayPanel.ColumnStyles.Add(new ColumnStyle(SizeType.AutoSize));displayPanel.ColumnStyles.Add(new ColumnStyle(SizeType.AutoSize));displayPanel.ColumnStyles.Add(new ColumnStyle(SizeType.AutoSize));displayPanel.ColumnStyles.Add(new ColumnStyle(SizeType.Percent,100));
   displayPanel.RowStyles.Add(new RowStyle(SizeType.Absolute,28));displayPanel.RowStyles.Add(new RowStyle(SizeType.Absolute,42));displayPanel.RowStyles.Add(new RowStyle(SizeType.Absolute,42));displayPanel.RowStyles.Add(new RowStyle(SizeType.Absolute,38));displayPanel.RowStyles.Add(new RowStyle(SizeType.Absolute,40));layout.Controls.Add(displayPanel,0,1);
   var displayHeading=new Label{Text="DISPLAY",Dock=DockStyle.Fill,Font=new Font("Segoe UI",9,FontStyle.Bold),TextAlign=ContentAlignment.MiddleLeft,Margin=new Padding(0),ForeColor=Color.FromArgb(119,109,124)};displayPanel.Controls.Add(displayHeading,0,0);displayPanel.SetColumnSpan(displayHeading,4);
   graphicsButton=new Button{Width=218,Height=42,Margin=new Padding(0),Text="Install display add-on"};var graphicsStatus=new FlowLayoutPanel{Dock=DockStyle.Fill,AutoSize=true,WrapContents=false,Margin=new Padding(0)};graphicsStatus.Controls.Add(graphicsButton);
   graphicsIndicator=new Label{AutoSize=false,Width=30,Height=42,Margin=new Padding(7,0,0,0),TextAlign=ContentAlignment.MiddleCenter,Font=new Font("Segoe UI Symbol",16),AccessibleName="Display add-on status"};graphicsStatus.Controls.Add(graphicsIndicator);displayPanel.Controls.Add(graphicsStatus,0,1);graphicsButton.Click+=(s,e)=>ManageGraphics();
   widescreen=new CheckBox{Text="Enhanced UI + Smooth Camera",AutoSize=true,Font=new Font("Segoe UI",10),Margin=new Padding(18,0,16,0),Checked=true,Anchor=AnchorStyles.Left};widescreen.Visible=false;
   preciseStats=new CheckBox{Text="Precise unit stats",Checked=true,AutoSize=true,Font=new Font("Segoe UI",10),Anchor=AnchorStyles.Left,Margin=new Padding(0,0,20,0)};preciseStats.Visible=false;
   displayRequirement=new Label{Dock=DockStyle.Fill,ForeColor=SystemColors.GrayText,Margin=new Padding(12,0,0,0),TextAlign=ContentAlignment.MiddleLeft};displayRequirement.Visible=false;
   presentationMode=new ComboBox{DropDownStyle=ComboBoxStyle.DropDownList,Width=210};presentationMode.Items.AddRange(new object[]{"Windowed","Borderless fullscreen","Fullscreen","Borderless fullscreen (crisp)"});presentationRenderer=new ComboBox{DropDownStyle=ComboBoxStyle.DropDownList,Width=150};presentationRenderer.Items.AddRange(new object[]{"Automatic","OpenGL","Direct3D 9"});
   string displayIni=SelectedGamePath==null?"":Path.Combine(Path.GetDirectoryName(SelectedGamePath),"ddraw.ini");bool hasIni=File.Exists(displayIni);presentationMode.SelectedIndex=!hasIni?1:IniValue(displayIni,"windowed","true").Equals("false",StringComparison.OrdinalIgnoreCase)?2:IniValue(displayIni,"fullscreen","true").Equals("true",StringComparison.OrdinalIgnoreCase)?1:0;string rendererName=hasIni?IniValue(displayIni,"renderer","auto"):"auto";presentationRenderer.SelectedIndex=rendererName.Equals("opengl",StringComparison.OrdinalIgnoreCase)?1:rendererName.Equals("d3d9",StringComparison.OrdinalIgnoreCase)?2:0;openedMode=presentationMode.SelectedIndex;openedRenderer=presentationRenderer.SelectedIndex;
   presentationMode.SelectedIndexChanged += (sender,e) => {
    if (presentationMode.SelectedIndex == 3) presentationRenderer.SelectedIndex = 2;
    presentationRenderer.Enabled = presentationMode.Enabled && presentationMode.SelectedIndex != 3;
   };
   var displaySelectors=new FlowLayoutPanel{Dock=DockStyle.Fill,WrapContents=false,Margin=new Padding(0,7,0,0)};displaySelectors.Controls.Add(new Label{Text="Display mode",AutoSize=true,Margin=new Padding(0,5,12,0)});displaySelectors.Controls.Add(presentationMode);displaySelectors.Controls.Add(new Label{Text="Renderer",AutoSize=true,Margin=new Padding(20,5,12,0)});displaySelectors.Controls.Add(presentationRenderer);displayPanel.Controls.Add(displaySelectors,0,2);displayPanel.SetColumnSpan(displaySelectors,4);
   var hint=new Label{Text="If the game runs slowly, try OpenGL. Settings apply when you save; close War Wind first.",Dock=DockStyle.Fill,TextAlign=ContentAlignment.MiddleLeft,Margin=new Padding(0)};displayPanel.Controls.Add(hint,0,3);displayPanel.SetColumnSpan(hint,4);
   var displayActions=new FlowLayoutPanel{Dock=DockStyle.Fill,WrapContents=false,Margin=new Padding(0)};advancedDisplay=new Button{Text="Advanced display settings",Width=205,Height=34};resetDisplay=new Button{Text="Reset display settings",Width=180,Height=34};displayActions.Controls.Add(advancedDisplay);displayActions.Controls.Add(resetDisplay);
   showClock = new CheckBox { Text = "In-game clock", AutoSize = true, Margin = new Padding(10, 9, 0, 0) };
   bool openedClock = GetPrivateProfileInt("UI", "Clock", 1, GraphicsSettingsPath) != 0;
   showClock.Checked = openedClock;
   displayActions.Controls.Add(showClock);
   displayPanel.Controls.Add(displayActions,0,4);displayPanel.SetColumnSpan(displayActions,4);
   resetDisplay.Click+=(sender,e)=>{presentationMode.SelectedIndex=1;presentationRenderer.SelectedIndex=0;};advancedDisplay.Click+=(sender,e)=>{try{string config=Path.Combine(Path.GetDirectoryName(SelectedGamePath),"cnc-ddraw config.exe");string ini=Path.Combine(Path.GetDirectoryName(SelectedGamePath),"ddraw.ini");var info=File.Exists(config)?new ProcessStartInfo(config){UseShellExecute=true,WorkingDirectory=Path.GetDirectoryName(config)}:new ProcessStartInfo("notepad.exe","\""+ini+"\""){UseShellExecute=true};var editor=Process.Start(info);if(editor!=null){editor.EnableRaisingEvents=true;editor.Exited+=(o,done)=>{if(!IsDisposed&&IsHandleCreated)try{BeginInvoke((Action)(()=>ReloadPresentation()));}catch(InvalidOperationException){}};}}catch(Exception ex){status.Text=ex.Message;status.ForeColor=Color.Firebrick;status.Visible=true;}};RefreshGraphicsButton();
   layout.Controls.Add(statusPanel,0,6);

   var buttons=new FlowLayoutPanel{Width=inGame?160:250,Height=inGame?270:300,FlowDirection=FlowDirection.TopDown,WrapContents=false,Margin=new Padding(0)};tableButtons=buttons;editorBody.Controls.Add(buttons);buttons.BringToFront();

   var play=new Button{Text="Save\n&&\nPlay",Width=inGame?150:238,Height=72};var save=new Button{Text="Save && Exit",Width=inGame?140:238,Height=inGame?36:48};var cancel=new Button{Text="Cancel",Width=inGame?95:238,Height=inGame?36:48};var reset=new Button{Text="Reset defaults",Width=inGame?140:238,Height=inGame?36:48};

   var openedMap=(byte[])Map.Clone();var openedSlots=(byte[])slotKeys.Clone();int openedScheme=activeScheme.SelectedIndex;bool openedWidescreen=widescreen.Checked,openedPreciseStats=preciseStats.Checked;
   play.Click+=(s,e)=>Finish(DialogResult.OK);save.Click+=(s,e)=>Finish(DialogResult.Ignore);cancel.Click+=(s,e)=>{if(inGame){Close();return;}CancelCapture();Map=(byte[])openedMap.Clone();Array.Copy(openedSlots,slotKeys,15);activeScheme.SelectedIndex=openedScheme;showClock.Checked=openedClock;presentationMode.SelectedIndex=openedMode;presentationRenderer.SelectedIndex=openedRenderer;widescreen.Checked=openedWidescreen;preciseStats.Checked=openedPreciseStats;foreach(DataGridViewRow row in actionGrid.Rows)row.Cells[1].Value=KeyName(Map[(int)row.Tag]);foreach(DataGridViewRow row in slotGrid.Rows)row.Cells[1].Value=KeyName(slotKeys[row.Index]);status.Text="";status.Visible=false;DialogResult=DialogResult.None;};reset.Click+=(s,e)=>{if(grid==slotGrid){for(int i=0;i<15;i++)slotKeys[i]=(byte)"QWERTASDFGZXCVB"[i];}else Map=DefaultMap();RefreshRows();status.Text="Defaults restored. Choose Save settings or Save & Play.";};

   foreach(var button in new[]{cancel,reset,save,play}){button.Margin=inGame?new Padding(5,0,5,10):new Padding(0,0,0,12);buttons.Controls.Add(button);}CancelButton=cancel;cancel.DialogResult=DialogResult.None;
   var utilitiesTitle=new Label{Text="ADDITIONAL UTILITIES",Dock=DockStyle.Fill,Font=new Font("Segoe UI",9,FontStyle.Bold),TextAlign=ContentAlignment.MiddleLeft,Margin=new Padding(0),ForeColor=Color.FromArgb(119,109,124)};layout.Controls.Add(utilitiesTitle,0,2);
   var utilities=new FlowLayoutPanel{Dock=DockStyle.Fill,FlowDirection=FlowDirection.LeftToRight,WrapContents=false,Margin=new Padding(0)};
   var manualButton=new Button{Text="Manual Guide",AutoSize=true,MinimumSize=new Size(172,42),Height=42,Margin=new Padding(0,0,14,0)};
   manualButton.Click+=(sender,e)=>{CancelCapture();try{string manual=Path.Combine(AppDomain.CurrentDomain.BaseDirectory,"War-Wind-Unit-Manual.pdf");if(!File.Exists(manual))throw new FileNotFoundException("The unit manual is missing. Extract the complete Yavaun Unbound archive.",manual);Process.Start(new ProcessStartInfo{FileName=manual,UseShellExecute=true});}catch(Exception ex){status.Text=ex.Message;status.ForeColor=Color.Firebrick;status.Visible=true;}};
   replayButton.Anchor=AnchorStyles.Top|AnchorStyles.Left;replayButton.Margin=new Padding(0);var generatorButton=new Button{Text="Map Generator",Width=164,Height=42,Margin=new Padding(0,0,14,0)};
   generatorButton.Click+=(sender,e)=>{CancelCapture();try{string folder=Path.Combine(AppDomain.CurrentDomain.BaseDirectory,"War Wind - Map generator");Process.Start(new ProcessStartInfo{FileName=Path.Combine(folder,"WarWind-Map-Generator.exe"),WorkingDirectory=folder,UseShellExecute=true});}catch(Exception ex){status.Text=ex.Message;status.ForeColor=Color.Firebrick;status.Visible=true;}};
   utilities.Controls.Add(manualButton);utilities.Controls.Add(generatorButton);utilities.Controls.Add(replayButton);layout.Controls.Add(utilities,0,3);

   if(!inGame)ApplyLauncherTheme();

   if(inGame){
    Text="Controls";ShowInTaskbar=false;StartPosition=FormStartPosition.CenterParent;
    header.Visible=false;displayPanel.Visible=false;utilitiesTitle.Visible=false;utilities.Visible=false;layout.RowStyles[0].Height=0;layout.RowStyles[1].Height=0;layout.RowStyles[2].Height=0;layout.RowStyles[3].Height=0;
    play.Visible=false;save.Text="Apply";activeScheme.SelectedIndex=GetPrivateProfileInt("Controls","Grid",0,GraphicsSettingsPath)!=0?1:0;
    ApplyGameTheme(this);
   }
   Load+=(sender,e)=>{
    FitHotkeyTables();
    if(!inGame){
     Rectangle area=Screen.FromPoint(Cursor.Position).WorkingArea;
     Size preferred=SizeFromClientSize(new Size(AutoScrollMinSize.Width,1000));
     Size=new Size(Math.Min(preferred.Width,area.Width),Math.Min(preferred.Height,area.Height));
     Location=new Point(area.Left+(area.Width-Width)/2,area.Top+(area.Height-Height)/2);
    }
    PerformLayout();
   };
   Shown+=(sender,e)=>{Refresh();foreach(Control child in Controls)child.Refresh();Application.AddMessageFilter(this);};

   FormClosed+=(sender,e)=>Application.RemoveMessageFilter(this);

   Deactivate+=(sender,e)=>{CancelCapture();swallowed.Clear();};

  }

  Bitmap launcherPaintCache;
  protected override CreateParams CreateParams{get{var p=base.CreateParams;if(!inGame)p.Style&=~0x02000000;return p;}}
  protected override void OnPaintBackground(PaintEventArgs e){
   if(inGame){base.OnPaintBackground(e);return;}
   if(launcherPaintCache!=null&&launcherPaintCache.Size==ClientSize){e.Graphics.DrawImageUnscaled(launcherPaintCache,0,0);return;}
   if(launcherPaintCache!=null)launcherPaintCache.Dispose();
   launcherPaintCache=new Bitmap(Math.Max(1,ClientSize.Width),Math.Max(1,ClientSize.Height));
   using(var canvas=Graphics.FromImage(launcherPaintCache)){PaintLauncherArtwork(canvas);}
   e.Graphics.DrawImageUnscaled(launcherPaintCache,0,0);
  }
  void PaintLauncherArtwork(Graphics canvas){
   canvas.Clear(Color.FromArgb(244,238,224));
   if(BackgroundImage==null)return;
   var state=canvas.Save();
   using(var attributes=new System.Drawing.Imaging.ImageAttributes()){
    var matrix=new System.Drawing.Imaging.ColorMatrix();matrix.Matrix00=1f;matrix.Matrix11=1f;matrix.Matrix22=1f;matrix.Matrix33=.40f;matrix.Matrix44=1f;attributes.SetColorMatrix(matrix);
    canvas.DrawImage(BackgroundImage,new Rectangle(0,0,ClientSize.Width,ClientSize.Height),0,0,BackgroundImage.Width,BackgroundImage.Height,GraphicsUnit.Pixel,attributes);
   }
   canvas.Restore(state);
  }

  void ApplyGameTheme(Control control){
   Color ground=Color.FromArgb(45,39,31),well=Color.FromArgb(22,21,16),ink=Color.FromArgb(219,222,173),rim=Color.FromArgb(154,151,135);
   control.BackColor=ground;control.ForeColor=ink;
   var button=control as Button;if(button!=null){button.FlatStyle=FlatStyle.Flat;button.FlatAppearance.BorderColor=rim;button.UseVisualStyleBackColor=false;}
   var combo=control as ComboBox;if(combo!=null){combo.BackColor=well;combo.FlatStyle=FlatStyle.Flat;}
   var table=control as DataGridView;if(table!=null){table.BackgroundColor=ground;table.EnableHeadersVisualStyles=false;table.GridColor=rim;table.DefaultCellStyle.BackColor=well;table.DefaultCellStyle.ForeColor=ink;table.DefaultCellStyle.SelectionBackColor=Color.FromArgb(82,73,46);table.DefaultCellStyle.SelectionForeColor=ink;table.ColumnHeadersDefaultCellStyle.BackColor=ground;table.ColumnHeadersDefaultCellStyle.ForeColor=ink;foreach(DataGridViewColumn col in table.Columns){var b=col as DataGridViewButtonColumn;if(b!=null)b.FlatStyle=FlatStyle.Flat;}}
   foreach(Control child in control.Controls)ApplyGameTheme(child);
  }
  void ApplyLauncherTheme(){
   Color ground=Color.FromArgb(244,241,234),paper=Color.FromArgb(255,254,252),ink=Color.FromArgb(91,86,98),muted=Color.FromArgb(119,109,124),rim=Color.FromArgb(218,211,220),red=Color.FromArgb(158,0,8);
   BackColor=ground;ForeColor=ink;
   foreach(Control control in AllControls(this)){
    control.ForeColor=ink;
    if(control is Panel||control is Label||control is CheckBox)control.BackColor=Color.Transparent;
    var label=control as Label;if(label!=null){if(label.AccessibleName=="Display add-on status")label.ForeColor=label.Text=="✓"?Color.ForestGreen:Color.Firebrick;else if(label.Text=="W A R   W I N D")label.ForeColor=Color.FromArgb(157,42,54);else if(label.Text=="YAVAUN UNBOUND")label.ForeColor=Color.FromArgb(49,43,55);else if(label.Text=="DISPLAY"||label.Text=="CONTROLS"||label.Text=="ADDITIONAL UTILITIES")label.ForeColor=muted;}
    var button=control as Button;if(button!=null){button.FlatStyle=FlatStyle.Flat;button.FlatAppearance.BorderColor=rim;button.FlatAppearance.MouseOverBackColor=Color.FromArgb(248,245,250);button.BackColor=paper;button.ForeColor=ink;if(button.Text=="Save\n&&\nPlay"){button.BackColor=red;button.ForeColor=Color.White;button.FlatAppearance.BorderColor=red;button.Font=new Font(button.Font,FontStyle.Bold);button.FlatAppearance.MouseOverBackColor=Color.FromArgb(184,18,26);}}
    var combo=control as ComboBox;if(combo!=null){combo.BackColor=paper;combo.ForeColor=ink;combo.FlatStyle=FlatStyle.Flat;}
    var check=control as CheckBox;if(check!=null){check.BackColor=Color.Transparent;check.ForeColor=ink;check.FlatStyle=FlatStyle.Standard;}
    var table=control as DataGridView;if(table!=null){table.BackgroundColor=ground;table.BorderStyle=BorderStyle.None;table.EnableHeadersVisualStyles=false;table.GridColor=rim;table.DefaultCellStyle.BackColor=paper;table.DefaultCellStyle.ForeColor=ink;table.DefaultCellStyle.SelectionBackColor=red;table.DefaultCellStyle.SelectionForeColor=Color.White;table.AlternatingRowsDefaultCellStyle.BackColor=Color.FromArgb(250,248,245);table.ColumnHeadersDefaultCellStyle.BackColor=ground;table.ColumnHeadersDefaultCellStyle.ForeColor=muted;table.ColumnHeadersDefaultCellStyle.SelectionBackColor=ground;table.ColumnHeadersDefaultCellStyle.SelectionForeColor=muted;table.RowHeadersVisible=false;foreach(DataGridViewColumn column in table.Columns){var cellButton=column as DataGridViewButtonColumn;if(cellButton!=null){cellButton.FlatStyle=FlatStyle.Flat;cellButton.DefaultCellStyle.BackColor=paper;cellButton.DefaultCellStyle.ForeColor=ink;cellButton.DefaultCellStyle.SelectionBackColor=paper;cellButton.DefaultCellStyle.SelectionForeColor=ink;}}}
   }
  }
  IEnumerable<Control> AllControls(Control root){foreach(Control child in root.Controls){yield return child;foreach(Control nested in AllControls(child))yield return nested;}}
  void DrawSchemeTab(DrawItemEventArgs e){
   bool selected=e.Index==schemeTabs.SelectedIndex;Rectangle box=e.Bounds;box.Inflate(-2,-2);Color red=inGame?Color.FromArgb(82,73,46):Color.FromArgb(158,0,8),rim=inGame?Color.FromArgb(154,151,135):Color.FromArgb(218,211,220),paper=inGame?Color.FromArgb(45,39,31):Color.FromArgb(255,254,252),text=inGame?Color.FromArgb(219,222,173):Color.FromArgb(91,86,98);using(var brush=new SolidBrush(selected?red:paper))e.Graphics.FillRectangle(brush,box);using(var pen=new Pen(selected?red:rim))e.Graphics.DrawRectangle(pen,box);string title=schemeTabs.TabPages[e.Index].Text;TextRenderer.DrawText(e.Graphics,title,new Font(Font.FontFamily,Font.Size,selected?FontStyle.Bold:FontStyle.Regular),box,selected?Color.White:text,TextFormatFlags.HorizontalCenter|TextFormatFlags.VerticalCenter|TextFormatFlags.SingleLine);
  }
  void FitHotkeyTable(DataGridView table){
   table.Dock=DockStyle.Left;
   table.DefaultCellStyle.WrapMode=DataGridViewTriState.False;
   table.DefaultCellStyle.Padding=new Padding(10,0,10,0);
   table.ColumnHeadersDefaultCellStyle.WrapMode=DataGridViewTriState.False;
   table.ColumnHeadersDefaultCellStyle.Padding=new Padding(10,0,10,0);
   table.AutoSizeColumnsMode=DataGridViewAutoSizeColumnsMode.None;
   Action fit=()=>FitHotkeyTables();
   table.CellValueChanged+=(s,e)=>fit();table.RowsAdded+=(s,e)=>fit();table.FontChanged+=(s,e)=>fit();
   table.HandleCreated+=(s,e)=>fit();
   table.VisibleChanged+=(s,e)=>{if(table.Visible&&table.IsHandleCreated)fit();};
   fit();
  }
  void FitHotkeyTables(){
   if(actionGrid==null||slotGrid==null||actionGrid.Columns.Count!=3||slotGrid.Columns.Count!=3)return;
   int total=SystemInformation.VerticalScrollBarWidth+4;int[] widths={420,190,82};
   for(int i=0;i<3;i++){int width=inGame?Math.Max(actionGrid.Columns[i].GetPreferredWidth(DataGridViewAutoSizeColumnMode.AllCells,true),slotGrid.Columns[i].GetPreferredWidth(DataGridViewAutoSizeColumnMode.AllCells,true)):widths[i];actionGrid.Columns[i].Width=width;slotGrid.Columns[i].Width=width;total+=width;}
   actionGrid.Width=total;slotGrid.Width=total;
   if(tableButtons!=null){
    int gap=Math.Max(6,(int)Math.Round(8*Font.Size/10));
    tableButtons.Location=new Point(total+gap,0);
    int wanted=total+gap+tableButtons.Width+Controls.OfType<TableLayoutPanel>().First().Padding.Horizontal+12;
    if(!inGame&&displayOptions!=null){
     int displayWidth=0;for(int col=0;col<4;col++){Control item=displayOptions.GetControlFromPosition(col,0);if(item!=null)displayWidth+=item.GetPreferredSize(Size.Empty).Width+item.Margin.Horizontal;}
     wanted=Math.Max(wanted,displayWidth+Controls.OfType<TableLayoutPanel>().First().Padding.Horizontal+24);
    }
    if(!inGame){AutoScroll=true;AutoScrollMinSize=new Size(wanted,820);}
    else if(IsHandleCreated){MinimumSize=new Size(wanted+Width-ClientSize.Width,MinimumSize.Height);ClientSize=new Size(wanted,ClientSize.Height);}
   }
  }

  void ReloadPresentation(){if(SelectedGamePath==null||presentationMode==null)return;string ini=Path.Combine(Path.GetDirectoryName(SelectedGamePath),"ddraw.ini");if(!File.Exists(ini))return;presentationMode.SelectedIndex=IniValue(ini,"windowed","true").Equals("false",StringComparison.OrdinalIgnoreCase)?2:IniValue(ini,"fullscreen","true").Equals("true",StringComparison.OrdinalIgnoreCase)?1:0;string renderer=IniValue(ini,"renderer","auto");presentationRenderer.SelectedIndex=renderer.Equals("opengl",StringComparison.OrdinalIgnoreCase)?1:renderer.Equals("d3d9",StringComparison.OrdinalIgnoreCase)?2:0;RefreshGraphicsButton();}

  string DisplayAssets{get{return Path.Combine(AppDomain.CurrentDomain.BaseDirectory,@"Source\Optional-ModernGraphics\Files");}}

  bool CurrentDisplay(){return SelectedGamePath!=null&&GraphicsInstaller.Current(Path.GetDirectoryName(SelectedGamePath),DisplayAssets);}

  bool DisplayInstalled(){return SelectedGamePath!=null&&GraphicsInstaller.Installed(Path.GetDirectoryName(SelectedGamePath));}

  bool WidescreenAvailable(){return DisplayInstalled()&&GraphicsInstaller.Files.All(n=>File.Exists(Path.Combine(Path.GetDirectoryName(SelectedGamePath),n)));}

  void RefreshGraphicsButton(){

   ApplyDisplayState(DisplayInstalled(),CurrentDisplay(),WidescreenAvailable());

  }


  void ApplyDisplayState(bool installed,bool current,bool available){
   if(presentationMode!=null){presentationMode.Enabled=presentationRenderer.Enabled=resetDisplay.Enabled=installed;advancedDisplay.Enabled=installed;displayTips.SetToolTip(advancedDisplay,"Open cnc-ddraw configuration, or edit ddraw.ini if its configuration tool is absent.");}
   graphicsButton.Text=installed?(current?"Uninstall display add-on":"Update display add-on"):"Install display add-on";
   graphicsIndicator.Text=!installed?"✗":current?"✓":"↻";graphicsIndicator.ForeColor=!installed?Color.Firebrick:current?Color.ForestGreen:Color.DarkOrange;
   graphicsIndicator.AccessibleDescription=!installed?"Not installed":current?"Installed and up to date":"Installed; update available";
   widescreen.Enabled=available;if(!available)widescreen.Checked=true;
   displayRequirement.Text=current?"":installed?"Requires add-on update":"Requires display add-on";
   healthBarsAvailable=installed&&current&&available;
   if(!healthBarsAvailable&&grid==actionGrid&&captureRow>=0&&(int)grid.Rows[captureRow].Tag==117)CancelCapture();
   foreach(DataGridViewRow row in actionGrid.Rows)if((int)row.Tag==117){
    row.ReadOnly=!healthBarsAvailable;row.DefaultCellStyle.ForeColor=healthBarsAvailable?actionGrid.DefaultCellStyle.ForeColor:SystemColors.GrayText;
    row.DefaultCellStyle.SelectionForeColor=healthBarsAvailable?actionGrid.DefaultCellStyle.SelectionForeColor:SystemColors.GrayText;
    row.Cells[1].ToolTipText=row.Cells[2].ToolTipText=healthBarsAvailable?"":"Install or update the display add-on to edit this hotkey.";
   }
   actionGrid.Invalidate();
  }

  void ManageGraphics(){

   CancelCapture();try{

    string path=SelectedGamePath??Locate(new string[0]);if(path==null)return;Launcher.Validate(path);SelectedGamePath=path;

    bool remove=CurrentDisplay();graphicsButton.Enabled=false;UseWaitCursor=true;

    ChangeGraphics(path,remove);widescreen.Checked=true;WriteWidescreen(!remove);WritePrivateProfileString("UI","PreciseStats","1",GraphicsSettingsPath);Directory.CreateDirectory(Path.GetDirectoryName(GraphicsPathFile));File.WriteAllText(GraphicsPathFile,path);

    status.Text="";status.Visible=false;

   }catch(Exception ex){status.Text=ex.Message;status.ForeColor=Color.Firebrick;status.Visible=true;}

   finally{UseWaitCursor=false;graphicsButton.Enabled=true;RefreshGraphicsButton();}

  }

  void ClearBinding(int row){if(grid==actionGrid&&(int)grid.Rows[row].Tag==117&&!healthBarsAvailable)return;CancelCapture();if(grid==slotGrid)slotKeys[row]=0;else Assign(Map,(int)grid.Rows[row].Tag,0);RefreshRows();}

  void RefreshRows(){foreach(DataGridViewRow row in grid.Rows)row.Cells[1].Value=KeyName(grid==slotGrid?slotKeys[row.Index]:Map[(int)row.Tag]);}

  void BeginCapture(int row){if(grid==actionGrid&&(int)grid.Rows[row].Tag==117&&!healthBarsAvailable)return;CancelCapture();captureRow=row;status.Visible=true;grid.Rows[row].Cells[1].Value="Press a key...";status.Text="Press one key for "+(grid==slotGrid?(string)grid.Rows[row].Cells[0].Value:Purpose((int)grid.Rows[row].Tag))+". Click elsewhere to cancel.";}

  void CancelCapture(){if(captureRow<0)return;captureRow=-1;RefreshRows();status.Text="";status.Visible=false;}

  public bool PreFilterMessage(ref Message message){

   if(IsDisposed||!ContainsFocus)return false;

   if(message.Msg==0x201||message.Msg==0x204||message.Msg==0x207){CancelCapture();return false;}

   return CaptureKeyMessage(message.Msg,message.WParam.ToInt32());

  }

  bool CaptureKeyMessage(int message,int raw){

   if(message==0x101||message==0x105)return swallowed.Remove(raw);

   if(message!=0x100&&message!=0x104)return false;

   if(swallowed.Contains(raw))return true;

   if(captureRow<0)return false;

   swallowed.Add(raw);

   int key=raw;if(key==0xa0||key==0xa1)key=16;else if(key==0xa2||key==0xa3)key=17;else if(key==0xa4||key==0xa5)key=18;

   if(!Choices.Any(c=>c.Code==key)){status.Text="That key is unavailable. Press a letter, number, function key, arrow, or modifier.";return true;}

   int original=(int)grid.Rows[captureRow].Tag;captureRow=-1;
   if(grid==slotGrid){if(key<65||key>90){status.Text="Use a letter for a grid position.";RefreshRows();return true;}int owner=Array.IndexOf(slotKeys,(byte)key);byte previous=slotKeys[original];slotKeys[original]=(byte)key;if(owner>=0&&owner!=original)slotKeys[owner]=previous;}
   else Assign(Map,original,key);RefreshRows();status.Text="";status.Visible=false;return true;

  }

  public void VerifyCapture(){
   if(!widescreen.Checked)throw new Exception("Enhanced UI + Smooth Camera must start checked");
   if(schemeTabs.TabPages[0].Text!="Original action-based"||schemeTabs.TabPages[1].Text!="Grid-based"||(string)activeScheme.Items[0]!="Original action-based"||(string)activeScheme.Items[1]!="Grid-based")throw new Exception("Control scheme order is incorrect");
   int previousTab=schemeTabs.SelectedIndex;schemeTabs.SelectedIndex=0;


   int alertRow=actionGrid.Rows.Cast<DataGridViewRow>().First(r=>(int)r.Tag==116).Index;
   int hpRow=actionGrid.Rows.Cast<DataGridViewRow>().First(r=>(int)r.Tag==117).Index;
   if(hpRow!=alertRow+1||Purpose(116)!="Jump to last alert")throw new Exception("Alert/health-bar order or label incorrect");
   byte hpBefore=Map[117];
   foreach(bool installed in new[]{false,true}){
    ApplyDisplayState(installed,false,installed);if(!widescreen.Checked||widescreen.Enabled!=installed)throw new Exception("Enhanced UI must remain checked and be disabled when the add-on is absent");BeginCapture(hpRow);ClearBinding(hpRow);
    if(captureRow!=-1||Map[117]!=hpBefore||!actionGrid.Rows[hpRow].ReadOnly||graphicsIndicator.Text!=(installed?"✓":"✗"))throw new Exception("Unavailable health-bar hotkey must be disabled with correct installation status");
   }
   ApplyDisplayState(true,true,true);BeginCapture(hpRow);if(captureRow!=hpRow||actionGrid.Rows[hpRow].ReadOnly||graphicsIndicator.Text!="✓")throw new Exception("Current add-on must enable health-bar editing");CancelCapture();RefreshGraphicsButton();
   byte[] before=(byte[])Map.Clone();int row=0;BeginCapture(row);if(!CaptureKeyMessage(0x100,119)||Map[32]!=119)throw new Exception("Pressed F8 was not captured");

   if(!CaptureKeyMessage(0x100,119)||!CaptureKeyMessage(0x101,119)||CaptureKeyMessage(0x100,65))throw new Exception("Repeat or key release was not handled");

   BeginCapture(row);if(!CaptureKeyMessage(0x100,27)||Map[32]!=27)throw new Exception("Escape should be assignable during capture");CaptureKeyMessage(0x101,27);

   BeginCapture(row);CaptureKeyMessage(0x104,0xa4);if(Map[32]!=18)throw new Exception("Alt was not captured");CaptureKeyMessage(0x105,0xa4);

   BeginCapture(row);CaptureKeyMessage(0x100,0x5b);if(captureRow!=row)throw new Exception("Unsupported key ended capture");CaptureKeyMessage(0x101,0x5b);CancelCapture();

   if(captureRow!=-1)throw new Exception("Capture cancellation failed");
   ClearBinding(row);if(Map[32]!=0||(string)grid.Rows[row].Cells[1].Value!="Unassigned")throw new Exception("Clear binding failed");
   BeginCapture(row);CaptureKeyMessage(0x100,119);CaptureKeyMessage(0x101,119);if(Map[32]!=119)throw new Exception("Rebinding cleared action failed");Map=before;RefreshRows();status.Text="";status.Visible=false;schemeTabs.SelectedIndex=previousTab;

  }

  void Finish(DialogResult result){
   byte[] oldSettings=File.Exists(SettingsPath)?File.ReadAllBytes(SettingsPath):null;
   byte[] oldGraphics=File.Exists(GraphicsSettingsPath)?File.ReadAllBytes(GraphicsSettingsPath):null;
   try{grid.EndEdit();if(!inGame&&activeScheme.SelectedIndex==1&&(!widescreen.Checked||!WidescreenAvailable()))throw new Exception("Enable Enhanced UI to use Grid-based.");if(!inGame&&DisplayInstalled())ApplyPresentation(SelectedGamePath,presentationMode.SelectedIndex,presentationRenderer.SelectedIndex);
   Directory.CreateDirectory(Path.GetDirectoryName(GraphicsSettingsPath));
   if (!inGame && !WritePrivateProfileString("UI", "Clock", showClock.Checked ? "1" : "0", GraphicsSettingsPath)) throw Error("Cannot save clock preference");
   if(!WritePrivateProfileString("UI","PreciseStats","1",GraphicsSettingsPath))throw Error("Cannot save precise unit stats setting");
   for(int i=0;i<15;i++)if(!WritePrivateProfileString("Controls","Slot"+i,slotKeys[i].ToString(),GraphicsSettingsPath))throw Error("Cannot save grid keys");
   if(!WritePrivateProfileString("Controls","Grid",activeScheme.SelectedIndex==1?"1":"0",GraphicsSettingsPath))throw Error("Cannot save active scheme");SaveMap(SettingsPath,Map);if(inGame){if(LiveApply!=null)LiveApply();}else WriteWidescreen(WidescreenAvailable()&&widescreen.Checked);DialogResult=result;Close();}catch(Exception ex){if(inGame){try{if(oldSettings==null)File.Delete(SettingsPath);else File.WriteAllBytes(SettingsPath,oldSettings);if(oldGraphics==null)File.Delete(GraphicsSettingsPath);else File.WriteAllBytes(GraphicsSettingsPath,oldGraphics);}catch{}}MessageBox.Show(this,ex.Message,"Cannot save settings",MessageBoxButtons.OK,MessageBoxIcon.Error);}}

 }

 static void SelfTest(string folder){
  if(ReplayCheckpointOffset(3,65536)!=64+65536*32||ReplayCheckpointOffset(4,262144)!=64+262144*32||ReplayCheckpointOffset(5,1048576)!=64+1048576*32||ReplayCheckpointOffset(5,65536)!=-1||ReplayCheckpointOffset(99,Int32.MaxValue)!=-1)throw new Exception("Replay starting-save layout is inconsistent");

  var map=DefaultMap();if(PollMap(map)[32]!=88)throw new Exception("Force melee must default to X");Assign(map,32,118);if(PollMap(map)[32]!=88)throw new Exception("Pause rebinding changed force melee");

  var meleeTest=(byte[])map.Clone();Assign(meleeTest,88,77);if(PollMap(meleeTest)[32]!=77||meleeTest[32]!=118)throw new Exception("Force melee rebinding changed pause");if(map[32]!=118||map[118]!=32)throw new Exception("Pause key swap failed");Assign(map,65,66);Assign(map,66,67);Assign(map,17,81);CheckMap(map);

  byte[] forward=ForwardMap(map);

  for(int i=0;i<256;i++)if(forward[map[i]]!=i)throw new Exception("Key inversion failed");

  string path=Path.Combine(folder,"hotkey-test.ini");SaveMap(path,map);if(!LoadMap(path).SequenceEqual(map))throw new Exception("Settings round-trip failed");

  bool rejected=false;var invalid=DefaultMap();invalid[32]=118;try{CheckMap(invalid);}catch(Exception){rejected=true;}if(!rejected)throw new Exception("Duplicate settings were accepted");

  var cleared=DefaultMap();Assign(cleared,65,0);Assign(cleared,66,0);CheckMap(cleared);
  if(cleared[65]!=0||cleared[66]!=0||ForwardMap(cleared)[65]!=0||ForwardMap(cleared)[66]!=0)throw new Exception("Cleared keys still forward actions");
  SaveMap(path,cleared);if(!LoadMap(path).SequenceEqual(cleared))throw new Exception("Cleared settings round-trip failed");
  Assign(cleared,77,65);if(cleared[77]!=65||cleared[65]!=0||ForwardMap(cleared)[65]!=77)throw new Exception("Freed key reuse failed");
  Assign(cleared,65,77);CheckMap(cleared);if(cleared[65]!=77||cleared[77]!=65)throw new Exception("Rebinding cleared action failed");
  Assign(cleared,88,0);if(PollMap(cleared)[32]!=0)throw new Exception("Cleared force melee still polled");

  ConfigureHotkeys(map);if(Patches.Count!=23||Patches.Select(p=>p.Rva).Distinct().Count()!=23)throw new Exception("Keyboard hook definitions are inconsistent");

  byte[] routeA=LandRoutesImage.Build(0x20000000),routeB=LandRoutesImage.Build(0x21000000);
  foreach(int offset in LandRoutesImage.Relocations)if(unchecked(BitConverter.ToUInt32(routeB,offset)-BitConverter.ToUInt32(routeA,offset))!=0x1000000u)throw new Exception("Land-routing relocation failed");
  ConfigureLandRoutes(0x21000000);if(Patches.Count!=25||Patches.Select(p=>p.Rva).Distinct().Count()!=25)throw new Exception("Land-routing hooks overlap");
  ConfigureSharedVision();if(Patches.Count!=34||Patches.Select(p=>p.Rva).Distinct().Count()!=34||SharedVisionImage.Code.Length>4096)throw new Exception("Shared-vision hooks overlap");

  ConfigureGroupStop();if(Patches.Count!=35||Patches.Select(p=>p.Rva).Distinct().Count()!=35||SharedVisionImage.Code.Length>0x800||GroupStopCode.Length>0x800)throw new Exception("Group Stop hooks overlap");
  foreach(int payloadBase in new[]{0x660000,0x23000000,0x24000000}){
   int[] sites={0x650004,0x65003e,0x650056};int[] callbacks={VehicleGatherImage.GroupInputRva,VehicleGatherImage.ReplayPauseToggleRva,VehicleGatherImage.ReplayFrameRva};
   for(int i=0;i<sites.Length;i++){int expected=payloadBase+callbacks[i];byte[] jump=AbsoluteJumpHook(sites[i],expected,5);if(jump[0]!=0xe9||unchecked(sites[i]+5+BitConverter.ToInt32(jump,1))!=expected)throw new Exception("Fixed payload jump has an incorrect installed target");}
  }
  byte[] gatheringA=VehicleGatherImage.Build(0x22000000),gatheringB=VehicleGatherImage.Build(0x23000000);
  foreach(int offset in VehicleGatherImage.Relocations)if(unchecked(BitConverter.ToUInt32(gatheringB,offset)-BitConverter.ToUInt32(gatheringA,offset))!=0x1000000u)throw new Exception("Experimental gathering relocation failed");
  ConfigureVehicleGather(0x23000000);if(Patches.Count!=233||Patches.Select(p=>p.Rva).Distinct().Count()!=233)throw new Exception("Experimental gathering hooks overlap: "+Patches.Count+" total / "+Patches.Select(p=>p.Rva).Distinct().Count()+" unique");

  ConfigureVehicleGather(0x24000000);if(Patches.Count!=233||Patches.Select(p=>p.Rva).Distinct().Count()!=233)throw new Exception("Community map hooks were duplicated on relocation");
  var promotion=Patches.Single(p=>p.Rva==0x75527);
  if(!promotion.Before.SequenceEqual(Hex("e85cf3ffff"))||promotion.After.Length!=5||promotion.After[0]!=0xe8||unchecked(0x47552c+BitConverter.ToInt32(promotion.After,1))!=0x24000000+VehicleGatherImage.AiPromotionFacilityRva)throw new Exception("AI promotion selector call target differs from its payload");
  var promotionSite=Patches.Single(p=>p.Rva==0x75597);
  if(!promotionSite.Before.SequenceEqual(Hex("e8bcf4ffff"))||promotionSite.After.Length!=5||promotionSite.After[0]!=0xe8||unchecked(0x47559c+BitConverter.ToInt32(promotionSite.After,1))!=0x24000000+VehicleGatherImage.AiPromotionSiteRva)throw new Exception("AI promotion destination call target differs from its payload");
  ConfigureDragSelection();if(Patches.Count!=235||Patches.Select(p=>p.Rva).Distinct().Count()!=235||DragSelectionCode.Length>0x800)throw new Exception("Drag selection hooks overlap");
  if(0x400+KeyHooks.Length>4096||Payload.Length>0x200)throw new Exception("Payloads overlap");

  if(Choices.Select(c=>c.Code).Distinct().Count()!=Choices.Length)throw new Exception("Duplicate key choices");

  using(var hosted=new HotkeyEditor(map,null,true)){hosted.Show();hosted.VerifyCapture();Application.DoEvents();hosted.PerformLayout();Application.DoEvents();using(var bmp=new Bitmap(hosted.Width,hosted.Height)){hosted.DrawToBitmap(bmp,new Rectangle(0,0,hosted.Width,hosted.Height));bmp.Save(Path.Combine(folder,"ingame-controls-preview.png"));}hosted.Close();}
  using(var form=new HotkeyEditor(map)){form.Show();form.PerformLayout();form.VerifyCapture();using(var bmp=new System.Drawing.Bitmap(form.Width,form.Height)){form.DrawToBitmap(bmp,new System.Drawing.Rectangle(0,0,form.Width,form.Height));bmp.Save(Path.Combine(folder,"hotkey-editor-preview.png"));}form.Close();}

  Console.WriteLine("PASS: pause and modifier swaps, chained swaps, bijection, inverse mapping, settings round-trip, direct key capture (F8, Escape, Alt), key repeat/release, cancellation, unsupported keys, editor rendering.");

 }

 [STAThread] static int Main(string[] args){

  bool verify=args.Length>0 && args[0]=="--verify";

  try{

   if(args.Length==3 && args[0]=="--graphics-worker"){

    string gamePath=DecodePath(args[2]);Validate(gamePath);string root=Path.GetDirectoryName(gamePath);

    if(args[1]=="install")GraphicsInstaller.Upgrade(root,Path.Combine(AppDomain.CurrentDomain.BaseDirectory,@"Source\Optional-ModernGraphics\Files"));

    else if(args[1]=="uninstall")GraphicsInstaller.Uninstall(root);else throw new Exception("Unknown graphics operation.");return 0;

   }

   if(args.Length==2 && args[0]=="--launcher-preview"){Application.EnableVisualStyles();using(var form=new HotkeyEditor(DefaultMap())){form.Show();Application.DoEvents();form.PerformLayout();Application.DoEvents();using(var bmp=new Bitmap(form.Width,form.Height)){form.DrawToBitmap(bmp,new Rectangle(0,0,form.Width,form.Height));bmp.Save(args[1]);}}return 0;}
   if(args.Length==2 && args[0]=="--self-test"){SelfTest(args[1]);return 0;}

   if(verify){if(args.Length!=2)throw new Exception("Use --verify followed by the WW.EXE path.");Validate(args[1]);Console.WriteLine("Supported WW.EXE verified.");return 0;}

   Application.EnableVisualStyles();byte[] map=LoadMap(SettingsPath);string selected=null;using(var editor=new HotkeyEditor(map,args.Length>0&&!args[0].StartsWith("--")?Path.GetFullPath(args[0]):null)){if(editor.ShowDialog()!=DialogResult.OK)return 0;map=editor.Map;selected=editor.SelectedGamePath;}string path=selected??Locate(args);if(path==null)return 0;Validate(path);Launch(path,map);return 0;

  }catch(Exception ex){if(verify || (args.Length>0 && (args[0]=="--self-test"||args[0]=="--graphics-worker"))){Console.Error.WriteLine(ex.Message);}else MessageBox.Show(ex.Message,"War Wind: Yavaun Unbound",MessageBoxButtons.OK,MessageBoxIcon.Error);return 1;}

 }

}




















internal static class CommunityMaps {
 [DllImport("kernel32.dll",CharSet=CharSet.Unicode)]static extern uint GetPrivateProfileString(string section,string key,string fallback,StringBuilder value,int length,string path);
 [DllImport("kernel32.dll",CharSet=CharSet.Unicode)]static extern uint GetShortPathName(string path,StringBuilder value,int length);
 internal static string GeneratorFolder {get{return Path.Combine(AppDomain.CurrentDomain.BaseDirectory,"War Wind - Map generator");}}
 internal static string Folder {get{return Path.Combine(GeneratorFolder,"Skirmish Maps");}}
 internal static string[] AllFolders {get{return new[]{Folder,Path.Combine(GeneratorFolder,"Convoy Maps"),Path.Combine(GeneratorFolder,"Last Stand Maps"),Path.Combine(Environment.GetFolderPath(Environment.SpecialFolder.MyDocuments),"War Wind","Skirmish Maps"),Path.Combine(Environment.GetFolderPath(Environment.SpecialFolder.MyDocuments),"War Wind","Convoy Maps"),Path.Combine(Environment.GetFolderPath(Environment.SpecialFolder.MyDocuments),"War Wind","Last Stand Maps")};}}
 static string Read(string path,string key,string fallback){var text=new StringBuilder(1024);GetPrivateProfileString("General",key,fallback,text,text.Capacity,path);return text.ToString();}
 static string NativePath(string path){var encoding=Encoding.GetEncoding(0,EncoderFallback.ExceptionFallback,DecoderFallback.ExceptionFallback);try{encoding.GetBytes(path);}catch(EncoderFallbackException){var shortPath=new StringBuilder(1024);if(GetShortPathName(path,shortPath,shortPath.Capacity)==0)throw new IOException("War Wind cannot read this map path: "+path);path=shortPath.ToString();encoding.GetBytes(path);}if(encoding.GetByteCount(path)>=260)throw new IOException("This map path is too long for War Wind: "+path);return path;}
 static void Put(byte[] bytes,int offset,int capacity,string value){byte[] text=Encoding.Default.GetBytes(value);Buffer.BlockCopy(text,0,bytes,offset,Math.Min(capacity-1,text.Length));}
 internal static byte[] CatalogAll(){return CatalogFolders(AllFolders);}
 internal static byte[] Catalog(string folder){return CatalogFolders(new[]{folder});}
 internal static byte[] CatalogFolders(string[] folders){
  var entries=new List<byte[]>();var seen=new HashSet<string>(StringComparer.Ordinal);var sources=new List<string[]>();
  foreach(string folder in folders)if(Directory.Exists(folder))sources.Add(Directory.GetFiles(folder,"*.WSC"));
  foreach(string[] files in sources){
   Array.Sort(files,StringComparer.OrdinalIgnoreCase);
   foreach(string file in files){
    if(Read(file,"CommunityMap","0")!="1"||Read(file,"GameType","0")!="0")continue;
    string level=Path.ChangeExtension(file,".LVL");if(!File.Exists(level))continue;
    using(var input=File.OpenRead(level)){byte[] header=new byte[10];if(input.Read(header,0,10)!=10||Encoding.ASCII.GetString(header,0,6)!="WARMAP"||BitConverter.ToInt32(header,6)!=1)continue;}
    string fingerprint;using(var hash=SHA256.Create()){fingerprint=Convert.ToBase64String(hash.ComputeHash(File.ReadAllBytes(file)))+Convert.ToBase64String(hash.ComputeHash(File.ReadAllBytes(level)));}
    if(!seen.Add(fingerprint))continue;
    if(entries.Count>=4096)throw new IOException("There are too many community maps in the selected folders");
    var entry=new byte[814];Put(entry,0,260,"@COMMUNITY"+entries.Count.ToString("X8")+".WSC");Put(entry,260,33,Read(file,"Title",Path.GetFileNameWithoutExtension(file)));entry[293]=0;
    Put(entry,294,260,NativePath(Path.GetFullPath(file)));Put(entry,554,260,NativePath(Path.GetFullPath(level)));entries.Add(entry);
   }
  }
  byte[] result=new byte[4+entries.Count*814];Buffer.BlockCopy(BitConverter.GetBytes(entries.Count),0,result,0,4);for(int i=0;i<entries.Count;i++)Buffer.BlockCopy(entries[i],0,result,4+i*814,814);return result;
 }
}








