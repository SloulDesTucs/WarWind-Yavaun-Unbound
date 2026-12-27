================================================================================
                      War Wind: Yavaun Unbound - README
================================================================================
TABLE OF CONTENTS

 No. | Section
-----+-------------------------------------------------
 1 | FEATURES
 a |----- Display
 b |----- Controls
 c |----- AI & Pathfinding improvements
 d |----- Mechanics
 e |----- Multiplayer
 f |----- Extras
 2 | BALANCE CHANGES
 3 | INSTALLATION INSTRUCTIONS
 4 | OVERVIEW & HOW TO USE
 a |----- Truck gathering
 b |----- Controls & launcher usage
 c |----- Map & allies (Enhanced in-game menu)
 d |----- Compatibility names
 5 | UTILITY TOOLS
 a |----- Manual Guide
 b |----- Map Generator
 c |----- Replay Lab
 	6 |----- CREDITS, RIGHTS & DISCLAIMER
 7 | Licenses


--------------------------------------------------------------------------------
1. FEATURES
--------------------------------------------------------------------------------
 a |----- Display
- Precise unit stats appear in the HUD.
- Show completed trainings and buildings in the top-left corner of the screen.
- Toggle an in-game clock in the top-right corner.
- Display research costs.
- Display spell mana costs and effects.
- Display control-group numbers on units.
- Show an upward-filling recruitment progress bar beside Inns; it uses the shared recruitment-check timer and pauses during tactical pause.
- Show a progress bar for training and research.
- Show three-second glowing minimap markers for off-screen attack alerts affecting the player.
- Add an interactive map to the in-game menu during multiplayer maps.
- Integrate 63 HD videos into the main package through the existing display add-on.
- Show & select inactive workers when New UI is enabled.
- Add unit health bars.
- Optional Display Add-on & Smooth Camera:
  - Improved in-game graphics with soft shadows, contact shading, fire and magic lighting, animated water, and smoother fog of war. Press F7 to toggle effects.
  - Enhanced UI at 1280 × 720.
 b |----- Controls
- Auto-cast selected spells, sometimes with target choices, by right-clicking a spell in the HUD.
- Add Guard and Patrol actions with customizable hotkeys. Guard can target units, buildings, or ground.
- Double-tapping a control-group hotkey snaps the camera immediately to the group’s native center.
- A single click on a leader or hero portrait selects it; a double-click centers the camera on it.
- Right-click the minimap to center the camera immediately on that location.
- Drag and drop to build walls and roads, including diagonal walls.
- Add a Quit button to the in-game menu.
- Jump the camera to the latest attack.
- Add a tool to remap all hotkeys.
- Include tactical pause, allowing commands to be issued while paused.
- Double-click a unit to select all units of the same type.
- Use CTRL+1–9 to assign groups, then press 1–9 to select them. The group-assignment key can be changed.
- Drag and drop prioritizes military units over workers.
 c |----- AI & Pathfinding improvements
- Greatly improve multiplayer-map AI; campaign AI remains unchanged.
- Improve AI worker resource gathering, including node selection and pathfinding.
- Replay Lab supports development analysis of AI behavior and improvements.
- Vastly improve unit pathfinding.
- Improve worker gathering target selection, routes, and AI.
 d |----- Mechanics
- Allow heroes to be selected for follow-up campaign missions.
- Allow heroes to upgrade body parts like other units.
- Preview the affected area of spells.
- In-game Save/Load: save and load games without returning to the desktop.
- Save/Load UI supports both campaign and scenario save files.
- Save/Load UI allows folders to be created.
- Fix the Skirmish/Scenarios window so it opens in the center of the screen.
 e |----- Multiplayer
- Restore Skirmish/Scenarios functionality. Multiplayer remains unavailable.
- Add a new multiplayer-map setup UI for map selection, player count, colors, teams, and related options.
- Combine Free For All and Us vs. Them into a customizable Scenario mode with player count, teams, colors, and other settings.
- Add a map generator for Skirmish maps and experimental Convoy and Last Stand maps.
- Bundle maps created with the map generator.
 f |----- Extras
- Include a manual covering units, stats, spells, and changes made by the mod.
- Include a Replay Lab, mainly used and developed to analyze AI and enhance it.


