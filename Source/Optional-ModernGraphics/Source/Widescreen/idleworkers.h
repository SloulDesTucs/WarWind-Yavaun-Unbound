#pragma once
#include <windows.h>
void IdleWorkersPrepare();
void IdleWorkersDraw(BYTE* pixels, int pitch);
// Top of the portrait bar, including any rows that wrap above the first.
int IdleWorkersTop();
bool IdleWorkersMouse(UINT message, int x, int y);
