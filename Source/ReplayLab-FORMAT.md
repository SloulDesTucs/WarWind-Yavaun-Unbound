# Replay Lab recording and diagnostics

New recordings: WWRPLAB2 magic, little-endian Int32 format 7 (native ABI 9). Readers retain
formats 2-6 for analysis; old files are not retroactively given new channels.
Four .NET UTF-8 strings: engine SHA256, launcher SHA256, starting-save path,
starting-save SHA256. Initial frame/hash/player/stop frame are UInt32, followed
by Boolean complete, Int32 event count, then count * 32 event bytes. SHA256
of preceding bytes closes the file. Atomic replacement protects recording files.
Formats 4-7 permit 1,048,576 events; formats 2/3 retain 65,536/262,144 limits.
The reader bounds total files to 40 MiB, validates timelines and identifiers.

Eight UInt32 per event: kind, frame, actor, action, target, tile, context, extra.
Append order is authoritative within a frozen simulation frame.
1 local supported input; 2 native/other or Yavaun Unbound-issued order.
  extra bit 0 = Yavaun Unbound automation; bit 1 = issued during tactical pause.
3 selected semantic world hash; 4 per-player economy/count observation.
5 starting marker: actor=hash, action=local player, context=mode:
  0 Annihilation, 1 Assassinate, 2 Last Stand, 3 Convoy, 4 unknown/offline scenario.
6 pause state: actor=paused, action=elapsed GetTickCount milliseconds.
7 entity observation: actor=id; action=1 | type<<8 | category<<16 | owner<<24,
  or zero for disappearance. target=current unit target, tile=x | y<<16,
  context=HP | task<<16, extra=observed identity generation.
8 native damage result: actor=attacker (zero if unknown/encoded), action=victim,
  target=HP before | HP after<<16, tile=victim position, context=attacker identity,
  extra=victim identity. Identities use type | category<<8 | owner<<16.
  Extra bit 31 marks an identity change during the call; exclude that event
  from damage/kill attribution because transformation/slot reuse is ambiguous.
9 per-player component hashes: actor=owner (0 includes neutral/wave entities),
  action=units, target=buildings, tile=vehicles, context=economy/diplomacy,
  extra=combined category-4/5/6 object hashes.
10 directed alliance/native player state: actor=player, action=alliance mask,
  target=control flags, tile=race, context=credits. Sampled each second and at
  observed order/damage boundaries for involved players.
11 native work queue: actor=unit, action=task, target=unit target/worksite candidate,
  tile=position, context=remaining ticks | original ticks<<16, extra=timer kind.
  Kind 11 research, 12 training, 13 body upgrade, 14 spell learning,
  15 shared recruitment check; other kinds remain labelled native work timers.
12 full entity observation boundaries: actor=1 begin / 2 end; action=begin hash
  or observed count. End extra=elapsed wall milliseconds for pause-wait totals.

Sampling: semantic hash/economy/component/alliance data each 16 simulation ticks;
changed entities and work timers each 64 ticks; complete active category-1/2/3
entity batches on load, each 480 ticks and acknowledged Stop. Paused heartbeat
logs state transitions and changed entities once per wall second. Orders and
native damage calls log at their own boundaries. No game-hook disk writes.
Generation detects observed type/category/owner/extension changes, not every
possible same-type same-slot lifetime that begins and ends between observations.

Native ABI 9 at shared slot 0x652034: 64-byte header, 1,048,576 events, 1024-byte
checkpoint path, 20,486 load-boundary DWORDs. Starting-save path offsets must
be derived from ABI/capacity: 3/65,536; 4/262,144; 5/1,048,576. The launcher and
companion both honor this layout; new recording requires ABI 9; playback additionally requires a matching build.
Modes remain 0 idle, 1 arm record, 2 record, 3 arm playback, 4 playback,
5 complete, 6 mismatch, 7 capacity, 8 unsupported/clock reversal, 9 Stop,
10 unexpected load, 11 unsupported command/no advancing playback observations.