--------------------------------------------------------------------------------
2. BALANCE CHANGES
--------------------------------------------------------------------------------
- Set Crystal Shard deliveries to 450 resources.
- Building speed x4.
- Simplified researchs.
- Added 15hp to all heroes.
- All units now have health regeneration rating of 0.15.
- All Obblinox units have health regeneration rating of 1.5.
- Forest movement penalty is now 2 points for normally affected units. Eaggra remain immune except Grenadiers.
- Made all mercenary units more special:
- Cavalier becomes Herdmaster, its stats are aligned with these of Boncas, minus 1 speed. Can tame boncas with a specific spell.
- Biker death explosion now deals damage.
- Roder has its speed aligned with cruiser and can now move onto water, its death explosion also deal damage but less than Biker.
- Shama'Li upgrade their body parts through the ''Insight'' spell researched in a temple by a Guru.
- Removed the ranged attacks of Defender, Templar, Squire, Knight.
- Increased dodge of Defender (+15%), Templar (+20%), Rogue (+10%), and Assassin (+10%).
- Increased accuracy of Ranger (+10%), Rogue (+20%), and Assassin (+25%).
- Decreased Defender and Templar recovery tick by 5.
- Landmines and Trucks become restricted to Obblinox Engineers. Other races and worker types cannot build them.
- Cruisers become restricted to Tha'Roon.
- Offensive walls become Forcefields (stronger than walls, allow friendly units to pass them) and are Tha'Roon restricted.
- Eaggra Druids begin with Regenerative Touch already learnt; its healing pulse rate is tripled without changing duration.
- Obblinox Sorceror begin with Fiery Bolt already learnt; fiery bolt area of effect increased from 5x5 to 7x7.
- Tha'Roon Psychic and Minister begin with Mental Blast and Fear already learnt.
- Decreased the movement speed of all War Machines by 2.
- Automate resource gathering with a worker in conjonction with a truck or cruiser.
- Increased truck capacity from 4 to 5 for passengers and resources alike.
- Decreased Cruiser capacity from 4 to 3 passengers.

--------------------------------------------------------------------------------
3. INSTALLATION INSTRUCTIONS
--------------------------------------------------------------------------------
Before installing, it is highly recommended to back up your save files.

Step 1: Download and extract the contents of this ZIP file into a normal folder.
Step 2: Keep the launcher wherever convenient.
Step 3: Close any running War Wind game and open WarWind-Yavaun-Unbound.exe.
Step 4: Configure your hotkeys and choose Save & Play. If asked, select the
        original WW.EXE in your Steam or GOG War Wind installation folder.
        If both editions are installed, select the edition you want to play.

OPTIONAL DISPLAY ADD-ON (MODERN GRAPHICS & Enhanced UI).
Click Install display add-on in the launcher's Display section. 
Press F7 during a mission to turn the effects on or off.
The effects start OFF on first use. HD videos are included in Source/Videos.

The launcher Display section provides Display mode (Windowed, Borderless fullscreen,
Fullscreen) and Renderer (Automatic, OpenGL, Direct3D 9). If the game runs slowly,
try OpenGL. Close War Wind, then use Save & Exit or Save & Play to apply settings.
Reset display settings selects Borderless fullscreen and Automatic; save to apply.
Changing these settings requires write permission to the game folder. The launcher
does not request administrator permission for presentation settings.
These controls require the display add-on. Existing preferences survive updates.
Advanced display settings opens cnc-ddraw config.exe in the game folder if present;
otherwise it opens ddraw.ini in Notepad. Close that editor to refresh the selectors.

Compatibility:
- Windows with .NET Framework 4.
- Steam and GOG WW.EXE versions
- Multiplayer is not supported.

Incompatibilities:
- Does not work with Artificial Remaster.
- Was not tested to any other mod combination than Artificial Remaster.

Removal:
Close War Wind, delete the launcher, and optionally delete the settings folder:
%LOCALAPPDATA%\WarWindTacticalPause
No installed game files need restoration.

Included source:
The Source folder contains the launcher and patch sources.
Build the launcher with WarWind-Yavaun-Unbound-Source.cs, LandRoutes-Payload.cs,
SharedVision-Payload.cs, and VehicleGather-Payload.cs using the .NET Framework
C# compiler, target winexe, platform x86, and references to System.Windows.Forms.dll
and System.Drawing.dll. Build-VehicleGather.py rebuilds the native gathering
payload with a 32-bit clang++ toolchain and Python pefile. Development tools
are not required to play.

--------------------------------------------------------------------------------
4. OVERVIEW & HOW TO USE
--------------------------------------------------------------------------------
War Wind: Yavaun Unbound is an unofficial expansion mod for War Wind, including tactical pause, customizable
hotkeys, interface improvements, map generation, AI improvements and Replay Lab.
Pause the action while selecting units, giving orders, placing buildings...

A- TRUCK GATHERING
------------------
- Put one worker or specialist worker aboard an owned truck, select the truck,
  and click a tree or crystal deposit using the normal resource-order control.
