#pragma once
#include "game.h"
inline bool CanvasActive(){return *game::screenWidth==640&&*game::screenHeight==480&&*game::currentScreenHandler==game::fnInGameScreenHandler&&!*game::modalDialog&&!*game::endScreen&&!*game::videoPlaying&&!game::CmdPauseSaveLoadActive();}
inline void* CanvasSurface(){return *game::lpBackBuffer;}
inline void CanvasScreenMouse(int*x,int*y){*x=*game::mouseX;*y=*game::mouseY;}
