# War Wind generator format notes

The generator writes ordinary WARMAP version 1 maps and WSC scenario descriptions.
The binary layout was checked against installed maps and the game's native readers.
Ghidra analysis of the original MAPEDIT.EXE is retained in the development research
folder, separate from this distributable. No original executable or artwork is bundled.

## Map container

Six ASCII bytes `WARMAP`, then a little-endian uint32 version of 1.
Each following block has two uint32 values: record width and record count,
followed by width * count bytes. The nine blocks are:

| Block | Width | Count | Meaning |
| --- | ---: | ---: | --- |
| 0 | 1 | 8 | Base terrain definitions |
| 1 | 1 | 8 | Terrain overlay definitions |
| 2 | 2 | 9216 | 96 x 96 terrain artwork cells |
| 3 | 2 | 36864 | 192 x 192 terrain classification and occupancy |
| 4 | 32 | 2048 | Map objects |
| 5 | 40 | 255 | Ordinary-unit extension records |
| 6 | 6 | 50 | Hero/leader extension records |
| 7 | 27 | 100 | Structure extension records |
| 8 | 4 | 1 | Retained native map footer, two values of 200 |

Total file size: 170998 bytes. The footer is not a map-size field.

Terrain and occupancy use row-major indexing, y * width + x.
Each artwork cell covers 2 x 2 world cells. In an artwork word, bits 0-1
select a base-art frame, bits 2-5 select one of the base definitions, bits 6-11
select an overlay frame, and bits 12-15 select an overlay definition.
A top nibble of 15 means no overlay. Generated coastlines currently use
unblended base tiles; shoreline transitions are a future improvement.

An occupancy word's low 11 bits reference a map-object index; high bits encode
terrain. Native movement checks confirm 0xf800 ground and 0xf000 water for
the generator's otherwise empty cells. Resource footprints are initialized by
the game from their object definitions, not guessed from preview colours.

Map-object fields used here: type at 0, category at 1, extension index at 2,
x/y at 4/6, art frame at 8, art resource at 10, and owner/clan at 24.
Faction leaders are category 2 units (types 12, 22, 32, 42), using the 40-byte
unit extensions. Category 1 is for recruitable heroes, using six-byte hero
extensions; a hero does not satisfy the startup requirement for a faction leader. Category 6 contains loose inventory/loot items and has no extension record; it
is not used for harvestable resource nodes.
Template records are read from the installed game and relocated into the new map.
Unused records remain zero, except object zero's native ice/winter flag.

The game supports smaller serialized record widths than its runtime structures.
For example, its map reader expands 32-byte things into a 124-byte runtime stride,
40-byte units into 120 bytes, and six-byte hero records into seven bytes.

## Scenario and category

Generated WSC files use `[General] GameType=0` and `CommunityMap=1`.
The additional marker chooses the Community maps filter in current Yavaun Unbound;
it is not a new native engine game type. The map remains a normal scenario.
MapPath points to `DATA\NETWORK\CMxxxxxxxx.LVL`.
Type1..Type8 are 3 for supported slots and 0 for permanently closed slots.
Races and teams remain configurable in Yavaun Unbound. No alliance is forced.

## Validation

GeneratorTests exercises 72 combinations of size, players, terrain, symmetry,
and orientation. It checks symmetry, object links, file round-trips, reproducible
seeds, equal resource counts, and player starts. Generation also checks connected
land, worker access to each resource, and clear routes between starts for both
one-cell units and two-by-two vehicles after resources are placed.

NativeMapTests runs the actual supported WW.EXE routines in an isolated test
process, replacing only file input and irrelevant event/network pumping:
0x444920 (header), 0x444dbc (terrain definitions), 0x444e3c (artwork),
0x444efc (occupancy), 0x444f3c (objects), 0x444fa0 (units),
0x445004 (heroes), 0x445068 (structures), 0x44516c (footer).
It also samples land/water with the actual 0x425568 collision query.
This proves parser compatibility and sampled collision behaviour, not full live
mission initialization, race conversion, AI quality, or long-term balance.

