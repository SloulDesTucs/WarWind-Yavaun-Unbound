// One process-wide history shared by campaign, scenario and community matches.
// Only the native mission chat buffer is touched; names, saves and dialogs are excluded.
static char chatHistory[10][101],chatHistoryDraft[101];
static int chatHistoryCount,chatHistoryIndex=-1;
static bool chatHistoryActive;
static void ChatHistoryCopy(char*dst,const char*src,int limit){int n=0;while(n<limit&&src[n]){dst[n]=src[n];++n;}dst[n]=0;}
static void ChatHistoryRemember(const char*text){
 if(!text[0])return;
 for(int n=chatHistoryCount<10?chatHistoryCount:9;n>0;--n)ChatHistoryCopy(chatHistory[n],chatHistory[n-1],100);
 ChatHistoryCopy(chatHistory[0],text,100);if(chatHistoryCount<10)++chatHistoryCount;
}
static bool ChatHistoryInput(unsigned message,unsigned key,unsigned flags){
 bool active=*(U8*)0x5440da&&*(U32*)0x5424a0==0x544074&&!*(U32*)0x4b2648;
 if(!active){chatHistoryActive=false;chatHistoryIndex=-1;return false;}
 if(!chatHistoryActive){chatHistoryActive=true;chatHistoryIndex=-1;chatHistoryDraft[0]=0;}
 if(message!=0x100&&message!=0x101)return false;
 char*text=(char*)0x544074;
 if(key==38||key==40){
  if(message==0x101||(flags&0x40000000u))return true;
  if(!chatHistoryCount)return true;
  if(key==38){if(chatHistoryIndex<0)ChatHistoryCopy(chatHistoryDraft,text,100);if(chatHistoryIndex<chatHistoryCount-1)++chatHistoryIndex;}
  else if(chatHistoryIndex>=0)--chatHistoryIndex;
  else return true;
  int limit=*(U8*)0x5440db;if(limit<1)return true;if(limit>101)limit=101;
  ChatHistoryCopy(text,chatHistoryIndex<0?chatHistoryDraft:chatHistory[chatHistoryIndex],limit-1);
  return true;
 }
 if(message==0x100&&key==13&&!(flags&0x40000000u)&&!*(U8*)0x5440dc){ChatHistoryRemember(text);chatHistoryIndex=-1;}
 if(message==0x100&&key==27)chatHistoryIndex=-1;
 return false; // Sending, editing and cancelling remain native operations.
}
