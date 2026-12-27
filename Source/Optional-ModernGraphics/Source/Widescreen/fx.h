#pragma once
// Modern Graphics: builds the per-pixel side planes (what each pixel shows, projected shadow) and
// the light list for every presented mission frame and hands them to cnc-ddraw's D3D9
// post-process (WWFX_* exports). Nothing changes on screen while it is off or unavailable.
#include <windows.h>

void WideFxInstall(const char* iniPath, const char* gameDir);

// RedrawMapSurface is (re)drawing terrain and doodads into the map surface.
void WideFxMapRedrawBegin(bool full);
void WideFxMapRedrawEnd();
// Something that is not part of the scene (panel fill, pixel) was drawn at canvas coordinates.
void WideFxMarkUi(int x, int y, int w, int h);
// Compose copied the canvas map at (shownX, shownY) to the screen: build the screen planes.
void WideFxCompose(int shownX, int shownY);
// Something that is not part of the scene was drawn on the composed screen after WideFxCompose.
void WideFxMarkScreenUi(int x, int y, int w, int h);

// The toggle key; true when consumed.
bool WideFxOnKeyDown(WPARAM vk);
void WideFxToggle();
// The player's Modern Graphics setting (saved in WarWindHD.ini).
bool WideFxEnabled();
void WideFxSetEnabled(bool on);

// Developer channel: writes the next presented frame's planes for tools/fxpreview.
void WideFxRequestDump(const char* path);
// Developer channel: saves the next frame as rendered by the D3D9 post-process (PNG).
bool WideFxRequestScreenshot(const char* path);