Startup leader recognition: WW.EXE 0x447370 checks category 2 unit-definition
kind 1, validates its owner, and registers the leader at 0x4473be. Native tests
now use that predicate and 0x423cd0 to verify starting leader placement.

## Generated content

Harvestable resources are terrain overlays plus native occupancy classes, not
category 6 items. Wood uses classes 0/1, crystal deposits 6/7. The native
predicates at 0x424e4c and 0x424f08 are exercised on every exported resource cell.
Artwork frames and matching collision stamps are read from installed maps.
A resource patch is a 2 x 2 world-cell artwork tile; it may contain several
harvestable subcells. Paired patches have equal species and resource patterns.

Relief uses native cliff/slope overlay stamps with collision classes 12-27;
these are basic isolated relief features, not a continuous elevation system.
Scenery uses category 5 type 0/3 decorative objects, with no loot objects.
Neutral creatures are category 2 types 0-11, owner 0, each with its own unit
extension. Creature budgets respect the 255-record native unit table.

Density percentages scale available safe spaced plots, not total map area.
Resource placement has priority, then creatures, relief and scenery. Counts
can be reduced when available space is exhausted. Creature species shares are
relative weights normalized to 100%; actual counts are approximate.

## Organic placement

All safe artwork cells are eligible. The former even-coordinate placement grid
is removed. Content budgets retain approximately the previous density scale,
while connected frontier growth forms irregular biome patches. Each resource
biome uses one native overlay material, with varied frames within that material.
Scenery and relief use local groups. Native resources remain classes 0/1 and 6/7.

Natural balance mirrors the land and starts, pairs content counts, and grows
opposing local shapes independently around corresponding habitat areas. Exact
Mirror and Half-turn modes still reflect every placement. Resource counts by
kind must match between opposing halves in every mode. Bonca adults and fledglings
share family groups when both species are enabled; other species form packs.

Route validation keeps camps connected for infantry and two-cell vehicles.
Resource accessibility includes gradual harvesting through connected forests;
it does not require a worker to stand beside every interior tree initially.
Regression checks cover resource adjacency, family proximity, natural variation,
exact symmetry, neutral ownership, native limits, and native harvest predicates.

## Blended terrain

The land-growth score includes a radial coastline falloff. Reserved corridors
curve between camps and the map centre. The reserved mask stays clear of content.
Native shore geometry uses a shared 97 x 97 vertex field over the 96 x 96 artwork
cells. Ambiguous diagonal crossings are removed. Shore frames are chosen from
native artwork shapes; occupancy uses native sand/water classes 29/30. Class 29
is verified walkable with the game's infantry collision routine.

Ground materials vary in broad noise regions, with native overlays 1/2/3 at
their boundaries. TerrainVariation=0 disables inland blending. Coast overlay 0,
water plants 4, and theme-specific hill overlays are retained in the map palette.
Resources change their harvest classes without replacing the underlying artwork.

Relief templates are entire eight-connected components from original native
hill overlays 6/7/8. Only complete small shapes away from map edges, without
objects or resources, are accepted. Paired copies are fitted into clear spaces.
This preserves coherent native cliff geometry instead of mixing unrelated pieces.

D3GR trimmed frame headers store origin x/y at 8/10 and height/width at 12/14.
The preview now observes that ordering when reading non-square overlay frames.
No original artwork or level files are bundled; templates are read from the
user's installed original maps and editor artwork.

Starter supplies: ordinary ground uses base variants 0/1; variants 2/3 contain crater markings. Starter supplies use native harvestable terrain stamps in the outer camp ring (8 wood and 3 crystal artwork patches per player when enabled). Opposing starter patches are reflected; natural variation still applies to the larger resource biomes.

Inland terrain: earth-theme secondary ridge material uses shared rounded corner masks around paired centres selected by inland depth, rather than the high noise threshold. Radius is limited by distance from water, and centres are spaced to avoid merging into strips. Primary ridge-theme ground remains the selected main material.