- The worker stores four resources in the truck, keeping the fifth slot free.
  It then gathers a full load of two resources before boarding and returning
  to an owned courthouse. This applies to both wood and crystal gathering.
- At the courthouse, the worker delivers its own load and unloads the truck
  two resources at a time until it is empty,
  then reboards and returns to gathering. Nearby resources are retargeted
  as deposits are exhausted. Stop or another task cancels the automation.
- Truck gathering supports trucks with one ordinary or specialist worker.
  Other vehicle types and additional passengers are not automated.
- Trucks require a living unit aboard to accept orders. Stored wood or crystals
  do not pilot the truck; control returns when a unit boards again.
- After loading a save, put the worker aboard and reissue the resource order
  to restart automation. Resources already carried by the truck are retained.

B- CONTROLS & LAUNCHER USAGE
----------------------------
- Use WarWind-Yavaun-Unbound.exe whenever you want the mod active. Launching the
  game normally through Steam or GOG uses its original controls.
- To activate: Press SPACE in a single-player game to pause or resume.
  If you change the tactical-pause binding, use your assigned key instead.
- SPACE was previously bound to Force Melee Attack.
  Which is now X and left-click by default. This binding can also
  be changed independently in the launcher.
- Menu navigation: Use the mouse, or Tab and Enter, in the launcher.
- Configuration: Click an action's assigned key, then press the key you want.
  Click elsewhere to cancel capture. Assigning an occupied key swaps bindings.
  Actions sharing an original game key are remapped together.
- Save & Play: Save your settings and launch War Wind.
- Save & Exit: Save your settings without launching the game.
- Reset defaults: Restore default bindings, then save to keep the changes.
- Saved configuration file:
  %LOCALAPPDATA%\WarWindTacticalPause\hotkeys.ini
  Use the launcher to edit bindings; manual edits must keep assignments unique.
- A small pale-blue PAUSED indicator appears near the upper-right of the play
  area while tactical pause is active.
- Keep the launcher running while you play so the PAUSED indicator can appear.

C- MAP & ALLIES (ENHANCED IN-GAME MENU)
--------------------------------------
In offline Skirmish, Last Stand and Convoy games, the pause menu shows a
snapshot of the native minimap, respecting exploration, fog and unit visibility.
Campaigns keep their mission-goal text. With no allies the preview remains
available and the selector reports that there are no allied players.

Choose an allied player's rectangular colour flag (no player text labels)
from the dropdown on the right; scroll the
open list if needed. Select the binocular icon to explore, or the sword to send military, then
left-click a location on the preview. One request can be queued at a time.
The cancel action icon below the sword withdraws the latest request. A queued
request is removed immediately; an accepted request is withdrawn when play
resumes, stopping only its still-assigned troops. Newer orders are preserved.
The AI evaluates it when play resumes and may decline for lack of available
troops. Reopen the menu to see the result. The binoculars send one idle
military scout. The sword sends up to six available fighters for offense or
defense, adjusted for visible threats, leaving at least one idle fighter behind.
Workers, leaders and troops already engaged in another task are not reassigned.

Accepted requests use native movement/attack orders. They remain suggestions;
the native AI can subsequently retask those troops. Pending requests are
cleared on load/new match and are not stored in saves or replay inputs yet.
This feature targets offline community modes; LAN multiplayer is unsupported.

The updated display add-on must be installed for the new panel to appear.
Close War Wind, then uninstall and reinstall the display add-on using this
launcher. Keep the launcher and display module from the same archive together.

D- COMPATIBILITY NAMES
----------------------
Existing settings, display-add-on backups and internal protocol identifiers keep
their previous technical names so existing installations remain compatible.
The launcher is now WarWind-Yavaun-Unbound.exe.

--------------------------------------------------------------------------------
5. UTILITY TOOLS
--------------------------------------------------------------------------------
Open these tools from Additional utilities in the launcher.

A- MANUAL GUIDE
----------------
Click Manual Guide to open War-Wind-Unit-Manual.pdf in your PDF reader.
The guide covers the four races, units, spells, buildings, neutral creatures,
heroes and vehicles. Tables give verified statistics and documented
prerequisites, with advanced notes explaining mechanics and uncertainties.
Each race's buildings follow its spells. Use Contents, PDF bookmarks and
profile links to navigate. Current mod differences are identified in the guide.

B- MAP GENERATOR
-----------------
Click Map Generator in the launcher, or Map generator beside Player name in
community-map setup. The generator supports Skirmish, Convoy and Last Stand.
Choose the map type and settings, then select Generate preview. The map name
remains editable. Interaction & Drawing tools let you adjust player numbers
and place bridges, roads, walls, landmines, Crystal Shards and wood.

