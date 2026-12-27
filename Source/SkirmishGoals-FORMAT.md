Skirmish Goals
==============

Control 512 (label 513) selects Annihilation (0, default each new setup) or Assassinate (1). It appears above the team preset selector in the native and enhanced setup screens. Only offline Skirmish uses this control; Convoy, Last Stand and other game types retain their own rules. Changing a selection edits session state, never LVL/WSC files. Play captures the goal and the supported non-closed player mask; Cancel commits neither.

A verified entry hook at 0x459d48 dispatches to the dynamic predicate when enabled, before the native local-leader-loss check. Otherwise it replays the original six bytes and preserves native processing. Annihilation counts living class-2 units, including workers, creatures owned by players and embarked passengers, plus class-3 vehicles. Buildings alone do not keep a side alive. Assassinate counts actual faction leaders (unit types 12/22/32/42), independently of the native AI commander pointer, which can be reassigned to another unit after a leader dies. Neutral objects and closed slots are excluded. Mutual allies share victory: all opposing sides must lose their required units/leaders; the local side is defeated only when no allied required unit/leader remains. Native command 0x7f handles local defeat once.

Every 64 simulation ticks, offline Annihilation AI uses SkirmishAi-Source.h.
It selects spotted enemy units/buildings, intercepts enemies within 12 tiles
of allied workers/buildings using eligible troops within 28 tiles, and sends
proactive groups of 3-6 locally clustered combat units to a shared target.
Scattered idle reinforcements can rally toward the leading troop to form a group.
A 12-second per-unit cooldown limits retargeting. An isolated building attacker
that makes no HP progress for 20 seconds can regroup toward another own troop.
Assassinate keeps its previous spotted-leader priorities. Native exploration
continues; scouts/workers/leaders, carried troops, busy special tasks, explicit
ally requests and human players are not commandeered. There is no human-target
preference. Native vision queries guard all new target assignments.

Every 15 simulated seconds, the Annihilation economy watchdog requests native
operation 6 (recruitment, request bit 0x40) below eight workers with >=600 credits,
and operation 11 (basic warrior training, bit 0x80) with >=3000 credits, >=6
workers, fewer than 24 combat units and fewer than twice the worker count.
Only native AI request words are set: the normal planner still decides whether
housing, costs, workers, prerequisites and production availability permit work.
No free units/resources or forced construction is introduced. It does not yet
expand multiple taverns or classify idle workers, nor guarantee spending every
credit. Memory resets on scenario configuration/load. Tactical pause stops AI
updates; campaign, network, Last Stand and Convoy policies are unchanged.

Skirmish saves append a separate 20-byte record: magic 0x474f5743, version 1, goal 0/1, participating player bitmask, FNV checksum over the first four words. Existing successful-save and load callbacks write/restore it. Missing or invalid trailers disable the override; old saves retain authored objectives. Native save blocks and map files remain unchanged. The launcher save inspector recognises and validates this trailer as well as the existing Last Stand/Convoy trailers, preserving fresh-process offline load preparation.


Local leader-death bypass correction
-----------------------------------
The native unit-removal loop has a second immediate local-defeat dispatch at
0x42c1da, independently of 0x459d48. A verified five-byte call hook now routes
this dispatch through GoalLeaderLossEntry. Only an active offline Annihilation
participant suppresses it. All preceding native cleanup still runs, including
clearing the dead commander's reference. Assassinate, campaign, legacy goals,
nonparticipants and network mode retain the original action path and ret-4
calling contract. GoalVictory remains responsible for Annihilation defeat
when no required units remain on the allied side.

Regression: SkirmishLeaderLossTests.cpp executes the original native cleanup
loop with a logged substitute for defeat dispatch. Before patching, leader
death reproduces immediate defeat; after patching all eight slots retain
cleanup without defeat in Annihilation. 26 checks pass. The fixture requires
the research image at work/shared-native-image.bin (not redistributed).
35 additional native goal/team/AI/save checks pass, including a surviving
local worker after leader death and all-unit defeat. Launcher self-test passes
with 78 distinct hooks. No full live-game walkthrough is claimed.