## Preview paths
Road strokes use native category 5, type 3 (rock road) objects with editor artwork 211.
Bridge strokes use native category 4, type 0 objects, editor artwork 214, frames 0-2
for vertical spans and 3-5 for horizontal spans. Each bridge piece occupies a 2x2
world-cell footprint; all four occupancy words retain their underlying terrain
class and reference the bridge object. No water is converted into a land causeway.
Undo rebuilds map data from the original generated preview and remaining strokes.
Manual paths may be asymmetric. Export validates player numbers, native object
references and worker/vehicle connectivity through actual bridge footprints.

Manual mine strokes use native category 5, type 0 objects. They are explicit user edits, independent of automatic mine density, and use separate undo/erase filtering from road and bridge strokes.

Water/Land formations adds Isles (32) and Inner Island (64). Isles uses symmetry-compatible island partitions and distinct player land components with protected camps and local supplies. Inner Island reserves a central land disk and clears an enclosing water ring, placing outpost resources outside its building area. Island validation permits disconnected naval layouts, but checks minimum island sizes and supplies when resources are enabled. Small 96x96 layouts with 6-8 players are rejected rather than reducing safe base space.

Map Type stores CommunityType=0 (Skirmish), 1 (Convoy) or 2 (Last Stand) in the WSC General section. Native GameType remains 0; updated Yavaun Unbound applies the community wave-mode rules after launch. Skirmish Maps, Convoy Maps and Last Stand Maps are subfolders of War Wind - Map generator. The launcher also scans the legacy Documents/War Wind folders. Old exports without CommunityType remain Skirmish.

Last Stand uses 1-3 centred allied starts, full 192x192 size, and at least 80% land. Formation selection remains available. Automated formation reserves all eight invasion corridors; other formations may need drawn bridges. Export validates all eight future invasion areas, regardless of the initial group count. Starting supplies remain concentrated near the allied base; island layouts can retain isolated peripheral resources.

Last Stand duration is configured in the in-game setup menu. The generator has no duration controls and exports SurvivalSeconds=0 as its unlimited fallback. In-game Unlimited is unchecked by default; check it for unlimited survival or enter 1-180 minutes (initial numeric value 35). The menu applies the chosen goal on Play without rewriting map files. Initial wave controls export FirstWaveSeconds (0-1800, default 480), WaveSeconds (60-600, default 120), WaveGroups (1-8, default 2), WaveUnits (1-64, default 4), WaveProgression=1, and the legacy fallback WaveCreature=7. PlayableSize=192. Native owner 0 is used for waves, not a hostile player slot.

Updated Yavaun Unbound increases initial group and unit counts by a compounded scale: x1.30 for wave 2, x1.35 for wave 3, then +0.05 per wave up to x2.00. Fractional growth is retained before rounding counts down. Maximum requested groups=8, units per group=64, subject to native unit capacity. Each subsequent wave interval shrinks by 10%, rounded down, minimum 60 seconds. The first wave uses the configured initial delay and schedules wave 2 using the initial interval. Default waves begin 2x4, 2x5, 3x7, 4x9. No creature health/damage changes are applied.

Starting resources are configured in the in-game setup menu, not the generator UI. Exports retain a 5000 default in active player banks; closed slots receive zero. The in-game override applies at launch without rewriting map files.

Yavaun Unbound version-3 save trailers retain the initial wave settings, completed wave number, next-wave time, elapsed simulation time, unlimited/timed goal, and progression flag. Older version-1/2 saves retain fixed waves and their original timer. Tactical pause stops survival and wave time. Unlimited games have no automatic time-based victory; timed games win at the selected duration.

Last Stand shows all twelve creature share inputs below the initial wave settings. These inputs edit WaveCreatureShares, separately from CreatureShares used for ordinary maps. The default wave mix is Rubble Fiend=100, every other type=0. Values are relative shares (0-100), normalized by their sum when spawning; zero excludes a species. An all-zero wave mix is rejected. Creature density is hidden for Last Stand because initial group/unit controls determine wave size; no wave creatures are placed on the initial map. Switching map types preserves each mix independently.