Export map writes the map files and preview image. Skirmish, Convoy and Last
Stand maps are stored in their matching folders inside War Wind - Map
generator. The archive includes the current maps in all three folders.
Existing maps under Documents\War Wind are still found. Exporting
from the generator opened through map setup refreshes the community-map list
and selects the new map. Standalone exports require restarting War Wind to
refresh that list.

Seeds and edited map codes allow maps to be recreated. Store saves them in
Stored Seeds.txt and Stored Map Codes.txt beside the generator. Keep the
War Wind - Map generator folder beside the launcher. Its README.txt contains
the full generation, drawing, storage and export instructions.

C- REPLAY LAB
--------------
AI investigation reports include a concise -ai-investigation-brief in TXT,
HTML, JSON and CSV. It combines production outcomes and evidence-led priorities,
with exact event/group references, interpretation limits and the next useful
check. Priority indicates investigation order, not a verdict on AI quality.
Recorded human actions are excluded from the AI queue; uncertain clan control
is kept separate. A later observed training completion is shown as context
rather than treating an earlier delay as a permanent failure.

-ai-cases.json (schema 2) and -ai-case-index.csv retain every generated causal
case. Human-readable focused summaries remain limited; the machine exports
list complete and focused counts separately. Primary event/group lists give
exact case membership. First/last bounds do not mean every intervening event
belongs to that case. -ai-review.csv likewise retains the complete generated
finding set. Stable local case IDs are paired with the recording fingerprint.

Analyze recording, automatic reports after Stop and the --ai-review command
all generate the combined brief and evidence exports. Existing recordings can
be reanalysed without playing another match. Older formats keep missing channels
unavailable. Recording/build fingerprints identify the evidence used; analysis
does not apply present-day research requirements to historical matches.

AI investigation exports now include evaluated production-guard reasons,
training approaches and work timers, worker/resource recovery branches, and
sampled net bank changes. Analyze recording writes -ai-causal-report.txt/.html,
-ai-cases.json and typed evidence CSVs beside the existing reports.
These distinguish observed facts from investigation candidates and unavailable
native details. Nearby units are not assumed to be blockers; a bank change
is not automatically a particular purchase or resource delivery.
Restart through the updated launcher and record a new match for these channels.
Old recordings still open; missing facts cannot be recovered retroactively.

AI investigation tabs:
- Training trips follows assigned trainees through travel observations, timer
  start/end, interruptions and observed class changes. Select a row and Inspect
  in replay to see the recorded position. Stationary approaches are leads for
  investigation, not proof of a blocked path or failed paid training.
- Friendly targets distinguishes an attack-capable order from measured HP loss.
  A matching order/damage sequence is stronger evidence than HP loss alone;
  unmatched area/object effects retain an unknown cause.
- Spell & study orders lists spell-learning, research and cast requests, with
  spell names, source and time. An order does not establish payment, completion,
  mana use, a successful cast or a hit. A learning choice is not a map object.
Each tab has clan and type/status filters, evidence details and replay links.
The matching recorded identity is checked before selecting an actor or target.

Review AI behaviour:
1. Open Replay Lab and select AI analysis, then choose a .wwrl recording.
   You can also open AI analysis while watching a tactical recording.
2. Use the player selector to inspect one clan or compare all recorded clans.
   Overview shows banks, army peaks, production and measured combat damage.
3. Findings lists repeated production blockers, replaced training assignments
   and candidates for spending/deployment problems. Filter by clan, category,
   evidence type or match period. Read each finding's interpretation limits.
4. Select a finding and Inspect in replay to open its time on the tactical map.
   If an actor was recorded, the viewer selects and centres on that object.
5. Production follows native eligibility, assigned actors, observed training
   timers and correlated class changes. Combat matrix shows who damaged whom.

Analyze recording also writes focused -ai-review.txt, .html and .csv reports
beside the other reports. AI incidents, spell orders and training journeys
also have their own CSV files: -ai-incidents, -ai-spell-orders and
-ai-training-journeys. No running game is needed. Repeated checks are not
paid production attempts; high banks are leads, not proof of waste. Missing
channels show as unavailable. Old recordings retain their original rules and
research masks; they cannot establish the effect of later AI changes.

Watch an existing recording:
1. Open Replay Lab and click Watch recording.
2. Choose a .wwrl file. War Wind does not need to be running.
3. Press Play. Change speed, drag the timeline or select a match event to seek.
   Select an object to inspect it; use Follow, pan/zoom and player filters.

