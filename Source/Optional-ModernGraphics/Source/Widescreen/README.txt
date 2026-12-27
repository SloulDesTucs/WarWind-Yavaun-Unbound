CMDPAUSE WIDESCREEN SOURCE

The display, HUD, camera, menu, selection and canvas-aware save/load modules
are adapted from WarWind Artificial Remaster, copyright (c) 2026
Jean-Laurent Rouzies, under MIT. The full notice is in the package's
../../../../Licenses/LICENSE-ArtificialRemaster.txt.

Yavaun Unbound integration: bridge.cpp chains the existing input entry, preserves
the tactical pause and control-group hooks, expands HP-bar clipping, and
reports the wide layout to the launcher overlay. Classic and widescreen
Modern Graphics use separate annotation backends and shaders. Widescreen
keeps existing action bindings and click controls by default. The launcher can
select optional Grid hotkeys for its 5-column, 3-row command panel. Grid keys
are configured separately in graphics.ini [Controls] (Grid=0 by default;
Slot0 through Slot14). No video replacement, game-clock changes or unit-motion
interpolation is installed.

All executable changes are applied in game memory. The optional display
installer manages its wrapper DLLs/configuration and retains original backups.
The .wwp file contains verified instruction immediates for the supported game.

Build the parent Source/build.ps1 with the x86 LLVM MinGW compiler. The
CMDPAUSE_TEST exports are excluded from normal builds; they support isolated
native fixtures and are not required for gameplay.
