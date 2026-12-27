// Native modal dialog, using the setup palette and font. Changes commit on Apply.
static int raceDialogOwner,raceDialogChoice,raceDialogCount;
static void RacePresetApply(int window,int choice){
 int count=TeamSupportedCount();if(!TeamPresetAllowed(window)||!RacePresetAllowed(choice,count))return;
 int rank=0;for(int i=0;i<8;++i)if(*(U8*)(0x6127c5+i*42)){
  int race=RacePresetRace(choice,rank,count);teamChoices[i]=RacePresetTeam(choice,rank,count);++rank;
  *(U8*)(0x61a159+i*14)=(U8)race;
  TeamSend()(TeamItem()(window,410+i),CB_SETCURSEL,race,0);
  TeamSend()(TeamItem()(window,480+i),CB_SETCURSEL,teamChoices[i],0);
 }
 int colours[8];if(RacePresetColours(choice,count,colours)){
  int activeRank=0,inactiveRank=count;
  for(int i=0;i<8;++i)playerColours[i]=colours[*(U8*)(0x6127c5+i*42)?activeRank++:inactiveRank++];
  for(int i=0;i<8;++i)ColourSyncCombo(TeamItem()(window,520+i),playerColours[i]);
 }
 racePresetChoice=choice;teamPresetChoice=RacePresetTeamCount(choice)==0?0:RacePresetTeamCount(choice)-1;
 TeamSend()(TeamItem()(window,510),CB_SETCURSEL,teamPresetChoice,0);
 Native(0x486a9c,window); // Re-evaluate Play with the final player selections.
}
static INT_PTR CALLBACK RacePresetDialog(HWND dialog,UINT message,WPARAM wParam,LPARAM lParam){
 if(message==WM_INITDIALOG){
  RECT owner;SETUP_API(BOOL(WINAPI*)(HWND,LPRECT),"USER32.dll","GetWindowRect")((HWND)raceDialogOwner,&owner);
  // Two columns: alliances / duels above, four-team / three-team below.
  // Measure the existing UI font so the full preset names determine the width.
  HDC measure=SETUP_API(HDC(WINAPI*)(HWND),"USER32.dll","GetDC")(dialog);
  HGDIOBJ oldFont=SETUP_API(HGDIOBJ(WINAPI*)(HDC,HGDIOBJ),"GDI32.dll","SelectObject")(measure,setupFont);
  int leftWidth=0,rightWidth=0,rowHeight=30;
  for(int i=1;i<RacePresetCount;++i){
   const char*name=racePresets[i].name;int length=0;while(name[length])++length;SIZE size={};
   SETUP_API(BOOL(WINAPI*)(HDC,LPCSTR,int,LPSIZE),"GDI32.dll","GetTextExtentPoint32A")(measure,name,length,&size);
   bool left=(i>=1&&i<=4)||i>=13;
   if(left&&size.cx+42>leftWidth)leftWidth=size.cx+42;
   if(!left&&size.cx+42>rightWidth)rightWidth=size.cx+42;
   if(size.cy+10>rowHeight)rowHeight=size.cy+10;
  }
  SETUP_API(HGDIOBJ(WINAPI*)(HDC,HGDIOBJ),"GDI32.dll","SelectObject")(measure,oldFont);
  SETUP_API(int(WINAPI*)(HWND,HDC),"USER32.dll","ReleaseDC")(dialog,measure);
  int gap=42,width=leftWidth+rightWidth+gap+40;
  int firstY=48+rowHeight+rowHeight/2,secondY=firstY+6*rowHeight;
  int buttonsY=secondY+5*rowHeight,height=buttonsY+58;
  RECT work={};SETUP_API(BOOL(WINAPI*)(UINT,UINT,PVOID,UINT),"USER32.dll","SystemParametersInfoA")(SPI_GETWORKAREA,0,&work,0);
  int x=owner.left+(owner.right-owner.left-width)/2,y=owner.top+(owner.bottom-owner.top-height)/2;
  if(x<work.left)x=work.left;if(x+width>work.right)x=work.right-width;
  if(y<work.top)y=work.top;if(y+height>work.bottom)y=work.bottom-height;
  SETUP_API(BOOL(WINAPI*)(HWND,HWND,int,int,int,int,UINT),"USER32.dll","SetWindowPos")(dialog,HWND_TOP,x,y,width,height,SWP_NOACTIVATE);
  HWND heading=SETUP_API(HWND(WINAPI*)(DWORD,LPCSTR,LPCSTR,DWORD,int,int,int,int,HWND,HMENU,HINSTANCE,LPVOID),"USER32.dll","CreateWindowExA")(0,"STATIC","Race & team presets",WS_CHILD|WS_VISIBLE|SS_NOPREFIX,20,14,width-40,25,dialog,(HMENU)900,0,0);
  TeamSend()((int)heading,WM_SETFONT,(U32)setupFont,1);
  for(int i=0;i<RacePresetCount;++i){
   int col=0,row=0,top=firstY;
   if(i==0)top=48;
   else if(i<=4)row=i-1;
   else if(i<=8){col=1;row=i-5;}
   else if(i<=12){col=1;row=i-9;top=secondY;}
   else{row=i-13;top=secondY;}
   HWND control=SETUP_API(HWND(WINAPI*)(DWORD,LPCSTR,LPCSTR,DWORD,int,int,int,int,HWND,HMENU,HINSTANCE,LPVOID),"USER32.dll","CreateWindowExA")(0,"BUTTON",racePresets[i].name,WS_CHILD|WS_VISIBLE|WS_TABSTOP|BS_OWNERDRAW,20+(col?leftWidth+gap:0),top+row*rowHeight,col?rightWidth:leftWidth,rowHeight,dialog,(HMENU)(910+i),0,0);
   TeamSend()((int)control,WM_SETFONT,(U32)setupFont,1);
   SETUP_API(BOOL(WINAPI*)(HWND,BOOL),"USER32.dll","EnableWindow")(control,RacePresetAllowed(i,raceDialogCount));
  }
  for(int i=0;i<2;++i){HWND control=SETUP_API(HWND(WINAPI*)(DWORD,LPCSTR,LPCSTR,DWORD,int,int,int,int,HWND,HMENU,HINSTANCE,LPVOID),"USER32.dll","CreateWindowExA")(0,"BUTTON",i==0?"Apply":"Cancel",WS_CHILD|WS_VISIBLE|WS_TABSTOP|BS_OWNERDRAW,i==0?width-252:width-132,buttonsY,112,34,dialog,(HMENU)(i==0?IDOK:IDCANCEL),0,0);TeamSend()((int)control,WM_SETFONT,(U32)setupFont,1);}
  return TRUE;
 }
 if(message==WM_COMMAND){int id=LOWORD(wParam);
  if(id>=910&&id<910+RacePresetCount&&RacePresetAllowed(id-910,raceDialogCount)){
   raceDialogChoice=id-910;
   for(int i=0;i<RacePresetCount;++i)SETUP_API(BOOL(WINAPI*)(HWND,const RECT*,BOOL),"USER32.dll","InvalidateRect")((HWND)TeamItem()((int)dialog,910+i),0,FALSE);
   return TRUE;
  }
  if(id==IDOK){RacePresetApply(raceDialogOwner,raceDialogChoice);SETUP_API(BOOL(WINAPI*)(HWND,INT_PTR),"USER32.dll","EndDialog")(dialog,1);return TRUE;}
  if(id==IDCANCEL){SETUP_API(BOOL(WINAPI*)(HWND,INT_PTR),"USER32.dll","EndDialog")(dialog,0);return TRUE;}
 }
 if(message==WM_CLOSE){SETUP_API(BOOL(WINAPI*)(HWND,INT_PTR),"USER32.dll","EndDialog")(dialog,0);return TRUE;}
 if(message==WM_CTLCOLORDLG||message==WM_CTLCOLORSTATIC||message==WM_CTLCOLORBTN||message==WM_CTLCOLORLISTBOX){HDC dc=(HDC)wParam;SETUP_API(COLORREF(WINAPI*)(HDC,COLORREF),"GDI32.dll","SetTextColor")(dc,RGB(219,222,173));SETUP_API(COLORREF(WINAPI*)(HDC,COLORREF),"GDI32.dll","SetBkColor")(dc,RGB(45,39,31));return (INT_PTR)setupBrush;}
 if(message==WM_DRAWITEM){DRAWITEMSTRUCT*d=(DRAWITEMSTRUCT*)lParam;if(!d)return FALSE;bool option=d->CtlID>=910&&d->CtlID<910+RacePresetCount;
  SETUP_API(int(WINAPI*)(HDC,const RECT*,HBRUSH),"USER32.dll","FillRect")(d->hDC,&d->rcItem,setupBrush);
  RECT text=d->rcItem;bool enabled=!(d->itemState&ODS_DISABLED)&&(!option||RacePresetAllowed((int)d->CtlID-910,raceDialogCount));
  if(option){RECT mark=text;mark.left+=3;mark.top+=(mark.bottom-mark.top-16)/2;mark.right=mark.left+16;mark.bottom=mark.top+16;SETUP_API(BOOL(WINAPI*)(HDC,LPRECT,UINT,UINT),"USER32.dll","DrawFrameControl")(d->hDC,&mark,DFC_BUTTON,DFCS_BUTTONRADIO|(raceDialogChoice==(int)d->CtlID-910?DFCS_CHECKED:0)|(enabled?0:DFCS_INACTIVE));text.left+=30;}
  else SETUP_API(BOOL(WINAPI*)(HDC,LPRECT,UINT,UINT),"USER32.dll","DrawEdge")(d->hDC,&text,(d->itemState&ODS_SELECTED)?EDGE_SUNKEN:EDGE_RAISED,BF_RECT);
  SETUP_API(COLORREF(WINAPI*)(HDC,COLORREF),"GDI32.dll","SetTextColor")(d->hDC,enabled?RGB(219,222,173):RGB(125,126,110));SETUP_API(int(WINAPI*)(HDC,int),"GDI32.dll","SetBkMode")(d->hDC,TRANSPARENT);
  SETUP_API(HGDIOBJ(WINAPI*)(HDC,HGDIOBJ),"GDI32.dll","SelectObject")(d->hDC,setupFont);
  const char*label=option?racePresets[d->CtlID-910].name:d->CtlID==IDOK?"Apply":"Cancel";
  SETUP_API(int(WINAPI*)(HDC,LPCSTR,int,LPRECT,UINT),"USER32.dll","DrawTextA")(d->hDC,label,-1,&text,DT_NOPREFIX|DT_VCENTER|DT_SINGLELINE|(option?DT_LEFT:DT_CENTER));
  if(d->itemState&ODS_FOCUS)SETUP_API(BOOL(WINAPI*)(HDC,const RECT*),"USER32.dll","DrawFocusRect")(d->hDC,&d->rcItem);return TRUE;
 }
 return FALSE;
}
static void RacePresetOpen(int window){
 int count=TeamSupportedCount();if(!TeamPresetAllowed(window)||!RacePresetAllowed(0,count))return;
 raceDialogOwner=window;raceDialogCount=count;raceDialogChoice=RacePresetAllowed(racePresetChoice,count)?racePresetChoice:0;
 struct Template{DLGTEMPLATE dialog;WORD menu,kind,title;} data={};data.dialog.style=WS_POPUP|WS_BORDER|DS_MODALFRAME;data.dialog.cx=400;data.dialog.cy=220;
 SETUP_API(INT_PTR(WINAPI*)(HINSTANCE,LPCDLGTEMPLATEA,HWND,DLGPROC,LPARAM),"USER32.dll","DialogBoxIndirectParamA")(0,&data.dialog,(HWND)window,RacePresetDialog,0);
}
