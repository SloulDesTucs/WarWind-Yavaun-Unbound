// Included by saveload.cpp: the map setup shares its DirectDraw presentation,
// palette, native font, cursor and adjusted mouse route, not Windows painting.
bool g_setupEnabled=false;
struct SetupScreenState {
 HWND window=nullptr;bool original=false,nameFocus=false,durationFocus=false,durationSelectAll=false,unlimited=true,lastStand=false,convoy=false,bankFocus=false,bankSelectAll=false,done=false;int result=2,top=0,hover=-1,popup=0,popupTop=0,popupChoice=0;
 int startCount=0,startX[8]={},startY[8]={},startOwner[8]={},startNumber[8]={};char startMessage[96]={};
 Rect popupRect={};char name[52]={},bank[5]="5000",duration[4]="35";std::vector<std::string> maps;std::vector<std::string> options;std::vector<BYTE> preview;int previewMap=-2;
} g_setup;
const Rect qCommunity={14,30,180,20},qOriginal={202,30,180,20},qName={394,30,210,20};
const Rect qDuration={246,426,62,16},qUnlimited={314,426,88,16};
const Rect qSelectMap={246,96,154,16};
const Rect qMapType={246,78,154,16};
const Rect qGoal={246,114,154,16};
const Rect qTeamCount={246,132,154,16};
const Rect qBank={246,150,154,16};
const Rect qMaps={14,76,224,84},qPreview={410,66,194,194},qPlay={420,422,88,22},qCancel={516,422,88,22};
const char* qTypes[7]={"Scenario","Rabbit","Skirmish","Seven vs. Computer","Battle Royal","Scavenger Hunt","Escort"};
HWND QControl(int id){return GetDlgItem(g_setup.window,id);}
std::string QComboText(int id,int row){char text[512]={};HWND control=QControl(id);if(row>=0&&SendMessageA(control,CB_GETLBTEXTLEN,row,0)<(int)sizeof(text))SendMessageA(control,CB_GETLBTEXT,row,(LPARAM)text);return text;}
std::string QChoice(int id){return QComboText(id,(int)SendMessageA(QControl(id),CB_GETCURSEL,0,0));}
void QPreview(){
 int mode=(int)SendMessageA(g_setup.window,0x8137,1,0);g_setup.lastStand=mode!=0;g_setup.convoy=mode==2;if(!g_setup.lastStand)g_setup.durationFocus=false;
 int map=(int)SendMessageA(QControl(300),CB_GETCURSEL,0,0);if(map==g_setup.previewMap)return;g_setup.previewMap=map;g_setup.preview.clear();g_setup.startCount=0;g_setup.startMessage[0]=0;
 const int* starts=(const int*)SendMessageA(g_setup.window,0x8134,0,0);if(starts&&starts[0]>=0&&starts[0]<=8){g_setup.startCount=starts[0];for(int i=0;i<g_setup.startCount;++i){g_setup.startX[i]=starts[1+i];g_setup.startY[i]=starts[9+i];g_setup.startOwner[i]=g_setup.startNumber[i]=starts[17+i];}}
 const DWORD* pixels=(const DWORD*)SendMessageA(g_setup.window,0x8131,0,0);if(!pixels)return;
 PALETTEENTRY palette[256]={};if(!PaletteRead(palette))return;std::vector<std::pair<DWORD,BYTE>> colors;
 g_setup.preview.resize(192*192);for(int i=0;i<192*192;++i){DWORD rgb=pixels[i];auto found=std::find_if(colors.begin(),colors.end(),[&](const std::pair<DWORD,BYTE>&p){return p.first==rgb;});BYTE value;
 if(found!=colors.end())value=found->second;else{value=PaletteNearest(palette,(rgb>>16)&255,(rgb>>8)&255,rgb&255);colors.push_back({rgb,value});}g_setup.preview[i]=value;}
}
void QSelect(int row){int count=(int)g_setup.maps.size();if(row<0||row>=count)return;SendMessageA(QControl(300),CB_SETCURSEL,row,0);SendMessageA(g_setup.window,WM_COMMAND,MAKEWPARAM(300,CBN_SELCHANGE),(LPARAM)QControl(300));if(row<g_setup.top)g_setup.top=row;if(row>=g_setup.top+6)g_setup.top=row-5;g_setup.previewMap=-2;QPreview();}
void QScan(){g_setup.lastStand=false;g_setup.durationFocus=false;g_setup.maps.clear();int count=(int)SendMessageA(QControl(300),CB_GETCOUNT,0,0);for(int i=0;i<count;++i)g_setup.maps.push_back(QComboText(300,i));g_setup.top=0;g_setup.previewMap=-2;if(count>0)QSelect(count-1);else g_setup.preview.clear();}
void QTab(bool original){if(original==g_setup.original)return;g_setup.original=original;g_setup.popup=0;SendMessageA(g_setup.window,WM_COMMAND,original?502:501,0);QScan();}
Rect QField(int row,int column){return {column==0?78:column==1?224:column==2?360:478,296+row*16,column==0?140:column==1?130:column==2?112:126,15};}
Rect QFilter(int id){int row=0;for(int i=0;i<id;++i)if(i!=2)++row;return {14+(row%2)*196,172+(row/2)*18,190,16};}
void QDrawStartMarkers(){
 if(!g_setup.startCount)return;Pixels p;if(!Lock(g_s.panel,0,&p))return;
 const int radius=7,radius2=radius*radius;
 for(int i=0;i<g_setup.startCount;++i){
  int cx=qPreview.x+1+g_setup.startX[i],cy=qPreview.y+1+g_setup.startY[i];
  for(int dy=-radius;dy<=radius;++dy)for(int dx=-radius;dx<=radius;++dx){
   int d=dx*dx+dy*dy;if(d>radius2)continue;int x=cx+dx,y=cy+dy;
   if(x<qPreview.x+1||x>=qPreview.x+qPreview.w-1||y<qPreview.y+1||y>=qPreview.y+qPreview.h-1)continue;
   p.bits[y*p.pitch+x]=(d>=radius2-10)?g_s.tone[kPale]:g_s.tone[kWell];
  }
 }
 g_s.panel->Unlock(nullptr);
}
void QDropdown(int id,const Rect&field){if(!IsWindowEnabled(QControl(id)))return;g_setup.popup=id;g_setup.options.clear();int count=(int)SendMessageA(QControl(id),CB_GETCOUNT,0,0);for(int i=0;i<count;++i)g_setup.options.push_back(QComboText(id,i));int height=(std::min)(count,10)*16+4;int y=field.y+field.h;if(y+height>448)y=field.y-height;g_setup.popupRect={field.x,y,field.w,height};g_setup.popupChoice=(int)SendMessageA(QControl(id),CB_GETCURSEL,0,0);g_setup.popupTop=Clamp(g_setup.popupChoice-9,0,(std::max)(0,count-10));}
void QPick(int index){int id=g_setup.popup;if(index<0||index>=(int)g_setup.options.size())return;if(id==300){g_setup.popup=0;QSelect(index);return;}SendMessageA(QControl(id),CB_SETCURSEL,index,0);SendMessageA(g_setup.window,WM_COMMAND,MAKEWPARAM(id,CBN_SELCHANGE),(LPARAM)QControl(id));g_setup.popup=0;if(id==529)QScan();}
bool QLaunch(){
 if(!IsWindowEnabled(QControl(8)))return false;
 if(g_setup.lastStand){SendMessageA(QControl(507),BM_SETCHECK,g_setup.unlimited?BST_CHECKED:BST_UNCHECKED,0);SetWindowTextA(QControl(508),g_setup.duration);if((int)SendMessageA(g_setup.window,0x8137,0,0)==-2){strcpy_s(g_setup.startMessage,"Enter 1-180 minutes or select Unlimited.");return false;}}
 SetWindowTextA(QControl(505),g_setup.bank);if((int)SendMessageA(g_setup.window,0x8136,0,0)==-2){strcpy_s(g_setup.startMessage,"Enter starting resources from 0 to 9999.");return false;}
 int result=(int)SendMessageA(g_setup.window,0x8135,0,(LPARAM)g_setup.startNumber);
 if(result!=1){strcpy_s(g_setup.startMessage,result<0?"Cannot prepare this starting layout. Try again.":"Each player number must appear exactly once.");return false;}
 SetWindowTextA(QControl(503),g_setup.name);g_setup.done=true;g_setup.result=1;return true;
}
void QStartClick(int x,int y,bool decrease){
 if(!qPreview.Has(x,y))return;
 for(int i=0;i<g_setup.startCount;++i){int dx=x-(qPreview.x+1+g_setup.startX[i]),dy=y-(qPreview.y+1+g_setup.startY[i]);if(dx*dx+dy*dy>49)continue;
  if(decrease){int previous=0,last=0;for(int j=0;j<g_setup.startCount;++j){int n=g_setup.startOwner[j];last=(std::max)(last,n);if(n<g_setup.startNumber[i])previous=(std::max)(previous,n);}g_setup.startNumber[i]=previous?previous:last;}else{int next=9,first=9;for(int j=0;j<g_setup.startCount;++j){int n=g_setup.startOwner[j];first=(std::min)(first,n);if(n>g_setup.startNumber[i])next=(std::min)(next,n);}g_setup.startNumber[i]=next==9?first:next;}
  g_setup.startMessage[0]=0;return;
 }
}
void QClick(int x,int y){
 if(qPreview.Has(x,y)&&!g_setup.popup){QStartClick(x,y,false);return;}
 if(g_setup.popup){if(g_setup.popupRect.Has(x,y))QPick(g_setup.popupTop+(y-g_setup.popupRect.y-2)/16);else g_setup.popup=0;return;}
 if(g_setup.lastStand&&qUnlimited.Has(x,y)){g_setup.unlimited=!g_setup.unlimited;g_setup.durationFocus=false;g_setup.bankFocus=false;g_setup.nameFocus=false;g_setup.startMessage[0]=0;return;}
 g_setup.durationFocus=g_setup.lastStand&&!g_setup.unlimited&&qDuration.Has(x,y);g_setup.durationSelectAll=g_setup.durationFocus;if(g_setup.durationFocus){g_setup.bankFocus=false;g_setup.nameFocus=false;return;}
 g_setup.bankFocus=qBank.Has(x,y);g_setup.bankSelectAll=g_setup.bankFocus;if(g_setup.bankFocus){g_setup.nameFocus=false;return;}
 g_setup.nameFocus=qName.Has(x,y);if(g_setup.nameFocus)return;
 if(qCommunity.Has(x,y)){QTab(false);return;}if(qOriginal.Has(x,y)){QTab(true);return;}
 if(qGoal.Has(x,y)){QDropdown(512,qGoal);return;}
 if(qTeamCount.Has(x,y)){QDropdown(510,qTeamCount);return;}
 if(qSelectMap.Has(x,y)){QDropdown(300,qSelectMap);return;}
 if(qCancel.Has(x,y)){g_setup.done=true;g_setup.result=2;return;}if(qPlay.Has(x,y)&&IsWindowEnabled(QControl(8))){QLaunch();return;}
 if(qMapType.Has(x,y)){QDropdown(529,qMapType);return;}
 for(int row=0;row<8;++row)for(int col=0;col<4;++col)if(QField(row,col).Has(x,y)){QDropdown((col==0?400:col==1?410:col==2?480:520)+row,QField(row,col));return;}
}
void QInput(const MSG&m){
 if(m.message>=WM_MOUSEFIRST&&m.message<=WM_MOUSELAST&&m.message!=WM_MOUSEWHEEL){SendMessageA(g_setup.window,0x8133,1,0);CanvasSetScreenMouse(GET_X_LPARAM(m.lParam),GET_Y_LPARAM(m.lParam));*game::mouseX=(short)GET_X_LPARAM(m.lParam);*game::mouseY=(short)GET_Y_LPARAM(m.lParam);g_s.mouseX=GET_X_LPARAM(m.lParam)-g_s.screenX;g_s.mouseY=GET_Y_LPARAM(m.lParam)-g_s.screenY;}
 if(m.message==WM_LBUTTONDOWN||m.message==WM_LBUTTONDBLCLK)QClick(g_s.mouseX,g_s.mouseY);
 if(m.message==WM_RBUTTONDOWN&&!g_setup.popup)QStartClick(g_s.mouseX,g_s.mouseY,true);
 if(m.message==WM_MOUSEWHEEL){int direction=GET_WHEEL_DELTA_WPARAM(m.wParam)>0?-1:1;if(g_setup.popup)g_setup.popupTop=Clamp(g_setup.popupTop+direction,0,(std::max)(0,(int)g_setup.options.size()-10));else g_setup.top=Clamp(g_setup.top+direction*3,0,(std::max)(0,(int)g_setup.maps.size()-6));}
 if(m.message==WM_KEYDOWN){if(m.wParam==VK_ESCAPE){if(g_setup.popup)g_setup.popup=0;else if(g_setup.durationFocus)g_setup.durationFocus=false;else if(g_setup.bankFocus)g_setup.bankFocus=false;else if(g_setup.nameFocus)g_setup.nameFocus=false;else g_setup.done=true;}
 if(m.wParam==VK_RETURN){if(g_setup.popup)QPick(g_setup.popupChoice);else if(g_setup.durationFocus)g_setup.durationFocus=false;else if(g_setup.bankFocus)g_setup.bankFocus=false;else if(g_setup.nameFocus)g_setup.nameFocus=false;else if(IsWindowEnabled(QControl(8))){QLaunch();}}
 if(m.wParam==VK_BACK&&g_setup.durationFocus){if(g_setup.durationSelectAll)g_setup.duration[0]=0;else if(g_setup.duration[0])g_setup.duration[strlen(g_setup.duration)-1]=0;g_setup.durationSelectAll=false;g_setup.startMessage[0]=0;}
 if(m.wParam==VK_BACK&&g_setup.bankFocus){if(g_setup.bankSelectAll)g_setup.bank[0]=0;else if(g_setup.bank[0])g_setup.bank[strlen(g_setup.bank)-1]=0;g_setup.bankSelectAll=false;g_setup.startMessage[0]=0;}
 if(m.wParam==VK_BACK&&g_setup.nameFocus&&g_setup.name[0])g_setup.name[strlen(g_setup.name)-1]=0;
 if(m.wParam==VK_UP||m.wParam==VK_DOWN){int delta=m.wParam==VK_UP?-1:1;if(g_setup.popup)g_setup.popupChoice=Clamp(g_setup.popupChoice+delta,0,(int)g_setup.options.size()-1);else if(!g_setup.nameFocus&&!g_setup.bankFocus&&!g_setup.durationFocus)QSelect(Clamp((int)SendMessageA(QControl(300),CB_GETCURSEL,0,0)+delta,0,(int)g_setup.maps.size()-1));}}
 if(m.message==WM_CHAR&&g_setup.durationFocus&&m.wParam>='0'&&m.wParam<='9'){if(g_setup.durationSelectAll)g_setup.duration[0]=0;g_setup.durationSelectAll=false;size_t at=strlen(g_setup.duration);if(at<3){g_setup.duration[at]=(char)m.wParam;g_setup.duration[at+1]=0;}g_setup.startMessage[0]=0;}
 if(m.message==WM_CHAR&&g_setup.bankFocus&&m.wParam>='0'&&m.wParam<='9'){if(g_setup.bankSelectAll)g_setup.bank[0]=0;g_setup.bankSelectAll=false;size_t at=strlen(g_setup.bank);if(at<4){g_setup.bank[at]=(char)m.wParam;g_setup.bank[at+1]=0;}g_setup.startMessage[0]=0;}
 if(m.message==WM_CHAR&&g_setup.nameFocus&&m.wParam>=32&&m.wParam<256&&strlen(g_setup.name)<51){size_t at=strlen(g_setup.name);g_setup.name[at]=(char)m.wParam;g_setup.name[at+1]=0;}
}
static void QSwatch(const Pixels&p,int x,int y,int w,int h,int colour){static const DWORD rgb[8]={0xff0000,0x805098,0x0074d8,0x189400,0xf0c000,0x00d8cc,0xb448c8,0x48b870};if(colour<0||colour>7)return;PALETTEENTRY palette[256]={};BYTE index=g_s.tone[kLight];if(g_active&&PaletteRead(palette)){DWORD c=rgb[colour];index=PaletteNearest(palette,c>>16,(c>>8)&255,c&255);}for(int yy=0;yy<h;++yy)memset(p.bits+(y+yy)*p.pitch+x,index,w);}
void QPaint(const Pixels&p){
 Fill(p,0,0,620,456,kBack);PlateRaised(p,0,0,620,456,Tones(),g_s.tone[kBack],false);
 Raised(p,qCommunity,g_setup.original?kMid:kLight,false);Raised(p,qOriginal,g_setup.original?kLight:kMid,false);Sunken(p,qName,g_setup.nameFocus?kMid:kWell);
 if(g_setup.lastStand){Sunken(p,qDuration,g_setup.unlimited?kBack:g_setup.durationFocus?kMid:kWell);Raised(p,qUnlimited,kMid,false);}
 Sunken(p,qMapType,kWell);
 Sunken(p,qGoal,IsWindowEnabled(QControl(512))?kWell:kBack);
 Sunken(p,qTeamCount,IsWindowEnabled(QControl(510))?kWell:kBack);
 Sunken(p,qBank,g_setup.bankFocus?kMid:kWell);
 Sunken(p,qSelectMap,kWell);
 Sunken(p,qPreview,kWell);if(!g_setup.preview.empty())for(int y=0;y<192;++y)memcpy(p.bits+(qPreview.y+1+y)*p.pitch+qPreview.x+1,&g_setup.preview[y*192],192);
 for(int row=0;row<8;++row)for(int col=0;col<4;++col)Sunken(p,QField(row,col),IsWindowEnabled(QControl((col==0?400:col==1?410:col==2?480:520)+row))?kWell:kBack);
 for(int row=0;row<8;++row)if(IsWindowEnabled(QControl(520+row))){Rect r=QField(row,3);QSwatch(p,r.x+4,r.y+4,18,7,(int)SendMessageA(QControl(520+row),CB_GETCURSEL,0,0));}
 Raised(p,qPlay,IsWindowEnabled(QControl(8))?kMid:kBack,false);Raised(p,qCancel,kMid,false);
}
void QPrint(){
 PrintCentred(0,10,620,"Game setup");PrintCentred(qCommunity.x,35,qCommunity.w,"Community Maps");PrintCentred(qOriginal.x,35,qOriginal.w,"Original game maps");PrintClipped(qName.x+5,35,g_setup.name,qName.w-10);PrintAt(qName.x,16,"Player name");

 
 PrintAt(16,100,"Select map:");PrintClipped(qSelectMap.x+4,qSelectMap.y+4,g_setup.maps.empty()?"No maps available":QChoice(300).c_str(),qSelectMap.w-16);PrintAt(qSelectMap.x+qSelectMap.w-10,qSelectMap.y+4,"v");
 PrintAt(16,82,"Map type");PrintClipped(qMapType.x+4,qMapType.y+4,QChoice(529).c_str(),qMapType.w-16);PrintAt(qMapType.x+qMapType.w-10,qMapType.y+4,"v");
 if(g_setup.preview.empty())PrintWrapped(422,140,170,12,4,"Select a map to see its terrain.");PrintClipped(14,57,"Notice: Left/right-click a start to increase/decrease its number.",390);
 QDrawStartMarkers();
 for(int i=0;i<g_setup.startCount;++i){int x=qPreview.x+1+g_setup.startX[i],y=qPreview.y+1+g_setup.startY[i];char number[2]={(char)(g_setup.startNumber[i]?'0'+g_setup.startNumber[i]:'?'),0};PrintCentred(x-7,y-4,15,number);}
 PrintAt(16,118,"Goal");PrintClipped(qGoal.x+4,qGoal.y+4,QChoice(512).c_str(),qGoal.w-16);if(IsWindowEnabled(QControl(512)))PrintAt(qGoal.x+qGoal.w-10,qGoal.y+4,"v");
 PrintAt(16,136,"Number of teams");PrintClipped(qTeamCount.x+4,qTeamCount.y+4,QChoice(510).c_str(),qTeamCount.w-16);if(IsWindowEnabled(QControl(510)))PrintAt(qTeamCount.x+qTeamCount.w-10,qTeamCount.y+4,"v");
 PrintAt(16,154,"Starting resources (all)");PrintClipped(qBank.x+4,qBank.y+4,g_setup.bank,qBank.w-8);
 if(g_setup.lastStand){PrintAt(16,430,g_setup.convoy?"Convoy time (min)":"Last Stand time (min)");PrintClipped(qDuration.x+4,qDuration.y+4,g_setup.unlimited?"--":g_setup.duration,qDuration.w-8);PrintClipped(qUnlimited.x+3,qUnlimited.y+4,g_setup.unlimited?"[x] Unlimited":"[ ] Unlimited",qUnlimited.w-6);}
 if(g_setup.startMessage[0])PrintClipped(16,443,g_setup.startMessage,390);
 PrintAt(16,282,"Slot");PrintAt(80,282,"Player");PrintAt(226,282,"Race");PrintAt(362,282,"Team");PrintAt(480,282,"Colour");
 for(int row=0;row<8;++row){char slot[16];snprintf(slot,sizeof(slot),"Player %d",row+1);PrintAt(16,300+row*16,slot);for(int col=0;col<4;++col){Rect r=QField(row,col);std::string text=QChoice((col==0?400:col==1?410:col==2?480:520)+row);PrintClipped(r.x+(col==3?27:4),r.y+4,text.c_str(),r.w-(col==3?39:16));if(IsWindowEnabled(QControl((col==0?400:col==1?410:col==2?480:520)+row)))PrintAt(r.x+r.w-10,r.y+4,"v");}}
 PrintCentred(qPlay.x,qPlay.y+7,qPlay.w,"Play");PrintCentred(qCancel.x,qCancel.y+7,qCancel.w,"Cancel");
 if(g_setup.popup){Pixels pixels;if(Lock(g_s.panel,0,&pixels)){Sunken(pixels,g_setup.popupRect,kWell);if(g_setup.popupChoice>=g_setup.popupTop&&g_setup.popupChoice<g_setup.popupTop+10)Fill(pixels,g_setup.popupRect.x+1,g_setup.popupRect.y+2+(g_setup.popupChoice-g_setup.popupTop)*16,g_setup.popupRect.w-2,16,kMid);if(g_setup.popup>=520&&g_setup.popup<528)for(int i=0;i<8;++i)QSwatch(pixels,g_setup.popupRect.x+4,g_setup.popupRect.y+6+i*16,18,8,i);g_s.panel->Unlock(nullptr);}for(int i=0;i<10&&g_setup.popupTop+i<(int)g_setup.options.size();++i)PrintClipped(g_setup.popupRect.x+(g_setup.popup>=520&&g_setup.popup<528?27:4),g_setup.popupRect.y+5+i*16,g_setup.options[g_setup.popupTop+i].c_str(),g_setup.popupRect.w-(g_setup.popup>=520&&g_setup.popup<528?31:8));}
}
// Keyboard text is consumed once by this modal loop. Mouse events must pass
// through cnc-ddraw first: it converts scaled/boxed window pixels into game
// coordinates, then InputInstall delivers them to QInput via SaveLoadInput.
static void QDispatchInputMessage(const MSG&m){
 if(m.message>=WM_KEYFIRST&&m.message<=WM_KEYLAST){QInput(m);return;}
 DispatchMessageA(&m);
}
static int QShowCursor(){int raises=0;while(*game::displaySuspend<=0&&raises<130){WatcomCall(game::fnShowCursor);++raises;}return raises;}
static void QRestoreCursor(int raises){while(raises-->0)WatcomCall(game::fnHideCursor);}
static void QSyncCursor(HWND owner){
 POINT point;if(owner&&GetCursorPos(&point)&&ScreenToClient(owner,&point))SendMessageA(owner,WM_MOUSEMOVE,0,MAKELPARAM(point.x,point.y));
}
int RunSetupScreen(HWND window){
 if(!g_setupEnabled||g_active)return 0;g_setup=SetupScreenState{};g_setup.window=window;GetWindowTextA(GetDlgItem(window,503),g_setup.name,sizeof(g_setup.name));GetWindowTextA(GetDlgItem(window,505),g_setup.bank,sizeof(g_setup.bank));GetWindowTextA(GetDlgItem(window,508),g_setup.duration,sizeof(g_setup.duration));g_setup.unlimited=SendMessageA(GetDlgItem(window,507),BM_GETCHECK,0,0)!=BST_UNCHECKED;g_s=Screen{};g_panelWidth=620;g_panelHeight=456;
 HiresSuspendShift(true);if(!Open()){g_panelWidth=kPW;g_panelHeight=kPH;HiresSuspendShift(false);return 0;}PickColours(false);g_active=true;g_customPaint=QPaint;g_customPrint=QPrint;g_customInput=QInput;QScan();
 BYTE flags[2];for(int i=0;i<2;++i){flags[i]=*kGdiScreenFlags[i];*kGdiScreenFlags[i]=0;}ShowWindow(window,SW_HIDE);bool ownerEnabled=SendMessageA(window,0x8132,1,0)!=0;HCURSOR previousSystemCursor=(HCURSOR)SendMessageA(window,0x8133,1,0);
 int cursorRaises=QShowCursor();DrainInput();QSyncCursor(*game::hwndMain);
 while(!g_setup.done&&IsWindow(window)){MSG m;while(!g_setup.done&&PeekMessageA(&m,nullptr,0,0,PM_REMOVE)){if(m.message==WM_QUIT){PostQuitMessage((int)m.wParam);g_setup.done=true;break;}if(m.message==WM_KEYDOWN)TranslateMessage(&m);QDispatchInputMessage(m);}if(g_setup.done||!Present(true))break;MsgWaitForMultipleObjects(0,nullptr,FALSE,15,QS_ALLINPUT);}
 Close();SendMessageA(window,0x8133,2,(LPARAM)previousSystemCursor);SendMessageA(window,0x8132,2,ownerEnabled?1:0);QRestoreCursor(cursorRaises);for(int i=0;i<2;++i)*kGdiScreenFlags[i]=flags[i];DrainInput();g_active=false;g_customPaint=nullptr;g_customPrint=nullptr;g_customInput=nullptr;g_panelWidth=kPW;g_panelHeight=kPH;HiresSuspendShift(false);return g_setup.result;
}



