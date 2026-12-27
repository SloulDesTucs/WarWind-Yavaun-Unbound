#pragma once
#include <windows.h>

// Uses the same clan counters and race housing table as native recruitment.
bool PopulationValues(int* current,int* capacity);
void PopulationDraw(BYTE* pixels,int pitch,int x,int y);
