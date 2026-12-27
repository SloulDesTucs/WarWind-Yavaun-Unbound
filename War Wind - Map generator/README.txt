WAR WIND MAP GENERATOR
================================================================================

Create and edit War Wind maps for use with Yavaun Unbound.

TABLE OF CONTENTS

 No. | Section
-----+-----------------------------
   1 | START
   2 | EXPORT FOLDER
   3 | CONTENT SETTINGS
   4 | BALANCE AND SIZE
   5 | LIMITATIONS
   6 | SOURCE AND BUILD
   7 | MAP CODES AND STORAGE
   8 | DRAWING TOOLS
   9 | CREDITS, RIGHTS & DISCLAIMER

--------------------------------------------------------------------------------
1. START
--------------------------------------------------------------------------------
Extract the whole archive and open WarWind-Map-Generator.exe.
Select your War Wind installation folder if it was not found automatically.
The generator reads artwork and map templates from the installed game.
Java, Ghidra and development tools are not needed to run the application.

Skirmish starts with eight players by default.
Select a map type, adjust its settings, then click Generate preview. Clicking it
again with unchanged settings automatically chooses a fresh seed and map; the
new seed remains visible so that map can be generated again later.
Water/Land formations include Lake, serpentine rivers, Isles, Inner Island,
Quatrefoil (four lobes) and Ring (a water loop around central land). The chosen
symmetry shapes the water as well as the land and resource layout.
The three map folders ship with the current Skirmish, Convoy and Last Stand
maps and also receive newly exported maps.
The preview stays alongside the Map, Terrain, Resources and creature settings.
Map name is editable; Generate preview replaces it with a generated name.
Export map writes LVL/WSC files and a preview image.
Play exported maps through the updated Yavaun Unbound launcher.

From Yavaun Unbound's map setup screen, click Map generator beside Player name to
open this interface over the game. Each successful export refreshes the map
list and selects the exported map in its category. Close the generator to
return to setup. The player name and other setup controls remain available
when you return.

--------------------------------------------------------------------------------
2. EXPORT FOLDER
--------------------------------------------------------------------------------
Each map type is exported by default to its folder inside
War Wind - Map generator:
  Skirmish Maps
  Convoy Maps
  Last Stand Maps
Yavaun Unbound also continues to find existing maps under Documents\War Wind.

Selecting Map Type updates the export path. Export folder... lets you choose
another location; the reset button restores the selected type's default folder.
Exports from the generator opened in map setup refresh Community Maps
immediately. For exports made in the standalone application while the game
is already running, restart War Wind through Yavaun Unbound to refresh the list.
If you export elsewhere, move BOTH the LVL and WSC files into the matching
supported folder. Maps installed in the game's Data\NETWORK remain supported.

--------------------------------------------------------------------------------
3. CONTENT SETTINGS
--------------------------------------------------------------------------------
Terrain variation controls inland ground mixing. Zero keeps the selected main
ground material; higher values introduce more secondary ground regions. Earth
mixes earth, sand, and rocky ground; other themes use compatible materials.
On earth maps, dark ridge ground forms rounded inland patches with a clear
margin from the shore, rather than following the general ground-noise pattern.
Native edge tiles blend the regions. Shores use sand/water transitions, and
nearby water can contain native water plants. The water border remains protective.

Resource density: 0 disables resources; 100 uses the maximum habitat budget.
Resources grow into irregular connected forests and separate crystal fields.
When resources are enabled, each player also receives eight nearby wood patches
and three crystal patches, unless that resource has a zero share. These starter
supplies sit around the camp edges, leaving its centre and departure lane open.
Wood share and Crystal share add up to 100%. Changing either updates the other.
Trees and crystal deposits are harvestable terrain resources. Loose cargo items
are not used as resource nodes. A patch may contain several harvestable subcells.

Creature density: 0 disables neutral creatures; 100 targets up to 128 creatures,
subject to available space and the game's unit limit. Creature mix values are
relative shares, normalized to 100%. For example, 50 Bonca and 50 Dinge Vermin,
with other species at zero, produces an approximately even mix. Zero excludes
a species. At least one share must be positive if creature density is positive.
Creatures spawn in local packs. Boncas and their fledglings share family areas
when both have non-zero shares. Species with a zero share remain excluded.
All twelve native species are available, including stationary or hazardous ones.
They are neutral, not owned by a player.