Starting saves are copied beside recordings as <stem>-start.NSV (original
extension preserved). Original saves are not edited. The backup is hashed;
playback also checks engine/launcher hashes. Moving the recording and matching
backup together can relocate the checkpoint through its sibling filename.

Tactical pause: native game-thread heartbeat acknowledges Stop without advancing
simulation or toggling pause. A close request waits for acknowledgement; a
nonresponsive game thread produces an explicitly incomplete recovery recording,
not false completion. Copied event buffers refresh about once a second; atomic
partial files refresh about every five seconds and on interruptions. An exited
game still permits saving cached events even when writing its controls fails.
A crash can leave an unrecorded tail. Capacity warnings appear at 90%; overflow
stops rather than overwriting history. Playback retains paused command semantics
but skips waiting time. A state mismatch pauses playback for read-only inspection.

Reports: orders/ai/entities/pauses plus combat/alliances/work/snapshots/timeline
CSV files, readable -report.txt and -report.html. Analyze recording works without
a game attached, including old recordings and integrity-valid partial files.
Headless: Replay-Lab.exe --analyze <recording.wwrl>. Playback mismatch reports
compare exact-frame player unit/building/vehicle/economy/diplomacy/other-object
components and preserve raw things/units; load-state field diagnostics remain.

Interpretation: HP outcomes are not all scripted deaths or a universal kill feed.
Work timers and worksite associations are observations, not complete production
queues. Task zero, resource banking, a stalled target and proximity to an enemy
base generate investigation flags, not proofs of bad strategy. Native/other
orders are not all internal AI decisions. Alliances use captured native directed
masks with mutual-alliance interpretation. Diagnostics include hidden world data
only for offline review; no observation data informs AI policies. Network games
are excluded. Complete deterministic playback, all UI actions and full RNG
restoration remain unproven; matching observed hashes is not full determinism.

Sampling scheduler correction (27 October 2026): intervals are measured from
the last actual sample, initialized at recording load. The next advancing
callback at or beyond 16 ticks captures hashes/economy, 64 ticks captures
entity/work observations, and 480 ticks captures a full snapshot. Exact frame
remainders are not required. A missed callback cannot yield historical state;
large gaps produce one current snapshot, with the real frame number. Frozen
frames do not trigger repeated periodic samples; pause heartbeat/Stop remain
independent. Format and ABI remain unchanged.

AI-debug sidecar ABI 2: unchanged first 328 bytes, followed by eight records
of six uint32 values (candidate, flags/bounds rejection, level rejection, fog
rejection, detection rejection, accepted). The CSV appends those six columns.
ABI 1 remains readable and emits empty additional fields. This does not change
the .wwrl event format or native replay ABI. Counters describe the last helper
pass, not hidden information provided to the AI.

Extended diagnostics (format 5 / replay ABI 7)
- Record layouts remain eight uint32 words and existing control offsets remain unchanged.
- Kind 13: helper decision transition. actor=unit (0 for player-wide state), action=reason 0..10, target=entity, tile=packed XY, context=player, extra=reserved. Reasons: 1 local engagement, 2 allied defence, 3 assault, 4 regroup, 5 scout retreat, 6 explore, 7 no targets, 8 squad/frontline wait, 10 targets available. Not a native strategic-planner trace.
- Kind 14: production evaluation/dispatcher return. actor=player, action=1 evaluation or 2 dispatcher returned, target=request mask, tile=credits at that boundary, context=worker count, extra=combat count. Counts are evaluation-time observations; dispatch return is not acceptance/completion.
- Kind 15: target visibility result transition. actor=target entity, action=0 accepted/1 identity/2 level/3 ordinary visibility/4 detection, target=observer player, tile=packed XY, context=target owner, extra=full-reveal query result 0/1. Covers helper-evaluated candidates, not a complete vision map. Recent reveal-spell inputs only support correlation.
- Kind 16: worker-state transition. actor=worker, action=0 ended/1 idle candidate/2 gathering/3 delivery or cargo/4 queued path/5 training or spell learning/6 research/7 native construction-work timer/8 Guard-Patrol/9 transport-yield-hidden/10 recent injury/11 other task, target=current entity target, tile=packed XY, context=owner.
- Trace caches only suppress duplicate observer records; they do not drive AI, RNG, world visibility or orders. Recording remains opt-in. Playback skips these observation events.
- Reports distinguish observed native timers/type changes/first observations from request attribution. Missing timer observations cannot distinguish cancellation, interruption and completion; such outcomes remain unconfirmed.
- New channels require a new recording with the updated launcher and Replay Lab. Old files are not upgraded by inference.