The viewer shows a recorded tactical map, not rendered War Wind game footage.
It uses the observed positions, HP, orders, economy and events. Positions move
when another observation is available; unrecorded motion is not invented.
The protected starting save supplies initial terrain and saved player colours
when available and verified. Keep the matching -start.NSV with the recording
when sharing it. Without it, the viewer uses a grid and fallback colours.
This is an observer view; historical fog of war and full spell animations were
not recorded. Player filters select objects, not a reconstructed player vision.
Clock jumps, stale observations and partial recordings are labelled. Times are
recorded game-clock times; pause/resume can make that differ from active play.
Entity-rich recordings (formats 4-7) can be watched across launcher builds.
Older recordings without entity positions remain available for text analysis.

Experimental game playback is a separate test that reruns the engine. It still
requires the exact original build/save, may diverge, and is not certified for
complete matches. Watching the tactical recording does not rerun AI or RNG.

Open Replay Lab from Additional utilities in the launcher. Start War Wind using
Save & Play. For a new recording:
1. Start a new offline community match, pause immediately and save it.
2. In Replay Lab, Attach to test game and Choose starting save.
3. Select Record after next load, then use Load in War Wind. The selected
   starting save is copied into Recordings and loaded automatically.
4. Play normally. Tactical-pause orders are recorded in their original order.
5. Before leaving the match, select Stop / save recording. The game-thread
   window-message handler can acknowledge Stop while tactically paused or
   unfocused; resuming simulation is not required. Keep the game and Replay Lab
   open until saving completes. Delayed acknowledgement preserves a recovery
   copy and keeps Stop pending rather than abandoning the recording.

Recordings, protected starting saves and reports are kept in Recordings beside
the launcher. Analyze recording opens readable match analysis without requiring
a running game. Open reports folder reveals the CSV, text and HTML reports.
Reports cover orders/sources/targets, actual HP outcomes, alliance flags, native
work timers, credits, worker/unit/building counts and periodic snapshots.
New recordings also include helper decision reasons, evaluated-target visibility
changes and detailed worker-state transitions. The decisions, visibility,
production and worker-states CSV files supplement the main report. Production
requests are separated from observed work/outcome signals; an unconfirmed
outcome is not called a failure. Recent Seer/Clairvoyance inputs are correlation
cues, not proof that the spell caused an AI response. Older recordings remain
readable, but their missing channels cannot be reconstructed.

Detailed diagnostics in new recordings:
- Native production checks record actual eligibility results, native prices,
  prerequisite masks, housing/Inn-space checks and the selected worker.
  The production-pipeline CSV follows assigned actors into training timers,
  class changes, hiring and interruptions. Unresolved outcomes stay unconfirmed.
- Coverage records pair game-clock values with actual work-callback counts
  and background clock probes. Resume captures a full state snapshot. A
  clock jump is not automatically described as lost simulation.
- Damage-causes preserves native caller addresses, raw arguments and paired
  HP outcomes. Known routines are categorized; unknown causes stay unknown.
- Leader-loss records leader/phase transitions, remaining training workers,
  preferred allied anchors and issued protection/reinforcement orders.
- Compare recordings: choose an earlier and a later file to compare spending,
  sampled unit composition, buildings, idle-worker peaks and combat outcomes.
  Different maps, starting states and human actions can affect the result.
  Comparison reports do not prove that a build caused an improvement.

These additions require a fresh recording through the updated launcher and
Replay Lab. Older files remain readable; missing channels are unavailable,
not zero activity. Native rejection checks not captured by these probes stay
unknown. Production observation does not grant resources or change AI orders.

Recording status distinguishes Recording, Paused, Saving and Saved. Completion
checks the recording checksum, protected starting save and final snapshot.
AI reports also provide a compact strategic timeline, confirmed training
composition, repeated spell-order groups and prerequisite-blocker summaries.
CSV exports retain exact event references for detailed investigation. Orders
are distinguished from successful effects, and missing observations are not
reported as proof of inactivity. These reports also work on existing recordings.

Enemy-base assault exports cover every known computer player, independently
of the human player's fog of war. The -ai-base-assaults.txt/.csv reports group
hired unit identities near enemy buildings; -ai-base-timeline.csv records sampled
activity; -ai-base-orders.csv records native/helper order changes; and
-ai-base-target-checks.csv records visibility, detection and path rejection.
New recordings sample target checks at most every eight simulation seconds per
unit near a base. Older recordings retain activity analysis but cannot prove
whether a valid target was ignored. Activity counts are samples, not time spent;
missing units are not assumed dead. Restart with the matching updated launcher
and Replay Lab to capture these additional channels.

