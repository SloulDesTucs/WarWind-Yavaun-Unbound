// External community maps: the launcher supplies a catalog at startup and after hosted exports.
// Native map records keep short aliases; disk paths live separately to avoid
// overflowing the game's 260-byte path construction buffer.
extern "C" { U32 CommunityCatalog=0; }
struct CommunityEntry { char record[294];char scenario[260];char level[260]; };
static int CommunityCount(){if(!CommunityCatalog)return 0;int n=*(int*)CommunityCatalog;return n>=0&&n<=4096?n:0;}
static CommunityEntry* CommunityAt(int n){return (CommunityEntry*)(CommunityCatalog+4)+n;}
static void CommunityCopy(char*to,const char*from,int max){int i=0;for(;i<max-1&&from[i];++i)to[i]=from[i];to[i]=0;}
static CommunityEntry* CommunityRecord(const char*record){
 if(!record||record[0]!='@')return 0;
 for(int i=0;i<CommunityCount();++i){CommunityEntry*e=CommunityAt(i);int k=0;for(;k<260&&record[k]&&record[k]==e->record[k];++k){}if(k<260&&!record[k]&&!e->record[k])return e;}return 0;
}
static void CommunityResolve(int offset,char*path){U8*records=*(U8**)0x612760;int count=*(int*)0x612af8;if(offset<0||offset%294||offset/294>=count||!records)return;CommunityEntry*e=CommunityRecord((char*)records+offset);if(e)CommunityCopy(path,e->scenario,260);}
extern "C" __declspec(naked) void OriginalCommunityScan(){__asm{
 push ebx
 push ecx
 push edx
 push esi
 push edi
 push ebp
 push 0x486bae
 ret
}}
static void CommunityAppend(){
 if(*(U32*)0x612550!=1||!CommunityCount())return;
 int oldCount=*(int*)0x612af8;U8*old=*(U8**)0x612760;
 if(oldCount<0||oldCount>100000||(!old&&oldCount))return;
 int count=CommunityCount(),size=(oldCount+count)*294;U8*next=(U8*)Native(0x41056c,size);if(!next)return;
 for(int i=0;i<oldCount*294;++i)next[i]=old[i];
 for(int i=0;i<count;++i)for(int k=0;k<294;++k)next[(oldCount+i)*294+k]=(U8)CommunityAt(i)->record[k];
 *(U8**)0x612760=next;*(int*)0x612af8=oldCount+count;if(old)Native(0x49a486,(int)old);
}
extern "C" __declspec(naked) void CommunityScanEntry(){__asm{
 pushad
 call OriginalCommunityScan
 call CommunityAppend
 popad
 ret
}}
extern "C" __declspec(naked) void OriginalCommunityRead(){__asm{
 push ebx
 push ecx
 push edx
 push esi
 push edi
 push 0x486e29
 ret
}}
static void CommunityRead(int index){
 Native((U32)&OriginalCommunityRead,index);
 int count=*(int*)0x612af8;U8*records=*(U8**)0x612760;if(index<0||index>=count||!records)return;
 CommunityEntry*e=CommunityRecord((char*)records+index*294);if(e)CommunityCopy((char*)0x6129f4,e->level,260);
}
extern "C" __declspec(naked) void CommunityReadEntry(){__asm{
 pushad
 push eax
 call CommunityRead
 add esp,4
 popad
 ret
}}
extern "C" __declspec(naked) void CommunityPathEntry(){__asm{
 pushad
 lea eax,[esp+32]
 push eax
 push ebx
 call CommunityResolve
 add esp,8
 popad
 mov eax,esp
 push eax
 push 0
 push 0x486e98
 ret
}}