ABI 7 launch provenance: shared launcher memory 0x652080 contains four ASCII bytes BID1 plus 64 uppercase ASCII SHA256 characters identifying the launcher which started that process. It is outside ReplayControl; existing control offsets remain unchanged.


Causal AI diagnostics (format 7 / native ABI 9, 29 October 2026)
- Kind 25 adds an observation-group ID, actual unpaused work-callback count,
  zero-based event ordinal, pause flag, family, subject and operation. Families
  1-4 cover gate, training approach, worker/resource and bank observations;
  5-6 link the immediately following canonical order or native production row.
- Kinds 26/27 record evaluated mod guard branches and the inputs actually
  computed by those branches. Unknown counts remain UINT32_MAX. A native
  eligibility return does not reveal every internal native rejection branch.
- Kind 28 records training approach coordinates, path-presence bits, native
  training timer and up to four nearby hired occupants. Explicit destinations
  from actions 129-132 are marked separately from raw native approach fields.
  Nearby occupants are not automatically path blockers. Action 98 is not a tile.
- Kinds 29/30 record raw worker state/cargo slots, explicit gather anchors,
  resource terrain presence, native harvest timers and already-evaluated
  recovery branches. Resource quantity and native path/entry failure codes
  remain unavailable. Terrain absence alone does not prove clan awareness.
- Kind 31 records callback-interval bank baselines and NET changes; these are
  neither individual transactions nor categorized income/spending.
- Work probes visit at most 24 changed actors per 16 actual work callbacks,
  round-robin. Load, full snapshot and Stop force current observations; they
  do not reconstruct intermediate history. Bank transitions are checked at
  each invocation. Existing unchanged observation states are deduplicated.
- New probes make no native path/resource queries, issue no orders and do not
  modify game-world arrays. Arbitrary path pointers are never dereferenced.
- Causal exports include typed CSVs, a text/HTML report and -ai-cases.json.
  Time-based candidates use recorded work callbacks, require repeated matched
  identities and reset on changed orders/tasks; missing data stays unknown.
  Observation groups are not unique attempts or exhaustive decision counts.
- Partial/orphan groups near capacity or in incomplete recordings are retained
  as incomplete evidence. Existing event-buffer capacity and control offsets
  are unchanged. Kind 21 remains reserved and invalid.
- Restart with the updated launcher and record a new match for these channels.
  Old recordings still open but cannot gain unrecorded facts retroactively.

See ReplayAiCausal-NOTES.txt for the exact schema, confidence limits and tests.

## Offline AI investigation derivatives (29 October 2026)

`-ai-investigation-brief.txt/.html/.json/.csv` combines the existing analysis
and causal observations for AI investigation. It is not a new recording format.
`-ai-cases.json` schema 2 and `-ai-case-index.csv` export every generated case,
while focused text remains bounded. Case IDs are recording-local; exact primary
event indices and group IDs specify membership. First/last ranges alone do not.
The validated input file SHA-256 and recorded build identities identify the
source; report-only metadata is not serialized into `.wwrl` recordings.
