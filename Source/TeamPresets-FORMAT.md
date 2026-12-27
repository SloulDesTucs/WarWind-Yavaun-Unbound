Team count presets
==================

Native setup adds combo 510 and label 511, Number of team, above Starting resources. Combo indices 0..3 map to None, 2, 3, 4. The enhanced menu uses qTeamCount at (246,244), resources move to y=262, player headings to y=282 and player rows to y=296+16*n. The optional mode timer moves below the players to y=426. The native menu keeps presets above resources on the left and moves the optional mode timer below the preview on the right. Existing menu controls and launch commands remain intact.

Eligibility requires at least four supported map slots, TeamsAvailable(window), and a mode without locked Last Stand/Convoy alliances. Two-player maps display the disabled None selector. Supported slot count comes from the map's nonzero player-type bytes at 0x6127c5 + slot*42, rather than current open/closed status. Closed supported slots are preselected too, so reopening them keeps their intended grouping. Closed slots are excluded from actual alliance masks by TeamSlotActive.

For N supported players and T teams, each team receives floor(N/T) consecutive players; the first N%T teams receive one extra. Players are visited in ascending slot number. Examples: 4/2 -> 1,1,2,2; 4/3 -> 1,1,2,3; 6/3 -> 1,1,2,2,3,3; 8/3 -> 1,1,1,2,2,2,3,3. None assigns No team to every slot. Applying a preset updates teamChoices and each individual team combo immediately. Manual individual CBN_SELCHANGE clears only the preset indicator and keeps the other assignments. Merely opening a team dropdown does not clear the indicator. Map changes reset presets with the existing team reset.

At Play, the existing TeamCommit writes alliance masks to 0x6127c7 + slot*42; native combat, sight and victory use those masks. No map file is rewritten and no save format changes. Custom setup query 0x8138 returns supported slot count when presets are eligible, otherwise zero; the dialog wrapper preserves its result through DWLP_MSGRESULT like the other custom queries.


Race and team preset menu
-------------------------
The desktop setup adds owner-drawn button 534 beside Race. The themed native
modal dialog uses radio choices and Apply/Cancel. It is disabled on maps with
fewer than four supported slots and in modes with locked alliances. None sets
supported races to Random and teams to No team. No change commits on Cancel.

The first option after None is Eaggra & Shama'Li vs. Obblinox & Tha'Roon.
Its complementary ordering is Shama'Li & Eaggra vs. Tha'Roon & Obblinox.
When the displayed order within either two-race side changes, the opposing
side changes order too. The same paired ordering is used in the related
2v2v2 and four-team presets.
Further presets offer Eaggra vs. Obblinox and Shama'Li vs. Tha'Roon (including
3v3 and 4v4), a six-player 2v2v2 matchup, and eight-player four faction teams.
Size-specific options remain visible but disabled when incompatible. Five-
and seven-player maps use the first side's extra supported slot for two-team
presets. Supported slots are ranked in ascending player order, including
closed supported slots. Unsupported slots, player identities and colours are
not changed. Manual race/team edits clear the preset indicator without
reapplying the preset. Map changes reset it. Native race state at 0x61a159 +
14*slot and race/team combo selections are updated together; existing Play
commit writes alliances. No map or save format is modified.

Team heading drops its colon. Existing team-count combo 510 moves next to it
in compact form; old label 511 is hidden. Resources and the player table move
up to reclaim its former row. The renderer's retired setup path is unchanged.

Validation: RacePresetTests.cpp covers distribution and eligibility; the UI
fixture in work/race-presets checks native state and dropdown synchronization,
sparse supported slots, disabled choices, a real modal Apply/return, and owner
input restoration. Full live-game testing is not claimed.

Play readiness refresh
----------------------
RacePresetApply and the offline TeamRefresh tail call native predicate
0x486a9c with the setup window in eax. It reads current map/player selections
and updates Play control 8. No force-enable bypass is used. Native code tests
reproduce the stale disabled state, then check readiness, Open-slot rejection,
no-map rejection and non-host restrictions. SetupReadinessTests.cpp requires
the private research image work/shared-native-image.bin. 8 checks pass; the
preset modal/UI fixture passes 87 checks. Full live-game testing is pending.
