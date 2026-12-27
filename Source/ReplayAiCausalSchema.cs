using System;using System.IO;
namespace WarWindReplayLab {
 public static class ReplayAiCausalSchema {
  static bool Unit(uint id){return id>0&&id<2048;}static bool Player(uint p){return p>0&&p<=8;}static bool Point(uint p){return p==UInt32.MaxValue||((p&65535)<192&&(p>>16)<192);}static bool Count(uint n){return n==UInt32.MaxValue||n<2048;}
  public static void ValidateEvent(ReplayFile f,int i){
   uint k=f.U(i,0),a=f.U(i,2),d=f.U(i,3),v=f.U(i,4),tile=f.U(i,5),c=f.U(i,6),x=f.U(i,7);bool ok=f.Format>=7;
   if(k==25){uint family=tile&65535;ok=ok&&a>0&&a<=1048576&&v==(uint)i&&(tile&0xfffe0000u)==0&&family>=1&&family<=6&&((family==1||family==4||family==6)?Player(c):Unit(c));if(family==1)ok=ok&&(x<48||x==255);if(family==6)ok=ok&&(x&255)<48&&((x>>8)==1||(x>>8)==2);}
   else if(k==26){uint p=d&255,op=(d>>8)&255,reason=(d>>16)&255;ok=ok&&a>0&&a<=1048576&&Player(p)&&(d>>24)==0&&(op<48||op==255)&&reason<=9&&v<2048&&c==0&&x==0;if(op==255)ok=ok&&(reason==0||reason==4||reason==5||reason==6);}
   else if(k==27)ok=ok&&a>0&&a<=1048576&&Count(d)&&Count(v)&&Count(tile)&&(c==UInt32.MaxValue||c<48)&&(x==UInt32.MaxValue||x<=1);
   else if(k==28){uint sub=d&255,owner=(d>>8)&255;ok=ok&&Unit(a)&&sub<=2&&owner<=8&&v<=65535&&x>0&&x<=1048576;if(sub<2)ok=ok&&Point(tile);else ok=ok&&c==12;}
   else if(k==29)ok=ok&&Unit(a)&&Player(d&255)&&(d>>21)==0&&v<=65535&&Point(tile)&&x>0&&x<=1048576;
   else if(k==30){uint sub=d&255,owner=(d>>8)&255,resource=(d>>16)&255;ok=ok&&Unit(a)&&sub<=3&&Player(owner)&&resource<=2&&Point(tile)&&x>0&&x<=1048576;if(sub==0)ok=ok&&(c==UInt32.MaxValue||c<=65535);if(sub==3)ok=ok&&v>0&&v<=255;}
   else if(k==31){ok=ok&&Player(a)&&d<=2&&x>0&&x<=1048576;if(d==0)ok=ok&&c==0;else if(d==1)ok=ok&&tile>=v&&c==tile-v;else if(d==2)ok=ok&&v>=tile&&c==v-tile;}
   else if(k==32)ok=f.Format>=8&&Unit(a)&&Player(d&255)&&Unit(c)&&v<2048&&Point(tile)&&(x&65535)<2048&&(x>>16)<2048;
   else if(k==33)ok=f.Format>=8&&Unit(a)&&Player(d&255)&&((d>>8)&255)<=5&&Unit(v)&&Point(tile)&&Point(c)&&x>0&&x<255;
   else ok=false;
   if(!ok)throw new InvalidDataException("Invalid causal AI diagnostic event at index "+i+".");
  }
 }
}