Playback mismatch reports include the checkpoint interval and candidate entity
differences with observation ages. These candidates are not proven causes;
reliable deterministic visual playback remains experimental.

Investigation flags identify sustained idle candidates, high resource banks,
stalled building targets and military presence near enemy bases without a
recorded damaging hit. These are leads for analysis, not automatic AI verdicts.

Recording files have checksums and atomic recovery saves. Stop completion is
explicit. If the game exits unexpectedly, the last copied events are preserved
as an incomplete recovery recording where possible. Capacity is four times the
previous size; a warning appears at 90%. A missing tail is never called complete.
The original starting save is not edited; its protected copy is hash-checked.

Test playback loads the same starting state and compares observed world hashes.
A mismatch pauses playback and writes a component comparison. Strategic AI and
RNG still rerun: complete deterministic visual playback is not established.
New recordings require War Wind started through the matching updated launcher.
Old recordings remain readable for analysis; cross-build playback is rejected.
No recording occurs unless armed. Cancel experiment restores normal input.
The diagnostic hooks support offline Annihilation, Assassinate, Last Stand and
Convoy. See Source/ReplayLab-FORMAT.md and ReplayLab-TEST-RESULTS.txt for details.

Replay Lab records orders during tactical pause and can process Stop without
resuming simulation. Pause duration is logged; playback skips the waiting time.
Recordings include sparse position/target observations for AI analysis. Full
deterministic visual playback remains experimental. Use the updated launcher
and Replay Lab together; old recordings remain available for analysis.

AI analysis recordings can include an -ai-debug.csv sidecar with helper status,
orders and production requests. See Source/SkirmishAi-NOTES.txt for details.

--------------------------------------------------------------------------------
6. CREDITS, RIGHTS & DISCLAIMER
--------------------------------------------------------------------------------
Mod author: Sloul Des Tucs

AI-ASSISTED DEVELOPMENT
Much of Yavaun Unbound's code was written with OpenAI Codex under the direction of
Sloul Des Tucs. The author defined the features, made design decisions,
play-tested the mod and provided feedback. AI assistance was used for
technical investigation, code generation, automated checks and documentation.
Automated checks complement the author's in-game testing.
This note describes Yavaun Unbound's development process. Third-party code and
components remain credited to their respective authors below and in section 7.

THIRD-PARTY CREDITS (and their respective licenses in the ''Licenses'' folder)
- Jean-Laurent Rouzies: WarWind Artificial Remaster. Yavaun Unbound includes
  adaptations of its double-click selection, control groups, graphics hooks,
  shaders and palette compatibility fix. Its custom cnc-ddraw build includes
  the backdrop and Modern Graphics patches. These contributions are credited
  under their supplied MIT licence notices.
  https://github.com/jlrouzies-fr/WarWind-ArtificialRemaster
- FunkyFr3sh and contributors: cnc-ddraw, the renderer bundled with the
  optional Modern Graphics add-on. MIT licence.
  https://github.com/FunkyFr3sh/cnc-ddraw
- Microsoft Corporation: Microsoft Detours, included in cnc-ddraw. MIT licence.
- Lode Vandevenne: LodePNG, included in cnc-ddraw. zlib licence.

The renderer supports Artificial Remaster's backdrop feature, but Yavaun Unbound
currently does not supply or enable that backdrop image. No HD cutscenes
are included in this package.
Full third-party licence notices are reproduced in section 7 below.

Game ownership: War Windâ€™s rights belong to their respective holders.

OWNERSHIP NOTICE: This modification ("Mod") is a non-commercial, fan-made
creation. War Wind is published by SNEG. All rights, titles, and intellectual
property concerning the base game belong to their respective rights holders.

War Wind: Yavaun Unbound is an unofficial fan-made mod. It is not affiliated
with, endorsed by, or sponsored by SNEG or the game's rights holders.

USAGE RIGHTS: All original code and other original material created for this
Mod are the property of the Mod author. You may not re-upload, redistribute,
or monetize this Mod without explicit written permission from the author.
These restrictions apply to the author's original contributions only.
Third-party components and adaptations remain subject to their respective
licences, including the permissions reproduced in section 7.

WARRANTY & LIABILITY: THIS MOD IS PROVIDED "AS IS". USE AT YOUR OWN RISK. The
author shall not be held liable for any data loss, game corruption, system
instability, or software failures resulting from the use of this Mod.

