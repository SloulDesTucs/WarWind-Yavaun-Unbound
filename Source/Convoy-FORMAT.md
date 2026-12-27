Convoy prototype
================

CommunityType=1 reuses Last Stand hostile wave growth/mix, survival clock and victory hook. Only 1-3 allied defender starts are playable. Native owner 4 stays closed and has no AI controller; runtime Eaggra workers (native type 33, upgraded worker 34 accepted for tracking) belong to owner 4 and are allied both ways with defenders. They receive native move orders to B, not player commands. Hostile wave targeting includes living escorts as well as defenders.

Generator defaults: ConvoyFirstSeconds=60, ConvoyInterval=120, ConvoyUnits=4, ConvoyLossLimit=21. Bounds are 0-1800, 15-600, 1-64, 1-500 respectively. ConvoyDirection=0 south/north, 1 north/south, 2 east/west, 3 west/east. ConvoyAX/AY/BX/BY resolve reachable clear endpoints near the selected opposite edges. Both endpoints must connect to the allied base; users may need bridges for river/island formations. Runtime accepts coordinates 1-190, with direction-based fallback endpoints at 8/183.

Convoy duration is mandatory in game setup: 1-180 minutes, initial value 35. Generator exports 2100 seconds as fallback. The shared Unlimited checkbox is hidden/ignored for Convoy; Last Stand keeps its unlimited default. Custom setup message 0x8137 with wParam=1 now returns 0 for ordinary modes, 1 for Last Stand, 2 for Convoy. Duration validation returns seconds or -2 for invalid input. Both native and enhanced menus use these rules. Cancel does not commit.

The simulation runs at 16 ticks per second. Tactical pause stops both timers. Friendly waves use fixed counts and intervals; hostile waves escalate independently. Native unit/object budgets are respected, with eight unit slots reserved from hostile waves for escorts. Blocked/full spawning can reduce or skip a friendly batch without inventing losses. Native movement handles route following; orders are refreshed periodically if necessary.

Tracking uses extension-slot -> object-ID pairs. Missing, replaced or dead tracked workers count once toward the loss counter. Living workers reaching within three tiles of B are untracked, counted as arrived, then removed with native unit cleanup (0x45a1f4, effects disabled) and deallocation (0x42bfb4). Arrivals never count as deaths. At the configured threshold, the mode submits the same native 0x7f local-defeat command used by the engine for local leader loss, exactly once; it does not fake a campaign ending or remove defender leaders. Loss takes precedence over timed victory.

Version-5 save record layout (1164 bytes): the first 24 words match version 4 (magic, version=5, initial hostile interval/groups/units/size, next hostile frame, hostile wave count, frame, duration, progression, 12 creature weights, species serial); ConvoySaveState then stores 11 words (mode, friendly interval, units, limit, next, lost, arrived, AX, AY, BX, BY) plus 255 tracked IDs; final FNV checksum covers all prior 290 words. Mode=1 is Convoy, 2 is Last Stand. Restoring validates counters, coordinates, timing bounds, weights and tracked ID ranges. Versions 1-4 restore as Last Stand, preserving their original timers, progression and mixes. No authored map files or mines are repaired.


Ferry evacuation exits
----------------------
New generator exports set General ConvoyFerry=1. A protected inlet reaches the appropriate map edge. B is a shore boarding area; neutral type-3 Ferry vehicles spawn at the adjacent water berth. Ordinary Convoy maps without this flag retain their previous arrival behavior and their terrain is never rewritten by Yavaun Unbound.

Only tracked escorts may board. Native boarding (0x43c008) retains a four-passenger manifest and marks passengers aboard. A full Ferry departs; a partial load departs 20 simulation seconds after its first passenger. While departing, further workers wait on shore for the replacement. Ferries advance through the inlet using native 2x2 collision removal, position update and placement. At the edge, passenger IDs are detached before native unit cleanup and vehicle cleanup (0x43bbe4). Evacuations count on departure completion, never as deaths. Boarded workers are excluded from hostile targeting.

Current save trailers are version 6, 1200 bytes: version-5 data, nine additional words (enabled, Ferry ID, vehicle extension, departing, direction, first-board frame, next movement frame, berth X, berth Y), then FNV checksum. Native save blocks retain the Ferry and passenger records. Versions 1-5 remain readable; version 5 retains its former arrival behavior.


In-game loss counter (enhanced display)
--------------------------------------
A read-only exported ConvoyHudState bridge (magic 0x48435657, version 1) is
published at 0x65203c by the launcher. It points to lastStandEnabled,
lastStandMode and the existing convoyLost counter; it does not count deaths
separately or modify simulation/save behaviour. Saved convoy losses therefore
appear directly after restoration, and evacuated workers remain excluded.

The enhanced renderer displays "Kill Count: x" at x=10, eighteen pixels above
the top of the leader/hero/idle-worker portrait strip. The 11-pixel text strip
uses HUD palette colours and is marked as UI for lighting/fog processing.
Convoy chat input is anchored another eighteen pixels higher than usual,
leaving clearance for a twenty-pixel input line. Wrapped portrait rows are
respected. If the portrait strip reaches the top of the screen, the counter
hides rather than covering chat or writing out of bounds. Other modes retain
their original chat position. No input hooks or focusable widgets are added.
Menus, dialogs, save/load and end screens do not display the counter.

Validation: 5,729 renderer fixture checks for live counts, restored values,
mode gating, safe pointer reads, painting bounds and chat/portrait clearance;
relocated native bridge addresses checked against payload symbols; launcher
self-test and full native/graphics builds pass. Native UI palette/FX calls
are substituted in the fixture. Live-game visual verification remains open.
