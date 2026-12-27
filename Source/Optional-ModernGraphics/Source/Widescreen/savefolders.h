#pragma once
#include <windows.h>
#include <string>
#include <vector>
#include <stdio.h>
#include <string.h>
#include "deletedsaves.h"

namespace savefolders {
inline bool ValidName(const char* name) {
    size_t n = strlen(name);
    if (!n || n > 255 || name[0] == ' ' || name[n-1] == ' ' || name[n-1] == '.') return false;
    for (const char* p=name; *p; ++p) if ((unsigned char)*p < 32 || strchr("\\/:*?\"<>|", *p)) return false;
    char stem[256]; strcpy_s(stem, name); if (char* dot=strchr(stem, '.')) *dot=0;
    if (!_stricmp(stem,"CON") || !_stricmp(stem,"PRN") || !_stricmp(stem,"AUX") || !_stricmp(stem,"NUL")) return false;
    if (strlen(stem)==4 && (!_strnicmp(stem,"COM",3) || !_strnicmp(stem,"LPT",3)) && stem[3]>='1' && stem[3]<='9') return false;
    return true;
}
// Resolve only one named child of the displayed directory. Never accept .. or a path.
inline bool Child(const char* parent, const char* name, std::string& out) {
    if (!ValidName(name)) return false;
    char base[MAX_PATH]; DWORD n=GetFullPathNameA(parent,MAX_PATH,base,nullptr);
    if (!n || n>=MAX_PATH) return false;
    out=base; if(out.back()!='\\') out+='\\'; out+=name;
    return out.size()<MAX_PATH;
}
// Refuse links anywhere along a path, so recursive deletion cannot follow a junction.
inline bool PlainPath(const std::string& path) {
    for(size_t i=3;i<=path.size();++i) if(i==path.size() || path[i]=='\\') {
        DWORD a=GetFileAttributesA(path.substr(0,i).c_str());
        if(a==INVALID_FILE_ATTRIBUTES || (a&FILE_ATTRIBUTE_REPARSE_POINT)) return false;
    }
    return true;
}
struct Node { std::string path; bool directory; };
struct Plan { std::string root; std::vector<Node> nodes; unsigned files=0; };
inline bool Scan(const std::string& path, Plan& plan) {
    if (!PlainPath(path)) return false;
    DWORD a=GetFileAttributesA(path.c_str());
    bool dir=(a&FILE_ATTRIBUTE_DIRECTORY)!=0;
    if(dir) {
        if(path.size()+2>=MAX_PATH) return false;
        WIN32_FIND_DATAA fd; HANDLE h=FindFirstFileA((path+"\\*").c_str(),&fd);
        if(h==INVALID_HANDLE_VALUE) return GetLastError()==ERROR_FILE_NOT_FOUND ? (plan.nodes.push_back({path,true}),true) : false;
        bool ok=true;
        do {
            if(!strcmp(fd.cFileName,".") || !strcmp(fd.cFileName,"..")) continue;
            std::string child=path+"\\"+fd.cFileName;
            if(child.size()>=MAX_PATH || (fd.dwFileAttributes&FILE_ATTRIBUTE_REPARSE_POINT) || !Scan(child,plan)) {ok=false;break;}
        } while(FindNextFileA(h,&fd));
        DWORD error=GetLastError();FindClose(h);
        if(!ok || error!=ERROR_NO_MORE_FILES) return false;
    } else ++plan.files;
    plan.nodes.push_back({path,dir}); // Children precede their parent.
    return true;
}
inline bool Prepare(const char* parent,const char* name,Plan& plan) {
    plan=Plan{};
    if(!Child(parent,name,plan.root) || !PlainPath(plan.root)) return false;
    return Scan(plan.root,plan);
}
inline bool Remove(const char* parent,const char* name,const Plan& approved) {
    Plan now;
    if(!Prepare(parent,name,now) || now.root!=approved.root || now.nodes.size()!=approved.nodes.size() || now.files!=approved.files) return false;
    for(size_t i=0;i<now.nodes.size();++i) if(now.nodes[i].path!=approved.nodes[i].path || now.nodes[i].directory!=approved.nodes[i].directory) return false;
    for(const auto& node:now.nodes) {
        if(!PlainPath(node.path)) return false;
        std::string marker;bool created=false;
        if(!node.directory && deletedsaves::Save(node.path) && !deletedsaves::Remember(node.path,marker,created))return false;
        if(!(node.directory ? RemoveDirectoryA(node.path.c_str()) : DeleteFileA(node.path.c_str()))) {
            if(created)DeleteFileA(marker.c_str());return false;
        }
    }
    return true;
}
inline bool Create(const char* parent,const char* name) {
    std::string path;
    return Child(parent,name,path) && PlainPath(std::string(parent)) && CreateDirectoryA(path.c_str(),nullptr);
}
}
