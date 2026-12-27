#pragma once
#include <windows.h>
#include <wincrypt.h>
#include <string>

// Local, content-specific tombstones live outside Steam's Saves tree.
namespace deletedsaves {
inline bool Save(const std::string& path) {
    size_t dot=path.find_last_of('.');
    return dot!=std::string::npos && (!_stricmp(path.c_str()+dot,".sav") || !_stricmp(path.c_str()+dot,".nsv"));
}
inline std::string Marker(const std::string& path) {
    wchar_t input[MAX_PATH],full[MAX_PATH];
    if(!MultiByteToWideChar(CP_ACP,0,path.c_str(),-1,input,MAX_PATH))return {};
    DWORD n=GetFullPathNameW(input,MAX_PATH,full,nullptr);if(!n||n>=MAX_PATH)return {};
    for(DWORD i=0;i<n;++i)if(full[i]>=L'A'&&full[i]<=L'Z')full[i]+=L'a'-L'A';
    HCRYPTPROV provider=0;HCRYPTHASH hash=0;
    if(!CryptAcquireContextW(&provider,nullptr,nullptr,PROV_RSA_AES,CRYPT_VERIFYCONTEXT))return {};
    bool ok=CryptCreateHash(provider,CALG_SHA_256,0,0,&hash)!=0;
    if(ok)ok=CryptHashData(hash,(BYTE*)full,(n+1)*sizeof(wchar_t),0)!=0;
    HANDLE f=CreateFileA(path.c_str(),GENERIC_READ,FILE_SHARE_READ,nullptr,OPEN_EXISTING,FILE_FLAG_OPEN_REPARSE_POINT,nullptr);
    if(f==INVALID_HANDLE_VALUE)ok=false;
    if(ok){BY_HANDLE_FILE_INFORMATION info;ok=GetFileInformationByHandle(f,&info)&&!(info.dwFileAttributes&(FILE_ATTRIBUTE_REPARSE_POINT|FILE_ATTRIBUTE_DIRECTORY));}
    BYTE buffer[32768];DWORD count;
    while(ok){if(!ReadFile(f,buffer,sizeof(buffer),&count,nullptr)){ok=false;break;}if(!count)break;ok=CryptHashData(hash,buffer,count,0)!=0;}
    if(f!=INVALID_HANDLE_VALUE)CloseHandle(f);
    BYTE digest[32];DWORD size=sizeof(digest);if(ok)ok=CryptGetHashParam(hash,HP_HASHVAL,digest,&size,0)!=0;
    if(hash)CryptDestroyHash(hash);CryptReleaseContext(provider,0);if(!ok)return {};
    char base[MAX_PATH];n=GetEnvironmentVariableA("LOCALAPPDATA",base,MAX_PATH);if(!n||n>=MAX_PATH)return {};
    std::string folder=std::string(base)+"\\WarWind-CmdPause";CreateDirectoryA(folder.c_str(),nullptr);
    folder+="\\DeletedSaves";CreateDirectoryA(folder.c_str(),nullptr);
    std::string result=folder+"\\";const char*hex="0123456789abcdef";
    for(BYTE b:digest){result+=hex[b>>4];result+=hex[b&15];}return result+=".deleted";
}
inline bool Remember(const std::string& path,std::string& marker,bool& created) {
    marker=Marker(path);created=false;if(marker.empty())return false;
    HANDLE f=CreateFileA(marker.c_str(),GENERIC_WRITE,0,nullptr,CREATE_NEW,FILE_ATTRIBUTE_NORMAL,nullptr);
    if(f==INVALID_HANDLE_VALUE){DWORD error=GetLastError(),attr=GetFileAttributesA(marker.c_str());return error==ERROR_FILE_EXISTS && attr!=INVALID_FILE_ATTRIBUTES && !(attr&(FILE_ATTRIBUTE_DIRECTORY|FILE_ATTRIBUTE_REPARSE_POINT));}
    created=true;bool ok=FlushFileBuffers(f)!=0;CloseHandle(f);
    if(!ok){DeleteFileA(marker.c_str());created=false;}return ok;
}
inline bool Restored(const std::string& path) {
    std::string marker=Marker(path);if(marker.empty())return false;
    DWORD attr=GetFileAttributesA(marker.c_str());
    if(attr==INVALID_FILE_ATTRIBUTES || (attr&(FILE_ATTRIBUTE_DIRECTORY|FILE_ATTRIBUTE_REPARSE_POINT)))return false;
    // Hide an exact deleted copy even if a transient lock prevents removing it.
    DeleteFileA(path.c_str());return true;
}
}
