#pragma once
#include <windows.h>

// Optional grid keys use [Controls] Grid and Slot0..Slot14 in graphics.ini.
// Original action mappings remain the default; control-group handling is separate.
void ControlsInstall(const char* iniPath);

// Key of a visible command-panel slot (0 when grid hotkeys are off or the slot has none).
char ControlsGridKey(int slot);

// Current physical key for the native command, or 0 if it has no reachable shortcut.
int ControlsCommandKey(int page,int bit,DWORD enabledMask);
void ControlsKeyName(int key,char* text,int size);
