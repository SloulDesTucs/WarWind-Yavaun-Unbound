#pragma once
#include <windows.h>
#include <string.h>

// A small, unambiguous UI face, rasterised at the game's logical resolution.
// The same font measures and paints, so clipping and wrapping agree.
class PanelFont
{
    HDC dc_=nullptr;
    HFONT font_=nullptr;
    HBITMAP bitmap_=nullptr;
    HGDIOBJ oldFont_=nullptr,oldBitmap_=nullptr;
    DWORD* bits_=nullptr;
public:
    static constexpr int Width=640, Height=16;
    ~PanelFont(){Release();}
    void Release(){
        if(dc_){SelectObject(dc_,oldBitmap_);SelectObject(dc_,oldFont_);}
        if(bitmap_)DeleteObject(bitmap_);
        if(font_)DeleteObject(font_);
        if(dc_)DeleteDC(dc_);
        dc_=nullptr;font_=nullptr;bitmap_=nullptr;bits_=nullptr;
    }
    bool Create(){
        if(dc_)return true;
        HDC dc=CreateCompatibleDC(nullptr);
        if(!dc)return false;
        BITMAPINFO info={};info.bmiHeader.biSize=sizeof(BITMAPINFOHEADER);
        info.bmiHeader.biWidth=Width;info.bmiHeader.biHeight=-Height;
        info.bmiHeader.biPlanes=1;info.bmiHeader.biBitCount=32;info.bmiHeader.biCompression=BI_RGB;
        HBITMAP bitmap=CreateDIBSection(dc,&info,DIB_RGB_COLORS,(void**)&bits_,nullptr,0);
        HFONT font=CreateFontA(-10,0,0,0,FW_NORMAL,FALSE,FALSE,FALSE,ANSI_CHARSET,
            OUT_DEFAULT_PRECIS,CLIP_DEFAULT_PRECIS,NONANTIALIASED_QUALITY,DEFAULT_PITCH,"Tahoma");
        if(!bitmap||!font){if(bitmap)DeleteObject(bitmap);if(font)DeleteObject(font);DeleteDC(dc);bits_=nullptr;return false;}
        dc_=dc;bitmap_=bitmap;font_=font;
        oldBitmap_=SelectObject(dc_,bitmap_);oldFont_=SelectObject(dc_,font_);
        SetBkMode(dc_,TRANSPARENT);SetTextColor(dc_,RGB(255,255,255));SetTextAlign(dc_,TA_LEFT|TA_TOP);
        return true;
    }
    int Measure(const char* text,int length){SIZE size={};GetTextExtentPoint32A(dc_,text,length,&size);return size.cx;}
    const DWORD* Paint(const char* text){
        GdiFlush();memset(bits_,0,Width*Height*sizeof(DWORD));
        TextOutA(dc_,0,-1,text,(int)strlen(text));GdiFlush();return bits_;
    }
};

