#include <windows.h>
#include <cstdio>
#include <cstring>
#include "VehicleGather-Source.cpp"
static int checks,forwards;
static void Check(bool ok,const char*s){++checks;if(!ok){printf("FAIL %s\n",s);ExitProcess(1);}}
static LRESULT WINAPI Forward(HWND,UINT,WPARAM,LPARAM){++forwards;return 123;}
static void Message(unsigned key,unsigned flags=0){ReplayWindowEntry(0,WM_KEYDOWN,key,flags);}
static void Open(const char*draft=""){*(U8*)0x5440da=0;Message(0);*(U8*)0x5440da=1;*(U8*)0x5440dc=0;*(U8*)0x5440db=50;*(U32*)0x5424a0=0x544074;strcpy((char*)0x544074,draft);}
static void Send(const char*text){Open(text);Message(13);}
int main(){SetErrorMode(0x8003);if(VirtualAlloc((void*)0x400000,0x270000,0x3000,PAGE_EXECUTE_READWRITE)!=(void*)0x400000)return 77;
 *(U8*)0x656000=0xe9;*(U32*)0x656001=(U32)Forward-0x656005;
 Send("xy");Check(chatHistoryCount==1&&!strcmp(chatHistory[0],"xy"),"Enter stores sent text");Open("draft");int before=forwards;Message(38);Check(!strcmp((char*)0x544074,"xy")&&forwards==before,"Up recalls last text and does not reach native camera input");Message(40);Check(!strcmp((char*)0x544074,"draft"),"Down restores unfinished draft");
 Message(27);Check(chatHistoryCount==1,"Escape never stores draft");Send("");Check(chatHistoryCount==1,"empty sends excluded");Send("xy");Check(chatHistoryCount==2,"repeated sends remain separate history entries");
 for(int n=0;n<12;++n){char b[20];sprintf(b,"message%d",n);Send(b);}Check(chatHistoryCount==10&&!strcmp(chatHistory[9],"message2"),"only ten latest distinct sends retained");
 Open();for(int n=11;n>=2;--n){Message(38);char b[20];sprintf(b,"message%d",n);Check(!strcmp((char*)0x544074,b),"Up walks older messages in order");}Message(38);Check(!strcmp((char*)0x544074,"message2"),"history stops at oldest entry");Message(40);Check(!strcmp((char*)0x544074,"message3"),"Down walks newer messages");
 int index=chatHistoryIndex;Message(38,0x40000000);Check(chatHistoryIndex==index,"key auto-repeat does not skip messages");before=forwards;ReplayWindowEntry(0,WM_KEYUP,38,0);Check(forwards==before,"arrow release consumed while typing");
 Open();*(U8*)0x5440db=5;Message(38);Check(!strcmp((char*)0x544074,"mess"),"recall respects current native input capacity");
 Open();*(U32*)0x4b2648=1;before=forwards;Message(38);Check(forwards==before+1,"modal dialogs excluded");*(U32*)0x4b2648=0;
 Open();*(U32*)0x5424a0=0x544100;before=forwards;Message(38);Check(forwards==before+1,"other text fields excluded");Open();*(U8*)0x5440da=0;before=forwards;Message(38);Check(forwards==before+1,"normal camera arrows unchanged outside text entry");
 for(int mode=0;mode<5;++mode){*(U32*)0x4b66ec=mode;Open();Message(38);Check(!strcmp((char*)0x544074,"message11"),"history shared across game modes");}
 Open("edited");Message(13,0x40000000);Check(!strcmp(chatHistory[0],"message11"),"Enter auto-repeat does not record");*(U8*)0x5440dc=1;Message(13);Check(!strcmp(chatHistory[0],"message11"),"pending submit not duplicated");
 printf("PASS %d chat history and real window-entry routing checks\n",checks);return 0;}