--------------------------------------------------------------------------------
7. Licenses
--------------------------------------------------------------------------------
The following notices apply to the third-party components and adaptations
included in Yavaun Unbound. Copies are also provided in the Licenses folder.
They apply to their respective contributions; original Yavaun Unbound material
remains subject to the usage rights in section 6.

Upstream references to repository paths or assets describe Artificial
Remaster's original distribution. Yavaun Unbound does not include HD cutscenes
or a backdrop image.

ARTIFICIAL REMASTER â€” Jean-Laurent Rouzies
File: Licenses/LICENSE-ArtificialRemaster.txt

MIT License

Copyright (c) 2026 Jean-Laurent Rouzies

Permission is hereby granted, free of charge, to any person obtaining a copy
of this software and associated documentation files (the "Software"), to deal
in the Software without restriction, including without limitation the rights
to use, copy, modify, merge, publish, distribute, sublicense, and/or sell
copies of the Software, and to permit persons to whom the Software is
furnished to do so, subject to the following conditions:

The above copyright notice and this permission notice shall be included in all
copies or substantial portions of the Software.

THE SOFTWARE IS PROVIDED "AS IS", WITHOUT WARRANTY OF ANY KIND, EXPRESS OR
IMPLIED, INCLUDING BUT NOT LIMITED TO THE WARRANTIES OF MERCHANTABILITY,
FITNESS FOR A PARTICULAR PURPOSE AND NONINFRINGEMENT. IN NO EVENT SHALL THE
AUTHORS OR COPYRIGHT HOLDERS BE LIABLE FOR ANY CLAIM, DAMAGES OR OTHER
LIABILITY, WHETHER IN AN ACTION OF CONTRACT, TORT OR OTHERWISE, ARISING FROM,
OUT OF OR IN CONNECTION WITH THE SOFTWARE OR THE USE OR OTHER DEALINGS IN THE
SOFTWARE.

---

What this licence covers: the source code, the patch sets (`src/patchsets/`),
the installer, the shaders, the tools and the documentation written for this
project. The cnc-ddraw patches in `third_party/cnc-ddraw/` are offered under
cnc-ddraw's own MIT licence (see that folder).

What it does NOT cover: War Wind itself. The game's art, music, sound, video
and text are the property of their rights holders (DreamForge Intertainment /
SSI and successors) and cannot be licensed here. Everything derived from them,
that is `assets/backdrop.png`, the AI-upscaled cutscenes distributed with the
releases, the screenshots of the original game in `docs/images/` and the
banner, stays subject to those rights. They are provided only for use with a
legitimately owned copy of the game, and no licence to them is granted or
implied by this file. Third-party components keep their own licences (see
THIRD-PARTY-NOTICES.txt in the releases).

CNC-DDRAW â€” FunkyFr3sh and contributors
File: Licenses/LICENSE-cnc-ddraw.txt

cnc-ddraw (ddraw.dll), by FunkyFr3sh - https://github.com/FunkyFr3sh/cnc-ddraw
ddraw.dll is cnc-ddraw built with this project's backdrop and Modern Graphics patches. The patches and the rebuild notes are in
https://github.com/jlrouzies-fr/WarWind-ArtificialRemaster/tree/main/third_party/cnc-ddraw


MIT License

Copyright (c) 2025 github.com/FunkyFr3sh

Permission is hereby granted, free of charge, to any person obtaining a copy
of this software and associated documentation files (the "Software"), to deal
in the Software without restriction, including without limitation the rights
to use, copy, modify, merge, publish, distribute, sublicense, and/or sell
copies of the Software, and to permit persons to whom the Software is
furnished to do so, subject to the following conditions:

The above copyright notice and this permission notice shall be included in all
copies or substantial portions of the Software.

THE SOFTWARE IS PROVIDED "AS IS", WITHOUT WARRANTY OF ANY KIND, EXPRESS OR
IMPLIED, INCLUDING BUT NOT LIMITED TO THE WARRANTIES OF MERCHANTABILITY,
FITNESS FOR A PARTICULAR PURPOSE AND NONINFRINGEMENT. IN NO EVENT SHALL THE
AUTHORS OR COPYRIGHT HOLDERS BE LIABLE FOR ANY CLAIM, DAMAGES OR OTHER
LIABILITY, WHETHER IN AN ACTION OF CONTRACT, TORT OR OTHERWISE, ARISING FROM,
OUT OF OR IN CONNECTION WITH THE SOFTWARE OR THE USE OR OTHER DEALINGS IN THE
SOFTWARE.

MICROSOFT DETOURS â€” Microsoft Corporation
File: Licenses/LICENSE-Microsoft-Detours.txt

Microsoft Detours (part of cnc-ddraw)