Last Stand exports [WaveCreatures] Type0 through Type11 in the same order as CreatureNames. Each value is the selected relative share. The legacy General WaveCreature=7 remains for compatibility. Updated Yavaun Unbound reads the full wave mix and uses deterministic low-discrepancy weighted sampling across successful spawns, preserving species proportions across small waves. Version-4 save trailers retain all twelve weights and the sampling serial along with the existing survival/progression data. Older saves retain Rubble Fiend waves and their original time/progression rules.

Convoy
------
CommunityType=1 now shares Last Stand generation: 1-3 centred allied starts, full 192x192, minimum 80% land, Natural balance on selection, starting supplies near the base, configurable terrain/formations, and the same escalating hostile wave settings and twelve-species mix. No wave units are preplaced. Normal Skirmish settings remain separate.

Convoy controls export ConvoyDirection (0 south-to-north, 1 north-to-south, 2 east-to-west, 3 west-to-east), ConvoyFirstSeconds (0-1800, default 60), ConvoyInterval (15-600, default 120), ConvoyUnits (1-64, default 4), ConvoyLossLimit (1-500, default 21), and ConvoyAX/AY/BX/BY. Endpoint resolution finds clear tiles near opposite edges reachable from the allied base. Missing routes require drawn bridges before export. A/B markers appear in the generator preview. Friendly convoys retain fixed counts/intervals while hostile waves follow the selected progressive settings.

Convoy exports SurvivalSeconds=2100 as its fallback; the game menu provides a 1-180 minute duration, default 35, or Unlimited when checked. Unlimited is unchecked by default. Starting resources are set in game. At the time limit defenders win if worker losses remain below the configured threshold; reaching the threshold causes native defeat. Arrivals are removed and do not count as deaths. Native owner 4 is reserved for non-playable allied Eaggra workers; only players 1-3 have starting positions.

The native version-5 trailer is 1164 bytes, extending the version-4 wave state with mode, friendly interval/count/limit, next friendly-wave frame, death/arrival counters, endpoint coordinates and 255 tracked escort IDs keyed by native unit extension slot. The checksum covers all preceding words. Earlier versions 1-4 remain readable with their original Last Stand rules and creature mix.

Resource density rescaling: the default is now 40. The general placement budget uses round(capacity * ResourceDensity * 2 / 100), doubling the old per-point budget without clamping effective density at the old 100% ceiling. The input range remains 0-100. Starter/outpost supply guarantees and protected travel routes remain unchanged; 0 disables all resources. New 40% reproduces old 80% counts and placements for identical settings and seeds.


Additional water/land formations
-------------------------------
Quatrefoil is WaterFormations=128, a four-lobed central water shape compatible
with quarter-turn symmetry. Its score uses a fourfold polar boundary, with
small seeded shore variation. Ring is WaterFormations=256, an annular water
formation with a reserved dry central core. Ring may isolate central land;
normal Skirmish accepts this layout, while wave modes still require drawn
bridges for invasion routes before export. Both use the normal land budget,
protected camps, resources, start-number checks and export pipeline.
Map-code settings and the selector preserve both additional formation values.
New Skirmish settings and the UI start at eight players; restored codes keep
their stored player count. Last Stand/Convoy retain their 1-3 player limits.
ShapeFormationTests.cs covers generation/export at all three sizes, two and
eight players, quarter-turn terrain symmetry, shape geometry, coverage and
map-code round trips. UI checks cover startup count and formation restoration.

Inner Island now defaults in the UI alongside Natural balance. The central
radius is max(9, playable-cell-span / 5), or 24 for wave modes. Resources
fill approximately half the usable island annulus at 40% resource density,
weighted by WoodShare, with an open central outpost area. Placement protects
starting camps and existing object footprints; zero density disables supplies.