Relief density adds complete native hill shapes, replacing isolated cliff
fragments. Scenery density adds non-lootable decorative objects. Relief uses
original-map templates; it is not a freely generated continuous elevation system.
The preview uses green markers for wood, cyan for crystal, orange for creatures,
grey for scenery, and numbered starting positions.

Density percentages scale safe habitat capacity; they are not percentages
of the entire land area. Camp centres and travel corridors remain clear. Resources take
priority, followed by creatures, relief, and scenery. High densities, small maps,
or many players may leave insufficient room for all requested features. The
report shows actual placed counts. Setting every density to zero produces only
terrain and starting units.

--------------------------------------------------------------------------------
4. BALANCE AND SIZE
--------------------------------------------------------------------------------
Skirmish supports 2, 4, 6 or 8 players. Each starts with a faction leader and
three workers. Its defaults are Inner Island and Natural balance, with diagonal/corner
starting positions. Rotations and mirrors are also available. The central
island is larger and rich in wood and crystals, with clear outpost space.
Its resource reserve follows the density and wood/crystal-share settings.
Set teams and starting resources in the game setup menu.

Last Stand and Convoy support 1 to 3 allied players with centred starts.
Their presets start on Natural balance. They use a full 192 x 192 map and
at least 80% land. Creature shares select the species used in enemy waves.
Convoy additionally provides friendly-worker convoy settings.

The engine world remains 192 x 192. Skirmish's smaller settings create a
96 x 96 or 144 x 144 playable region surrounded by water. They do not change
the engine's world dimensions. Land percentage is measured within the playable
region. Camps and generation constraints can affect the actual coverage.

--------------------------------------------------------------------------------
5. LIMITATIONS
--------------------------------------------------------------------------------
Coastlines use the native tile grid and shoreline blends, so some angular
features can remain. Relief uses a limited set of native hill templates rather
than unrestricted elevation painting. Starting locations use presets; their
player numbers can be edited in the preview.

The generator checks player numbering, native map limits and accessibility
before export. Manual walls or resources can block routes; use Undo or erase
the relevant strokes if validation reports an obstruction. Creature behaviour
and game balance still benefit from in-game testing.

Exports refuse to overwrite existing LVL/WSC files. Choose another seed or
folder for a separate export. Keep the compatible generator and original game
map assets with archived map codes so the same layout can be recreated.

--------------------------------------------------------------------------------
6. SOURCE AND BUILD
--------------------------------------------------------------------------------
Source contains the C# project, build script, tests, and format notes.
Run Source\Build.ps1 with the Windows .NET Framework compiler installed.
Source\Build.ps1 -Test -GameFolder <game folder> builds generator tests and
checks exports with native War Wind routines. No development tools are needed
to use the compiled generator. Yavaun Unbound itself is unchanged by this package.

--------------------------------------------------------------------------------
7. MAP CODES AND STORAGE
--------------------------------------------------------------------------------
A map code preserves generation settings, both creature mixes, player numbers,
roads, bridges, walls, landmines, Crystal Shards, Wood and the editable map name.
It contains no game-folder or export-folder paths. It updates as edits change.
The map name is only a display name; it is not a complete map code.

The Map code buttons are Store, Copy, Paste. Store and Copy stay greyed out
until you draw something or change player numbers. Undoing all such edits
makes them unavailable again. Paste remains available.

To restore a map, use Paste, or paste the complete code beginning WWMC1- into
Seed and click Generate preview. The settings, drawings and player numbers
are restored, and Seed then shows the original base seed. If the clipboard
does not contain a recognizable code, Paste opens a manual-entry box.
That box also accepts codes split across multiple lines.

Changing generation settings requires Generate preview before copying or
storing the resulting recipe. Generating from an ordinary seed creates a
fresh map and clears manual edits. Restoring a map code retains its edits.

