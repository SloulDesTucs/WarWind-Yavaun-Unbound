// Shared read-only value formatting for the classic statistics view and Enhanced HUD.
#pragma once
static char* StatNumber(char*p,int n){if(n<0){*p++='-';n=-n;}if(n>=10)p=StatNumber(p,n/10);*p++='0'+n%10;return p;}
static bool PreciseStatValue(int id,int kind,char*out){
 if(id<1||id>=2048||kind<0||kind>3)return false;U8*t=Thing(id),*u=0,*def=0;
 if(t[1]==2){if(t[0]>70||Word(t,2)>=255||Word(Unit(id),0)!=id)return false;u=Unit(id);def=(U8*)(0x4b3c38+t[0]*32);}
 else if(t[1]==3){if(t[0]>5||Word(t,2)>=100||Word(Truck(id),0)!=id)return false;def=(U8*)(0x4b4804+t[0]*28);}else return false;
 char*p=out;
 if(kind==2){int armor=u?u[27]:def[27];if(u)for(int slot=22;slot<=24;slot+=2){int item=Word(u,slot);if(item>0&&item<2048&&Thing(item)[0]==6){armor+=2;break;}}p=StatNumber(p,armor);}
 else if(kind==3){if(!u)return false;int level=u[30];if(level>4)level=4;const char*names[]={"Normal","Masked","Disguised","Hidden","Invisible"};const char*name=names[level];while(*name)*p++=*name++;*p++=' ';*p++='(';*p++='0'+level;*p++=')';}
 else {U8*roll=def+(u?(kind?7:4):(kind?20:17));int a=roll[0],b=roll[1],bonus=roll[2];if(!a&&!b&&!bonus){*p++='0';}
  else {if(b<=a)return false;if(u&&u[26])bonus+=5;
   if(u&&kind)for(int slot=22;slot<=24;slot+=2){int item=Word(u,slot);if(item>0&&item<2048&&Thing(item)[0]==9){bonus+=7;break;}}
   if(t[27]==2)bonus+=10;else if(t[27]==6)bonus+=6;
   p=StatNumber(p,a+1+bonus);*p++='-';p=StatNumber(p,b+bonus);
  }
 }
 if(kind==1){U8*roll=def+(u?7:20);int range=(roll[0]||roll[1]||roll[2])?def[u?13:16]:0;if(u&&range>1&&t[27]==6)range+=4;*p++=' ';*p++='(';p=StatNumber(p,range);*p++=')';}
 *p=0;return true;
}
