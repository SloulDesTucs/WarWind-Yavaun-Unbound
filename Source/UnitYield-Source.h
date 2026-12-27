// Local traffic relief. Only idle owned infantry yield; native movement performs
// every step. Temporary destinations are discarded on a new player command/load.
struct YieldWatch{int id,ticks;Point last;};
struct YieldMove{int id,ext,owner,requester,requestExt,age,returning;Point home,away;};
static YieldWatch yieldWatch[255];
static YieldMove yieldMoves[32];
static U32 yieldFrame;
static void ResetUnitYield(){volatile U8*w=(volatile U8*)yieldWatch,*m=(volatile U8*)yieldMoves;for(unsigned i=0;i<sizeof(yieldWatch);++i)w[i]=0;for(unsigned i=0;i<sizeof(yieldMoves);++i)m[i]=0;yieldFrame=0;}
static bool YieldInfantry(int id){
 if(id<=0||id>=2048)return false;U8*t=Thing(id);
 return t[1]==2&&t[0]>=12&&t[0]<=70&&t[24]&&t[24]==*(U8*)0x4b342c&&(Flags(t)&0x80)&&!(Flags(t)&4)&&!(Flags(t)&0x200020)&&Word(t,2)<255&&Word(Unit(id),0)==id&&Word(Unit(id),16)>0&&Inside(Pos(id));
}
static int YieldSlot(int id){for(int i=0;i<32;++i)if(yieldMoves[i].id==id)return i;return -1;}
static bool YieldIdle(int id){
 if(!YieldInfantry(id)||YieldSlot(id)>=0)return false;U8*u=Unit(id);
 if(u[21]||*(U32*)(u+4)||*(U32*)(u+8)||Word(u,2)||(Flags(Thing(id))&2))return false;
 for(int i=0;i<100;++i)if(jobs[i].stage&&jobs[i].worker==id)return false;
 return true;
}
static void UnitYieldNewOrder(int id){int slot=YieldSlot(id);if(slot>=0)yieldMoves[slot].id=0;if(YieldInfantry(id))yieldWatch[Word(Thing(id),2)]=YieldWatch{};}
static bool YieldFree(int id,Point p){return Inside(p)&&Native(0x425568,id,(int)&p,0)!=0;}
static void YieldAside(int id,int requester,Point away){
 for(int i=0;i<32;++i)if(!yieldMoves[i].id){YieldMove&m=yieldMoves[i];m=YieldMove{};m.id=id;m.ext=Word(Thing(id),2);m.owner=Thing(id)[24];m.requester=requester;m.requestExt=Word(Thing(requester),2);m.home=Pos(id);m.away=away;Order(id,1,away);++VehicleGatherStats[220];return;}
}
// Find a short chain of idle neighbours ending at vacant land. Moving its last
// member first opens a vacancy that propagates inward on subsequent checks.
static bool YieldOpen(int requester,Point toward){
 Point origin=Pos(requester);int occupied[81],parent[81],queue[81];
 for(int n=0;n<81;++n){occupied[n]=0;parent[n]=-1;}
 for(int id=1;id<2048;++id){U8*t=Thing(id);if(t[1]!=2||Flags(t)&0x200020)continue;Point p=Pos(id);int x=p.x-origin.x+4,y=p.y-origin.y+4;if((unsigned)x>=9||(unsigned)y>=9)continue;occupied[y*9+x]=YieldIdle(id)?id:-1;}
 int start=-1,best=0x7fffffff;
 for(int dy=-1;dy<=1;++dy)for(int dx=-1;dx<=1;++dx){int n=(4+dy)*9+4+dx;if((!dx&&!dy)||occupied[n]<=0)continue;Point p={(short)(origin.x+dx),(short)(origin.y+dy)};int score=Distance(p,toward);if(score<best){best=score;start=n;}}
 if(start<0)return false;
 int first=0,last=0;queue[last++]=start;parent[start]=start;
 int chosen=-1,scoreBest=0x7fffffff;const int delta[4]={-9,-1,1,9};
 while(first<last){int at=queue[first++];for(int k=0;k<4;++k){int n=at+delta[k];if(n<0||n>=81||Abs(n%9-at%9)+Abs(n/9-at/9)!=1||parent[n]>=0||occupied[n]<0)continue;
   Point p={(short)(origin.x+n%9-4),(short)(origin.y+n/9-4)};
   if(occupied[n]){parent[n]=at;queue[last++]=n;continue;}
   int id=occupied[at];if(!YieldFree(id,p))continue;
   int depth=0;for(int a=at;a!=start;a=parent[a])++depth;
   int score=depth*100+Distance(p,origin)*2+Distance(p,toward);
   // Avoid parking on the requester's immediate next step.
   if(Near(p,origin,1))score+=80;
   if(score<scoreBest){scoreBest=score;chosen=n;parent[n]=at;}
  }}
 if(chosen<0)return false;int blocker=occupied[parent[chosen]];
 Point free={(short)(origin.x+chosen%9-4),(short)(origin.y+chosen/9-4)};
 YieldAside(blocker,requester,free);return true;
}
static void UnitYieldTick(U32 frame){
 if(*(U8*)0x650000||frame==yieldFrame)return;yieldFrame=frame;
 for(int i=0;i<32;++i){YieldMove&m=yieldMoves[i];if(!m.id)continue;
  if(!YieldInfantry(m.id)||Word(Thing(m.id),2)!=m.ext||Thing(m.id)[24]!=m.owner||Unit(m.id)[21]){m.id=0;continue;}
  ++m.age;Point p=Pos(m.id);
  bool requester=YieldInfantry(m.requester)&&Word(Thing(m.requester),2)==m.requestExt;
  bool passed=!requester||(!Near(Pos(m.requester),m.home,3))||(!*(U32*)(Unit(m.requester)+4)&&!Near(Pos(m.requester),m.home,1)&&m.age>90);
  if(m.returning&&p.x==m.home.x&&p.y==m.home.y){m.id=0;continue;}
  if(passed&&m.age%30==0&&YieldFree(m.id,m.home)){Order(m.id,1,m.home);m.returning=1;}
  // Never fight indefinitely over a home tile that has acquired another use.
  if(m.age>900)m.id=0;
 }
 for(int ext=0;ext<255;++ext){U8*u=(U8*)(0x4ea7a0+ext*120);int id=Word(u,0);YieldWatch&w=yieldWatch[ext];
  if(!YieldInfantry(id)||Word(Thing(id),2)!=ext||YieldSlot(id)>=0||u[21]||!*(U32*)(u+4)){w=YieldWatch{};continue;}
  Point p=Pos(id);if(w.id!=id||p.x!=w.last.x||p.y!=w.last.y){w.id=id;w.last=p;w.ticks=0;continue;}
  if(++w.ticks<45||w.ticks%15)continue;
  Point toward=*(Point*)*(U32*)(u+4);if(Inside(toward))YieldOpen(id,toward);
 }
}
