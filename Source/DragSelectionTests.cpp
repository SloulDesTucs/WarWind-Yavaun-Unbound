#include <windows.h>
#include <vector>
#include <fstream>
#include <stdio.h>
#include <string.h>
int checks,removed;void check(bool v,const char*s){++checks;if(!v){printf("FAIL: %s\n",s);exit(1);}}
BYTE*thing(int id){return (BYTE*)(0x5044a0+id*124);}WORD&next(int id){return *(WORD*)(thing(id)+69);}
void __cdecl removeUnit(int id){++removed;WORD*p=(WORD*)0x4b2640;for(int k=0;*p&&k<2048;++k){if(*p==id){*p=next(id);next(id)=0;return;}p=&next(*p);}}
__declspec(naked) void deselect(){__asm{pushad
 push eax
 call removeUnit
 add esp,4
 popad
 ret
}}
void __cdecl selectUnit(int id){if(id<1||id>=2048||thing(id)[1]==0)return;WORD*p=(WORD*)0x4b2640;for(int k=0;*p&&k<2048;++k)p=&next(*p);*p=id;next(id)=0;}
__declspec(naked) void selectEntry(){__asm{pushad
 push eax
 call selectUnit
 add esp,4
 popad
 ret 8
}}
__declspec(naked) void capture(int caller){__asm{pushad
 sub esp,48
 mov eax,[esp+84]
 mov [esp+40],eax
 mov eax,0x65d300
 call eax
 add esp,48
 popad
 ret
}}
void run(){__asm{pushad
 mov eax,0x65d100
 call eax
 popad
}}
void setup(std::vector<int>types){memset((void*)0x5044a0,0,2048*124);*(WORD*)0x4b2640=types.empty()?0:1;*(BYTE*)0x4b342c=1;*(DWORD*)0x65d800=1;*(DWORD*)0x65d804=10;*(DWORD*)0x65d808=20;*(DWORD*)0x65d80c=10;*(DWORD*)0x65d810=20;removed=0;*(DWORD*)0x65d814=0;for(int i=0;i<(int)types.size();++i){BYTE*t=thing(i+1);t[0]=types[i];t[1]=2;t[24]=1;*(WORD*)(t+4)=15;*(WORD*)(t+6)=15;next(i+1)=i+1<(int)types.size()?i+2:0;}}
std::vector<int> selected(){std::vector<int>v;for(int n=*(WORD*)0x4b2640;n&&v.size()<2048;n=next(n))v.push_back(n);return v;}
static LONG WINAPI crash(EXCEPTION_POINTERS*p){printf("CRASH eip=%lx address=%lx checks=%d\n",p->ContextRecord->Eip,(unsigned long)p->ExceptionRecord->ExceptionInformation[1],checks);fflush(stdout);ExitProcess(1);return 0;}
int main(int argc,char**argv){AddVectoredExceptionHandler(1,crash);if(VirtualAlloc((void*)0x400000,0x270000,MEM_RESERVE|MEM_COMMIT,PAGE_EXECUTE_READWRITE)!=(void*)0x400000)return 77;std::ifstream f(argc>1?argv[1]:"work/empty-drag/drag-selection.bin",std::ios::binary);std::vector<char>b{std::istreambuf_iterator<char>(f),{}};check(b.size()>768&&b.size()<2048,"updated payload loaded");memcpy((void*)0x65d000,b.data(),b.size());*(BYTE*)0x41c091=*(BYTE*)0x41bf66=0xc3;*(BYTE*)0x41c730=0xe9;*(DWORD*)0x41c731=(DWORD)&selectEntry-0x41c735;*(BYTE*)0x41cb5c=0xe9;*(DWORD*)0x41cb5d=(DWORD)&deselect-0x41cb61;
 for(int race=0;race<4;++race){int worker=13+race*10,specialist=worker+1,military=worker+2;
  setup({worker,specialist,military});run();check(selected()==std::vector<int>{3},"military excludes both worker classes in each race");check(removed==2,"both workers deselected");
  setup({worker,specialist});run();check(selected()==std::vector<int>({1,2})&&removed==0,"worker-only selection retains both classes");
  setup({specialist,specialist});run();check(selected()==std::vector<int>({1,2}),"specialists alone stay selected");
  setup({worker,specialist,military});*(WORD*)(thing(2)+4)=25;run();check(selected()==std::vector<int>({2,3}),"existing specialist outside box preserved");
  setup({worker,specialist,military});*(WORD*)(thing(3)+4)=25;run();check(selected()==std::vector<int>({1,2,3}),"military outside box does not trigger filtering");
  setup({worker,specialist,military});*(DWORD*)0x65d800=0;run();check(selected()==std::vector<int>({1,2,3}),"Select All remains unchanged");
  setup({worker,specialist,military});thing(3)[24]=2;run();check(selected()==std::vector<int>({1,2,3}),"enemy military does not trigger filtering");
  setup({worker,specialist,military});thing(3)[1]=3;run();check(selected()==std::vector<int>({1,2}),"workers outrank vehicles");
 }
 setup({13,14,23,24,33,34,43,44,58});run();check(selected()==std::vector<int>{9},"hero excludes all worker classes across races");check(*(WORD*)0x4b274c==9,"current selection refreshed");

 // Every composition and selection order, across all four races. Specialists
 // share the worker tier; armed and transport vehicles share the last tier.
 for(int race=0;race<4;++race)for(int length=1;length<=5;++length){
  int combinations=1;for(int i=0;i<length;++i)combinations*=4;
  for(int pattern=0;pattern<combinations;++pattern){
   int value=pattern,best=3;std::vector<int>types,ranks;
   for(int i=0;i<length;++i){int kind=value%4;value/=4;int rank=kind==0?0:(kind==3?2:1);ranks.push_back(rank);types.push_back(kind==0?15+10*race:kind==1?13+10*race:kind==2?14+10*race:1);if(rank<best)best=rank;}
   setup(types);std::vector<int>expected;
   for(int i=0;i<length;++i){if(ranks[i]==2)thing(i+1)[1]=3;if(ranks[i]==best)expected.push_back(i+1);}
   run();check(selected()==expected,"military > workers and specialists > all vehicles, independent of selection order");
  }
 }
 setup({15,43,1});thing(3)[1]=3;*(WORD*)(thing(1)+4)=25;run();check(selected()==std::vector<int>({1,2}),"military outside drag does not remove workers inside; inside vehicle removed");
 setup({43,1});thing(2)[1]=3;*(WORD*)(thing(2)+4)=25;run();check(selected()==std::vector<int>({1,2}),"previously selected outside vehicle preserved");
 setup({1,1});thing(1)[1]=3;thing(2)[1]=3;run();check(selected()==std::vector<int>({1,2}),"vehicle-only drag retains every vehicle");
 setup({13,15});capture(0x41dc3d);check(*(DWORD*)0x65d814==2,"mouse drag snapshots old selection before clearing");removeUnit(1);removeUnit(2);run();check(selected()==std::vector<int>({1,2}),"empty drag restores prior selection in its original order");check(*(WORD*)0x4b274c==0x801,"restored multi-selection refreshes current selection UI");check(*(DWORD*)0x65d814==0,"snapshot consumed after drag");
 setup({13});capture(0x41dc3d);removeUnit(1);run();check(selected()==std::vector<int>{1}&&*(WORD*)0x4b274c==1,"empty drag restores one selected worker");
 setup({15,16});thing(1)[1]=thing(2)[1]=3;capture(0x41dc3d);removeUnit(1);removeUnit(2);run();check(selected()==std::vector<int>({1,2}),"empty drag restores vehicles");
 setup({1});thing(1)[1]=1;capture(0x41dc3d);removeUnit(1);run();check(selected()==std::vector<int>{1},"empty drag restores a selected building");
 setup({13,15,16});next(2)=0;capture(0x41dc3d);removeUnit(1);removeUnit(2);*(WORD*)0x4b2640=3;next(3)=0;run();check(selected()==std::vector<int>{3},"nonempty drag keeps new selection instead of restoring old units");
 setup({13,15});capture(0x419999);check(*(DWORD*)0x65d814==0,"Select All and other callers do not capture selection");removeUnit(1);removeUnit(2);run();check(selected().empty(),"non-mouse path cannot restore an unrelated old selection");
 setup({});capture(0x41dc3d);run();check(selected().empty(),"empty drag with no previous selection stays empty");
 setup({13,15});capture(0x41dc3d);removeUnit(1);removeUnit(2);thing(1)[1]=0;run();check(selected()==std::vector<int>{2},"native reselection can reject a no-longer-valid object");
 setup(std::vector<int>(18,15));capture(0x41dc3d);for(int i=1;i<=18;++i)removeUnit(i);run();check(selected().size()==18,"full native selection survives empty drag");
 printf("PASS: %d drag-selection checks across all four races.\n",checks);
}
