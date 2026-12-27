#pragma once
#include "layout.h"

// Include neighboring tiles whose terrain artwork can overlap the canvas.
inline bool TerrainChangeTouchesCanvas(int x, int y, int originX, int originY)
{
    return x >= 0 && y >= 0 && x < layout::kMapTiles && y < layout::kMapTiles &&
           x >= originX - 2 && y >= originY - 2 &&
           x < originX + layout::kViewCols + 2 && y < originY + layout::kViewRows + 2;
}
