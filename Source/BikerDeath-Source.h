// Shared fire immunity follows the unit race, including racial heroes.
static bool FireImmune(int id){return id>0&&id<2048&&Thing(id)[1]==2&&Native(0x42b3c0,id)==1;}
extern "C" __declspec(naked) void FieryDamageEntry(){__asm{
 pushfd
 pushad
 push edx
 call FireImmune
 add esp,4
 test eax,eax
 jnz immune
 popad
 popfd
 push 0x45aa4c
 ret
immune:
 popad
 popfd
 ret
}}
// Biker and Rover death bursts use the complete native damage entry
// (including its prologue). Native damage normally rejects a dead attacker;
// the scoped gate below permits only this synchronous burst, retaining owner.
struct BikerBlastScope{int source,ext,owner,victim,raw;};
static BikerBlastScope BikerBlastActive;
static bool BikerBlastTarget(int id){
 if(id<1||id>=2048)return false;U8*t=Thing(id);if(t[1]!=2)return false;
 U16 ext=Word(t,2);return ext>0&&ext<255&&Word(Unit(id),0)==id&&Word(Unit(id),16)>0&&
  Unit(id)[21]!=2&&Unit(id)[21]!=3&&(Flags(t)&0x80)&&!(Flags(t)&0x200020)&&Inside(Pos(id));
}
static int BikerDamageSourceAllowed(U8*t,int victim,int raw,int armor){
 const BikerBlastScope&s=BikerBlastActive;
 int type=s.source>0&&s.source<2048?Thing(s.source)[0]:-1;
 int minimum=type==25?9:type==15?3:0,maximum=type==25?13:type==15?8:0;
 if(s.source<1||s.source>=2048||t!=Thing(s.source)||victim!=s.victim||
    raw!=s.raw||raw> -minimum||raw< -maximum||armor!=0)return 0;
 return (t[0]==25||t[0]==15)&&t[1]==2&&Word(t,2)==s.ext&&s.ext>0&&s.ext<255&&
  t[24]==s.owner&&Word(Unit(s.source),0)==s.source&&Word(Unit(s.source),16)==0;
}
extern "C" __declspec(naked) void BikerDamageSourceEntry(){__asm{
 cmp byte ptr [esi+1],8
 je allowed
 pushfd
 pushad
 lea ebp,[esp+36]
 movzx eax,byte ptr [ebp+24]
 push eax
 movsx eax,word ptr [ebp+16]
 push eax
 push edi
 push esi
 call BikerDamageSourceAllowed
 add esp,16
 test eax,eax
 jz rejected
 popad
 popfd
allowed:
 push 0x45ab60
 ret
rejected:
 popad
 popfd
 push 0x45b92d
 ret
}}
static void BikerDeathBlast(int source,U32 packedPosition){
 if(source<1||source>=2048)return;U8*t=Thing(source);int ext=Word(t,2),owner=t[24];
 int type=t[0];if((type!=25&&type!=15)||t[1]!=2||ext<1||ext>=255||Word(Unit(source),0)!=source||Word(Unit(source),16)!=0)return;
 Point center={(short)(packedPosition&0xffff),(short)(packedPosition>>16)};
 if(!Inside(center))return;
 // The Biker gets its added blast visual and sound. Rover keeps its native
 // death animation; the damage below is independent of that presentation.
 if(type==25){
  int effect=Native(0x426b34,4,7,source)&0xffff;
  if(effect>0&&effect<=2048){U8*fx=Thing(effect);*(Point*)(fx+4)=center;fx[8]=0;*(U32*)(fx+10)=0x80010104;fx[24]=(U8)owner;}
  Native(0x47c1b0,center.x,center.y,0,0x80020097);
 }
 BikerBlastScope previous=BikerBlastActive;
 for(int id=1;id<2048;++id){if(id==source||(type==25&&FireImmune(id))||!BikerBlastTarget(id)||!Near(center,Pos(id),1))continue;
  int damage=type==25?9+(Native(0x49a7cc)%5):3+(Native(0x49a7cc)%6);
  BikerBlastActive={source,ext,owner,id,-damage};
  Native(0x45aa4c,source,id,-damage,0);
 }
 BikerBlastActive=previous;
}
