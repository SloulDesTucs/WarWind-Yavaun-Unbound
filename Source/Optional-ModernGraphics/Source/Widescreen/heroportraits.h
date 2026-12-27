#pragma once
#include <windows.h>

// The native single-unit card dispatch at 0x416EE4 (types 0x34..0x46).
// Race is the unit's native race from 0x42B3C0, independent of its owner.
inline bool HeroPortrait(int type,int race,DWORD* resource,DWORD* frame) {
    if(type<0x34 || type>0x46)return false;
    if(type==0x40 || type==0x41) {
        *resource=0x800100DF;*frame=type==0x40?4:5;return true;
    }
    *resource=0x800100D3+race;
    if(type>=0x43)*frame=13;
    else if(type==0x42)*frame=11;
    else {const DWORD frames[]={11,12,10};*frame=frames[(type-0x34)%3];}
    return true;
}