Integrity and compatibility checks reject damaged or unsupported codes.
The recreated map is checked for an exact match. Failed imports preserve the
current preview; incompatible generation rules or assets are reported.

STORING SEEDS AND MAP CODES

Both storage files sit next to WarWind-Map-Generator.exe and are included in
the archive. The extracted folder must be writable. Existing entries are
preserved; keep these files when replacing the application.

Stored Seeds.txt:
  Use Store beside Seed to append the current preview's original seed.
  Each seed occupies one line, without headings or blank separators:

  seed1
  seed2
  seed3

  New creates a fresh seed and preview. A stored seed contains only the seed;
  use the appropriate generation settings when generating from it.

Stored Map Codes.txt:
  Use Store beside Map code to append a complete edited-map recipe.
  Store is available only after a drawing or player-number edit.
  Entries are numbered and separated by a blank line:

  Map code 1:
  [map code]

  Map code 2:
  [map code]

  Numbering continues after the highest existing entry. Copy the code itself
  into Seed or use Paste to restore it. Map codes retain the generation
  settings and manual edits, unlike plain stored seeds.

--------------------------------------------------------------------------------
8. DRAWING TOOLS
--------------------------------------------------------------------------------
Select a tool from INTERACTION & DRAWING TOOLS above the map preview.
The menu contains the following items in this order:

Player numbers:
  Left-click a numbered starting marker to increase its assigned number;
  right-click to decrease it. Export requires every player number exactly
  once, with no missing or duplicate assignments.

Bridge:
  Drag a straight horizontal or vertical crossing over water. Bridge pieces
  occupy water and shoreline footprints. Dry land is left unchanged; bridge
  strokes do not create roads. A stroke entirely on land has no effect.

Road:
  Drag a straight horizontal or vertical line on land. The dominant drag
  direction determines alignment, and the preview follows the same line.

Wall:
  Click to place one solid wall or drag a straight horizontal or vertical
  line on clear land. Walls block movement and cannot overlap starting
  areas, units or other objects.

Landmine:
  Click to place one landmine or drag to place mines on clear land.
  This works even when generated landmine density is zero.

Crystal Shard:
  Click or drag on clear land to place harvestable crystal resource patches.

Wood:
  Click or drag on clear land to place harvestable wood resource patches.

For drawing tools, right-click a stroke to erase that selected type only.
Undo also targets only the selected type. Removing a stroke restores the
underlying map state while preserving strokes of other types.

Drawings cannot overwrite water, units or incompatible objects unless the
tool specifically supports that terrain. Resources and walls must leave the
immediate starting area clear. Edits are included in map codes and exports.

--------------------------------------------------------------------------------
9. CREDITS, RIGHTS & DISCLAIMER
--------------------------------------------------------------------------------
Author: Sloul Des Tucs

AI-ASSISTED DEVELOPMENT
Much of the Map Generator's code was written with OpenAI Codex under the
direction of Sloul Des Tucs. The author defined the features, made design
decisions, play-tested the tool and provided feedback. AI assistance was used
for technical investigation, code generation, automated checks and documentation.
Automated checks complement the author's in-game testing.

GAME RIGHTS AND ARTWORK
War Wind copyrights, trademarks, artwork and other game material belong to
their respective rights holders. The generator uses artwork and map templates
from an installed copy of War Wind. Creature portrait imagery, including
cropped portraits supplied for the interface, remains game-derived artwork.
No ownership of the base game or its assets is claimed by this utility.

OWNERSHIP NOTICE
War Wind Map Generator is a non-commercial, unofficial fan-made utility.
It is not affiliated with, endorsed by, or sponsored by SNEG or the game's
rights holders.

USAGE RIGHTS
All original code and other original material created for this utility are
the property of its author. You may not re-upload, redistribute or monetize
the utility without explicit written permission from the author.
These restrictions apply to the author's original contributions only.
Game-derived material and any third-party components retain their respective
rights and applicable licences.

WARRANTY & LIABILITY
THIS UTILITY IS PROVIDED "AS IS". USE AT YOUR OWN RISK.
The author shall not be held liable for data loss, game corruption, system
instability or software failures resulting from use of this utility.
