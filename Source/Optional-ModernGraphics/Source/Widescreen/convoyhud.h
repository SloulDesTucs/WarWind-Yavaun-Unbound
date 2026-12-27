#pragma once
#include <windows.h>
bool ConvoyHudValues(int* lost);
int ConvoyHudChatTop(int portraitTop);
void ConvoyHudDraw(BYTE* pixels,int pitch,int portraitTop);
