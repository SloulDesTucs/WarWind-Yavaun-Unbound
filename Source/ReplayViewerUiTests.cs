using System;using System.IO;using System.Linq;using System.Drawing;using System.Reflection;using System.Runtime.InteropServices;using System.Windows.Forms;
namespace WarWindReplayLab {
 public static class ReplayViewerUiTests {
  [DllImport("user32.dll")]static extern int GetWindowLong(IntPtr h,int index);
  [DllImport("user32.dll")]static extern int SetWindowLong(IntPtr h,int index,int value);
  static void ShowInactive(Form form){form.Opacity=0;form.ShowInTaskbar=false;IntPtr handle=form.Handle;SetWindowLong(handle,-20,GetWindowLong(handle,-20)|0x08000000|0x80);form.Show();Application.DoEvents();}
  static int checks;static void Check(bool value,string title){checks++;if(!value)throw new Exception(title);}
  static object Field(object instance,string name){return instance.GetType().GetField(name,BindingFlags.Instance|BindingFlags.NonPublic).GetValue(instance);}
  static void Call(object instance,string name,params object[] args){instance.GetType().GetMethod(name,BindingFlags.Instance|BindingFlags.NonPublic).Invoke(instance,args);}
  static void Draw(Form form,string path){Application.DoEvents();using(var image=new Bitmap(form.Width,form.Height)){form.DrawToBitmap(image,new Rectangle(Point.Empty,image.Size));image.Save(path);}}
  [STAThread]public static void Main(string[] args){if(args.Length!=2)throw new ArgumentException("Recording and output folder required");Application.EnableVisualStyles();Directory.CreateDirectory(args[1]);var replay=ReplayFile.Load(args[0]);var model=new ReplayViewerModel(replay,args[0]);
   using(var form=new ReplayViewerForm(model)){ShowInactive(form);Check(form.Visible,"viewer is created");Call(form,"SetPosition",model.DurationSeconds/2);var state=(ReplayViewState)Field(form,"state");Check(state.Frame>replay.InitialFrame,"seeking updates state");var entity=state.Entities.Values.FirstOrDefault(x=>x.Category==2);if(entity!=null){form.GetType().GetField("selected",BindingFlags.Instance|BindingFlags.NonPublic).SetValue(form,entity.Id);form.GetType().GetField("selectedGeneration",BindingFlags.Instance|BindingFlags.NonPublic).SetValue(form,entity.Generation);Call(form,"RefreshState");Check(((TextBox)Field(form,"selection")).Text.Contains("#"+entity.Id),"selection details correspond to identity");}
    var filter=(ComboBox)Field(form,"player");filter.SelectedIndex=1;Check(filter.Items.Count==9,"player filter includes all eight slots");filter.SelectedIndex=0;((CheckBox)Field(form,"orders")).Checked=true;Draw(form,Path.Combine(args[1],"viewer-full.png"));
    for(int i=0;i<replay.Events.Length/32;i++){uint hp=replay.U(i,4);if(replay.U(i,0)==8&&(hp&65535)>(hp>>16)&&(replay.U(i,7)&0x80000000u)==0){Call(form,"SetPosition",(replay.U(i,1)-replay.InitialFrame+8)/16.0);Check(((ReplayViewState)Field(form,"state")).RecentDamage.Count>0,"measured HP event available for visual inspection");Draw(form,Path.Combine(args[1],"viewer-combat.png"));break;}}
    Call(form,"Toggle");Check(((System.Windows.Forms.Timer)Field(form,"timer")).Enabled,"play transport starts");Call(form,"Toggle");Check(!((System.Windows.Forms.Timer)Field(form,"timer")).Enabled,"pause transport stops");
    Call(form,"SetPosition",0.0);Check(((ReplayViewState)Field(form,"state")).Frame==replay.InitialFrame,"backward seek reaches start");Call(form,"SetPosition",model.DurationSeconds);Check(((ReplayViewState)Field(form,"state")).Frame==replay.StopFrame,"forward seek reaches end");
    var review=ReplayAiAnalysis.Build(replay);var finding=review.Findings.FirstOrDefault(x=>x.Frame>replay.InitialFrame);if(finding!=null){form.InspectFinding(finding);Check(((ReplayViewState)Field(form,"state")).Frame==finding.Frame,"AI finding inspection seeks to exact recorded frame");Check(!((CheckBox)Field(form,"follow")).Checked&&filter.SelectedIndex==0,"finding inspection clears follow and player filter");}

    var inspectionState=(ReplayViewState)Field(form,"state");var inspected=inspectionState.Entities.Values.FirstOrDefault(x=>x.Category==2);if(inspected!=null){form.InspectFinding(new ReplayAiFinding{Frame=inspectionState.Frame,Player=inspected.Owner,Actor=inspected.Id,ActorGeneration=inspected.Generation+1});Check((int)Field(form,"selected")==-1,"reused actor generation cannot select a different unit");form.InspectFinding(new ReplayAiFinding{Frame=inspectionState.Frame,Target=inspected.Id,TargetGeneration=inspected.Generation});Check((int)Field(form,"selected")==inspected.Id,"known target identity can be inspected when actor is absent");}
    form.Size=new Size(950,650);Application.DoEvents();Draw(form,Path.Combine(args[1],"viewer-small.png"));var map=(Control)Field(form,"map");Check(map.Width>=430,"minimum layout preserves useful map width");Check(map.Parent.RectangleToScreen(map.Parent.ClientRectangle).Right<=form.RectangleToScreen(form.ClientRectangle).Right,"map split stays within window");form.Close();
   }
   using(var lab=new LabForm()){ShowInactive(lab);Draw(lab,Path.Combine(args[1],"replay-lab.png"));Check(lab.Controls.Count>0,"Replay Lab main layout renders");lab.Close();}
   Console.WriteLine("PASS "+checks+" viewer transport/layout checks; screenshots rendered without attaching to a game.");
  }
 }
}
