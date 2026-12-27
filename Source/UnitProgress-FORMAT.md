Unit work progress bars
=======================

Own, living, visible class-2 units show a gold bordered work bar, using the
same 24-pixel width and two-pixel fill height as the existing damaged-unit
health bars. Healthy units reuse the health position. If the HP overlay is
actually visible (enabled, HP below max), progress is six pixels above it.
Healing moves progress down. Vehicle/building health behaviour is unchanged.

The existing UnitHp unit entry calls a cdecl UnitProgressDraw callback through
0x652040, published by the launcher after relocating VehicleGatherImage.
This is only rendering: no simulation tick, timer, RNG, order or save data is
changed. The native visible-unit draw queue supplies object and screen/canvas
coordinates; the native bordered primitive 0x4444d8 queues the bar. Gold uses
native palette index 14, distinguishable from health green/red. No new hooks
in the game executable are needed beyond the existing UnitHp entry.

Native timer evidence
---------------------
0x426ef8 creates records 1..[0x4b3ae4] in a 750-record queue at 0x5425b8.
Records are nine bytes: unit ID +0, remaining uint16 +3, original uint16 +5,
timer kind +7. The encoded ID+0x800 form is also recognised. The native task
progress list at 0x456f7c reads the same remaining/original fields. 0x426f58
advances timers and removes completed records; native saves already store
them. No estimated wall-clock duration, extra save trailer or progress cache.

Task/timer pairs (confirmed in native task update/cancel paths):
  Technology research: task 0x13, timer 11.
  Training: tasks 0x19..0x1c, timer 12.
  Body upgrades: tasks 0x14..0x18, timer 13.
  Spell research: tasks 0x1d..0x30, timer 14.
The unrelated construction/repair timer 5 and spell-casting actions are not
included. Fill width rounds 24*(original-remaining)/original to nearest pixel.
Missing/cancelled/completed timers hide progress; invalid durations/counts,
wrong task/kind/owner or stale extension references are ignored safely.

Visibility and layout
---------------------
Only the local player's units disclose work progress; enemies and neutral
units do not. Native visible-queue placement retains fog/exploration rules.
Dead/contained/hidden units, menus, dialogs, end screens and the save picker
are excluded. Bounds match the existing HP overlay in classic mode and the
expanded canvas in enhanced mode, keeping the full border off the HUD.
Existing enhanced health clipping patch at 0x65a100 remains byte-compatible.
The HP visibility switch does not hide progress: when HP bars are disabled,
progress simply remains in the ordinary health position.

Build and validation
--------------------
Build-UnitHp.py rebuilds UnitHpCode (673 bytes, no COFF relocations), then
Build-VehicleGather.py and Build-Launcher.ps1 rebuild the native callback
and main launcher. The enhanced display DLL needs no changes for this feature.

UnitProgressTests.cpp runs 235 checks: all supported and unrelated tasks,
all four timer kinds, real native timer creation/advancement/completion,
suspended native work, current ratio, encoded IDs, health stacking/healing,
HP-hidden positioning, real assembly queue-hook callback, classic/enhanced
bounds, owner/visibility/mode filtering and malformed/stale data. The native
bordered-box call is captured by a logging substitute. Tests require the
research image work/shared-native-image.bin (not redistributed) and hp.bin
extracted from UnitHpCode in work/unit-progress. Launcher self-test passes;
native build succeeds with no imports. Full live-game visual verification
remains outstanding.