# Copyright (c) Microsoft Corporation

All rights reserved.

# MIT License

Permission is hereby granted, free of charge, to any person obtaining a copy of
this software and associated documentation files (the "Software"), to deal in
the Software without restriction, including without limitation the rights to
use, copy, modify, merge, publish, distribute, sublicense, and/or sell copies
of the Software, and to permit persons to whom the Software is furnished to do
so, subject to the following conditions:

The above copyright notice and this permission notice shall be included in all
copies or substantial portions of the Software.

THE SOFTWARE IS PROVIDED *AS IS*, WITHOUT WARRANTY OF ANY KIND, EXPRESS OR
IMPLIED, INCLUDING BUT NOT LIMITED TO THE WARRANTIES OF MERCHANTABILITY,
FITNESS FOR A PARTICULAR PURPOSE AND NONINFRINGEMENT. IN NO EVENT SHALL THE
AUTHORS OR COPYRIGHT HOLDERS BE LIABLE FOR ANY CLAIM, DAMAGES OR OTHER
LIABILITY, WHETHER IN AN ACTION OF CONTRACT, TORT OR OTHERWISE, ARISING FROM,
OUT OF OR IN CONNECTION WITH THE SOFTWARE OR THE USE OR OTHER DEALINGS IN THE
SOFTWARE.

LODEPNG â€” Lode Vandevenne
File: Licenses/LICENSE-LodePNG.txt

LodePNG, by Lode Vandevenne (part of cnc-ddraw)


LodePNG version 20180910

Copyright (c) 2005-2018 Lode Vandevenne

This software is provided 'as-is', without any express or implied
warranty. In no event will the authors be held liable for any damages
arising from the use of this software.

Permission is granted to anyone to use this software for any purpose,
including commercial applications, and to alter it and redistribute it
freely, subject to the following restrictions:

    1. The origin of this software must not be misrepresented; you must not
    claim that you wrote the original software. If you use this software
    in a product, an acknowledgment in the product documentation would be
    appreciated but is not required.

    2. Altered source versions must be plainly marked as such, and must not be
    misrepresented as being the original software.

    3. This notice may not be removed or altered from any source
    distribution.


Jyo the Helper: Shama'Li Inns can offer him when a living Guru is present
in the clan, including Workers and Mercenaries modes. There is no additional
population, resource or campaign appearance requirement.
Arrival chance, Inn room, hiring cost and unique-hero rules still apply.

Unique Inn heroes: a waiting or recruited hero cannot appear in another Inn.
Send away releases the identity for other eligible clans, but permanently
excludes that hero from all Inns of the rejecting clan for this match.
Rejection history survives saving/loading and clears for a fresh match.
See Manual Guide: Heroes / uniqueness & rejection.

Guard / Patrol (hotkey-only)
- Guard: F2. Patrol: F3. Rebind beneath Select All Units On Screen.
- Select units, press the hotkey, left-click a valid target/location.
- Escape or right-click cancels targeting; another order replaces the plan.
- Guard follows moving allies before fighting; stationary guards defend nearby.
- Patrol loops between each unit's original position and the clicked point,
  resuming the route after combat. Plans are saved with the match.
- The display add-on with Enhanced UI supplies the animated blue cursors.
- See Manual Guide, Guard & Patrol (page 83).


Obblinox AI prioritizes caster facilities and Crumble study, balances caster/warrior recruitment, and assembles equal Crumble-ready caster/Veteran pairs. Crumble favors spotted Inns and Courthouses; Fiery Bolt targets enemy clusters or Shamans while checking nearby allies. Shared AI policy applies across supported modes.

Tha'Roon AI prioritizes Clairvoyance learning on the Minister and one Psionic at home, then reveals search areas and known hostile bases. Ordinary assaults balance Rogues and Psychics. One available empty Cruiser may carry three Psychics against a revealed leader; it returns to base after the strike, mana depletion or casualties and waits for replacements and mana. Targets update only while spotted. This transport policy requires live validation.

Clairvoyance and Seer share their temporary vision with direct mutual allies, including allied computer players. Spell durations remain unchanged.

Rovers can travel over land and water. Their route planning uses the unit footprint and retains terrain, obstacle and enemy Forcefield restrictions.

AI follow-up: gathering districts use leaders before headquarters exist and avoid already claimed explicit nodes. Leaderless enemy units take priority over their buildings; other opponents follow, with building cleanup last. Unprepared military can respond to nearby detected threats. Minister/Psionic Clairvoyance study gets priority and reveal searches cover edges and interior. Native costs, visibility and recruitment consequences remain enforced.
