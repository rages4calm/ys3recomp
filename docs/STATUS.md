# Consumer status - 5 December 2026

## Batch 130: 4:3 picture, steady smooth motion

Widescreen is removed. The game creates actors only inside its 256-px view, so the
sides showed scenery without its characters, and holding sprites past the edge cloned
Redmont's townsfolk (owner marks 11-15). YsRecomp dropped widescreen for the same
reason. The picture is the game's own 288 x 240 with the optional HD frame. Smooth
motion draws the playfield at the game's camera only where the rebuilt playfield
matches the guest frame (up to 64 px may differ). Redmont scrolls with the VDC fine
scroll (6, 4, 2, 0), and the background planes now follow it: the static sky and
half-speed houses no longer slide and snap back every 4 frames. A 75 Hz harness over
consecutive captured frames of the plain, Redmont, the bridge and the cave measured no
band moving against the walk and no jump over 3 px outside fades; the built game shows
the same in those four areas. 141,907 identities, zero added or lost.

## Batch 129: widescreen margins

Owner marks 7-10 fixed in the renderer: no smooth-mode sky jumps, exact west ends (no
fading left side or wall), mirrored screen-locked skies, sprite scenery kept past the
window edge, HD frame and status bar held through hit flashes. 141,907 identities, zero
added or lost, zero interpreted steps.

## 5 December - Steady widescreen motion and the HD frame in play (batch 128)

After batch 127 the owner reported the Redmont background and the opening walk with
Dogi bouncing, the bridge flickering while walking, and the mountain plain looking wrong
even when standing still, with every display setting off. Compared frame by frame
against the toolkit's original 288x240 picture, three causes were found, all in the
widescreen composer:

- **Back layers keyed to the wrong camera.** Near the end of a room the wide view stops
  but the game camera keeps going. The half-speed layers followed the game camera, so the
  sky and mountains jumped back 8 px every 4 frames while the view stood still. They now
  follow the camera the wide view actually shows.
- **A 4 px half-step in plain mode.** A layer offset meant for smooth motion was also
  used on odd tiles with smooth off. Every other frame then differed from the original,
  was replaced by the 4:3 middle, and alternated with the wide picture. On the opening
  Redmont walk, mismatched frames fell from 72 of 150 to 0.
- **Bridge railing pinned to the frame.** Sprites in the border columns were all treated
  as the gold frame posts. Only the 16 px palette-15 posts are pinned now; the bridge
  railing stays in the world.

The HD frame also never drew during play, only in the Esc menu: its check ran on the
picture after the 4x upscale, which never matches. The check now runs on the game's own
picture first.

Batch 128 (toolkit `7e59e51`, renderer only) keeps all 141,907 identities with zero added
and zero lost, runs the fresh opening with zero interpreted steps and accepts 441,441
native PCM frames. On its binary, frame-stepped against the original picture with smooth
off: the mountain plain matches on all 71 frames; walking through Redmont, every layer
moves 2 px per frame with the original once the view leaves the west-end stop; the HD
frame draws in play. Smooth motion at display rate is not covered by this check.

## 5 December - In-between frame fixes and full-screen picture (batch 126)

The owner's first play on a 75 Hz screen found two widescreen glitches that frame
stepping never shows, because both come from the in-between images drawn between game
frames:

- **Widescreen/4:3 flicker while scrolling.** The in-between renderer moved every
  non-Adol sprite with the world, including the two gold frame posts, which are fixed to
  the screen. Moved out of the border columns, they were drawn where the 4:3 frame has
  its posts. Posts now stay put. On the opening town walk, images with misplaced posts
  dropped from 210 to 0 (the remaining detector hits are the gold title logo).
- **One-frame jumps of sprite-built scenery.** The game reshuffles which sprite slot
  holds which piece of a stack (the bridge gate's pillars and railing), and slots were
  paired, not pieces. A piece that the next frame still has, unchanged and in the same
  place, now does not move. Offline, over all 169 bridge frame pairs at three phases, the
  old rules jump at exactly the three frames a reviewer found; the new rules jump at none.

The launcher now scales the picture to fill the screen at its own shape (`square`)
instead of whole multiples, which on a 1080p screen stopped at 1704x960 with borders on
every side.

Play selects batch 126 on toolkit [`7e59e51`](https://github.com/rages4calm/pcenginerecomp/commit/7e59e51)
with the same 141,907 identities as batch 125, zero added and zero lost; only the port
renderer changed. The fresh opening runs native with zero interpreted steps and paced
audio accepts 441,441 native PCM frames. On the batch-126 binary the opening town walk and
the five rooms worst affected in batch 125 (40, 66, 22, 18 and 14 bad images) show no
misplaced frame posts.

Fixed in batch 127: short of the east end of a room with a
half-speed back layer, the wider view needs back-layer columns the game never draws, and the
128-column layer wrapped to its start (Redmont's slanted west wall at the east end). Those
columns now repeat the layer's last stretch (the period that best matches its last 16
columns: 7 in Redmont, the wall posts), only outside the game's own 31 window columns. On
the saved Redmont east-end states the original-picture check is unchanged and only the
east-end extension pixels differ.
Batch 127 (toolkit `7e59e51`, renderer only) keeps all 141,907 identities with zero added
and zero lost, runs the fresh opening with zero interpreted steps and accepts 441,882 native
PCM frames. On its binary, warping to Redmont's east entrance and walking west shows the
wall and posts to the east end in the auto and 21:9 views, where batch 125 showed the
slanted west wall.

## 3 December - Owner playtest mode (batch 124)

Play selects batch 124 on toolkit [`587006d`](https://github.com/rages4calm/pcenginerecomp/commit/587006d)
(built from its identical tree, PR head `5b29296`). It has the same 141,898 identities
as batch 123, zero added and zero lost. The fresh opening runs native, repeat and
reference with zero interpreted steps, and paced audio accepts 441,882 native PCM
frames.

The toolkit's host gains a crash-safe interpreter residual log and a `mark` hotkey
([#197](https://github.com/rages4calm/pcenginerecomp/issues/197)). Ys III uses them in
an owner playtest mode that only a local `diagnostics/on.txt` file switches on. Keyboard
B writes a numbered save state, a screenshot and a log line with the area, entrance,
area file, HP and maximum HP; play never pauses. In a hidden check, two marks wrote
their files and lines, a mark restored through quick load, and the residual log was
published.

## 3 December - Ending and staff roll run fully native (batch 123)

Play selects batch 123 on toolkit [`ae2e4aa`](https://github.com/rages4calm/pcenginerecomp/commit/ae2e4aa),
with **141,898** native identities: all of batch 121 plus 2,511, zero lost. The fresh
opening runs native, repeat and reference with zero interpreted steps, paced audio
accepts 441,882 native PCM frames, and the in-game options menu check passes.

**The ending used to stop the game.** The ending and staff-roll program modules call
two System Card display services that card-data builds did not replace. Reaching
them halted with a bus fault. The toolkit added both
([#195](https://github.com/rages4calm/pcenginerecomp/issues/195),
[#196](https://github.com/rages4calm/pcenginerecomp/pull/196)), each verified against
the real System Card.

**How the ending was run.** The game booted normally, hidden and muted. At the
resident loader's first "load module" call, one compare-and-set write changed only the
requested module number. The game's own loader then read the ending module from the
disc. It ran for about 16,200 frames and handed off to the staff roll by itself.
No flag, code or other memory was written. The extended code capture from that run
(2,508 interpreted module identities) is the new history input. On batch 123 the same
run is **153,407,176 native and zero interpreted steps** over 60,000 frames.

The staff roll ends on a held final screen. The six room-code blocks that no story
flag reached have no reference anywhere on the disc. They are most likely unused
handlers, though computed addresses cannot be ruled out completely.

## 3 December - Latest toolkit (batch 121)

Play selects batch 121 on toolkit main [`68999b1`](https://github.com/rages4calm/pcenginerecomp/commit/68999b1d18fe1ee45dd5267be48b20bce40c17b8),
with **139,387** native identities: all 139,290 of batch 120 plus 97, zero lost. The
toolkit's opt-in VDC-store continuation ([#187](https://github.com/rages4calm/pcenginerecomp/pull/187))
extends the two never-run program modules. Because the toolkit changed, the fresh
opening ran native, repeat and reference: 452,771,480 native and zero interpreted. Paced
audio accepts 441,882 native PCM frames.

The gameplay module's exit to the next program module was located, but nothing in the
code files references it directly, so the handoff into the never-run modules is still
unconfirmed.

## 3 December - Ending and credits programs declared (batch 120)

Play selects batch 120 on toolkit [`8581805`](https://github.com/rages4calm/pcenginerecomp/commit/85818053d8f2e2789841c0159c75366009e2eece),
with **139,290** native identities: all 137,640 of batch 119 plus 1,650 new, zero lost.
The fresh opening runs fully native (452,771,480 native, zero interpreted), and paced
audio accepts 441,441 native PCM frames.

**Where the remaining code lives.** Offline analysis of every CD read in the native
code shows that all CPU code comes from the game's fixed 77-slot file table. The rest
of the data track is streamed voice played straight into ADPCM memory. Two of the six
program modules had never been loaded in any recorded run. They hand off to each
other and then to the title screen, which fits the ending and the staff roll; this is
not yet confirmed by play.

**How they were declared.** The program modules start their code from a shared
scene-script interpreter. Its command format was decoded from the disc bytes. An
exact walk of each module's scripts gives the native routines the scripts call or
start as tasks. The toolkit's CD-load traversal then derives code from those entries,
with its new System Card return contract and state join
([#185](https://github.com/rages4calm/pcenginerecomp/issues/185),
[#186](https://github.com/rages4calm/pcenginerecomp/pull/186)). On the two modules
that already ran, this recovers 24% and 38% of their executed code with no misaligned
decoding. The two never-run modules gain 795 and 91 declared instructions.

**Story flags.** The game's 256 story flags and their test/set/clear routines were
found in the disc code. 292 of the 298 flag checks in room code already have native
code on both branch sides. A muted 39-room sweep with the checked flags set, each value
taken from the game's own test, ran 1,587,634,668 native and zero interpreted steps.
It did not reach the six remaining event-only handlers.

Not yet covered: most of the two never-run modules, the six event-only handlers, and
whole-game play. The toolkit's opt-in VDC-store continuation
([#187](https://github.com/rages4calm/pcenginerecomp/pull/187)) adds more of both
modules in the next batch.

## 1 December - In-game options menu (batch 116)

Play selects batch 116 on toolkit [`47e180f`](https://github.com/rages4calm/pcenginerecomp/commit/47e180f5b06d90260e8c473c5ac0ef2a77eba37e),
which adds the toolkit's in-game menu
([#172](https://github.com/rages4calm/pcenginerecomp/issues/172)). All 137,640
identities survive (zero added, zero lost). The fresh opening runs fully native,
and paced audio accepts 441,882 native PCM frames.

Opening the menu (Esc, or Back+Start on a controller) pauses the game; Ys III draws
it in the HD frame's art.

The menu was driven through the development hotkey command in a 2,048-pixel
forest room:
- The game stays on the same frame while the menu is open and runs again after it
  closes.
- Switching the HD frame off applies at once and is saved.
- An EXP boost change is saved for the next launch.
- Widescreen changes live between 16:9 and 4:3.

An 18-room sweep publishes 996 of 996 widescreen frames. At 74.97 Hz with nothing
else running, the game holds 59.8–59.9 fps with 68.3 presents per second and no
missed refreshes, the same as batch 115.

## 1 December - Widescreen, HD frame and smooth motion (batch 115)

Play selects batch 115 on toolkit [`3fca49d`](https://github.com/rages4calm/pcenginerecomp/commit/3fca49deb56f3f6078e8c1467497e84d37f4b52a).
All 137,640 identities of the previous batch survive (zero added, zero lost). The
fresh opening runs fully native, with zero interpreted steps, and paced audio
accepts 441,882 native PCM frames.

The port renderer now provides, each as a launcher option:

- **Widescreen:** a 16:9 world view drawn from the game's own room data, with
  the original view still available.
- **HD frame and status bar:** a 4x mitred frame. The PLAYER/ENEMY bars, EXP,
  ring power and gold are read from the game's own tiles and redrawn only on an
  exact tile and palette match.
- **Smooth scrolling:** the world is drawn at the game's own camera position
  instead of in 8-pixel steps.
- **In-between frames:** on displays faster than 60 Hz, in-between frames down to
  a quarter pixel, with each parallax layer shifted at its own rate. Frame pairs
  where nothing moved show the game's own frame without extra work.
- **EXP and gold boosts:** 2x to 16x through the title adapter, plus hotkeys for
  quick save, quick load, screenshot and fast forward.

Measured at 74.97 Hz with HD on, with nothing else running, in a 2,048-pixel
scrolling forest room:

- The game holds 59.8 fps with about 68 presents per second and no freezes, the
  same as batch 114.
- An ice room holds 59.9 fps.

An 18-room sweep publishes 996 of 996 widescreen frames with zero fallbacks.
Display-pacing fixes found here were made upstream:
[#162](https://github.com/rages4calm/pcenginerecomp/issues/162) and
[#165](https://github.com/rages4calm/pcenginerecomp/issues/165).

## 30 November - Numbers-only disc map replaces most capture history (batch 77)

Play selects batch 77 on toolkit [`8c31797`](https://github.com/rages4calm/pcenginerecomp/commit/8c317971e5957f256817c0e79e31144056712dc3)
(ABI29, 155 files). All 137,626 identities of batch 76 survive. 105,271 are declared
from a `pce-cd-load-map-1` of the original disc (103 groups: the 20 area-code files
with the resident program, plus five program files that load at `$100800`). The
other 32,355 remain observation history, now composed from 239 captures (was 576):
14,653 self-modified operand variants at 245 sites, 17,483 System Card ROM, 117
work-RAM and 102 opcode-changed identities.

The build ran through the new resumable pipeline. Prepare took 144 s (formerly about
45 min) and the compile 602 s. The fresh 22,570-frame opening passes native, repeat
and reference with zero interpreted and zero guards. Paced audio accepts at least
441,637 native PCM frames. The 136-selector seeded sweep on 9 parallel guests runs
6,236,141,094 native / zero interpreted / zero guard misses. A launch verifies in
32 s the first time and 2 s after that.

The toolkit's System Card routine replacement (milestone 1, eight routines) was
verified on Ys III: 66,902 calls, zero mismatches; replace mode reaches
byte-identical WRAM and frames, while the guest PCM hash still differs. Upstream:
[#99](https://github.com/rages4calm/pcenginerecomp/issues/99) operand-live sites.

## 29 November - Four new sweep profiles closed; low-HP sweep fully native

Play selects the **137,626-identity** batch-76 build on toolkit
[`c85dd03`](https://github.com/rages4calm/pcenginerecomp/commit/c85dd03cd85d3aee86611db7e459914d1202ccd7)
(ABI29, 153 files): 95,648 observed plus 41,994 declared-only identities; all
135,097 previous identities survive. 16 toolkit-derived roots use opcodes the
emitter does not support.

**Inputs.** Hidden sweeps on the previous build with four new profiles
(escape-right, left-combat, right-combat, low HP; 544 cases) found 549 fallback
identities carrying 8,554,843 interpreted retirements, mostly on the low-HP
damage/death path. 105 genuine captures carry them into history; all 549 are
emitted. The toolkit's RAM/CD traversal with execution evidence
([#80](https://github.com/rages4calm/pcenginerecomp/issues/80)), the bank-call
thunk contract and 7 jump-table contracts
([#81](https://github.com/rages4calm/pcenginerecomp/issues/81)) declared 2,275
identities. Only executed targets and banks are followed.

**Baseline and checks.** The fresh 22,570-frame opening passes native, repeat
and reference (652,222,842 native / zero interpreted / zero guards; byte-identical
native/repeat checkpoints). Paced 600-frame audio accepts at least 441,728
native PCM frames with no unexpected active loss. Two 136-selector sweeps
(seeded and low HP, 272 cases) run **11,258,876,182 native / zero interpreted /
zero guard misses**, with 86 deaths by design. 407 declared roots executed.

Not yet covered: later story states and bosses, cutscenes, the ending and disc
files outside the 20 area-code files. A BIOS-free boot (System Card routine
replacement, [#89](https://github.com/rages4calm/pcenginerecomp/issues/89)) is
requested upstream for the launcher phase.

## 29 November - Room sweep fully native on toolkit f05edae

Play selects the **135,097-identity** batch-75 build on toolkit
[`f05edae`](https://github.com/rages4calm/pcenginerecomp/commit/f05edae65043b7f6eaeae05ea654788aa6d92d0f)
(ABI29, 150 files): 94,857 observed plus 40,265 declared-only identities. All
127,164 identities of the previous build survive. 25 toolkit-derived roots use
opcodes the emitter does not support and are reported as unsupported.

**Inputs.** Three hidden discovery sweeps on the previous build (seeded,
escape-left, attack; 408 cases) found 165 fallback identities. 62 genuine
captures carry them into history; all 165 are now emitted. The toolkit's own
RAM/CD traversal with the new consumer-declared bank-call thunk contract
([#75](https://github.com/rages4calm/pcenginerecomp/issues/75)) declared 7,794
identities, and the executed-evidence closure 119 more. Feedback preparation was
composed directly because of [#78](https://github.com/rages4calm/pcenginerecomp/issues/78),
since fixed upstream.

**Baseline.** The fresh 22,570-frame opening passes native, repeat and reference:
652,222,842 native / zero interpreted / zero guards, with byte-identical
native/repeat checkpoints. Paced 600-frame audio accepts at least 441,441 native
PCM frames with no unexpected active loss.

**Sweep.** The 136-selector seeded sweep runs **6,236,141,094 native / zero
interpreted / zero guard misses** (24 deaths by design). The same sweep on the
previous build had 3,233,937 interpreted retirements. 167 of 40,520 declared
roots were witnessed. Sweep cases are discovery evidence, not native qualification.

Not yet covered: later story states and bosses, input patterns not swept here,
and disc files outside the 20 area-code files. Upstream evidence-proven returns
and jump tables (#80, #81) are measured and queued for the next batch.

## 29 November - Static closure adds 32,597 native instructions on the latest toolkit

Play selects the **127,164-identity** B074 build on toolkit
[`4dda374`](https://github.com/rages4calm/pcenginerecomp/commit/4dda374477a1b4a10fe8adb42d3c895c68ddbb99)
(ABI29, 146 files). The catalogue is 94,438 observed plus 32,726 declared-only
identities. All 94,567 B073 identities survive; none is lost.

**Method.** `scripts/ys3_static_closure.py` walks outward from every emitted
identity through authenticated disc bytes: both sides of conditional branches,
direct jumps and calls, call continuations only where an executed continuation
proves the callee returns, and the title's bank-call thunks only under banks
observed in executed code. Paths that reach only `BRK`, unsupported opcodes or
unloaded bytes are pruned. The 32,597 new candidates plus the 129 prior
declared-only entries are declared as single-instruction offline CD-load roots in
59 groups. The toolkit re-derives and verifies every byte from the original
disc. No guest ran to find them, and no old route was re-proven.

**Baseline.** A fresh 22,570-frame opening from reset runs native, repeat and
reference: **652,222,842 native / zero interpreted / zero guards**, equal to
reference, with byte-identical native/repeat checkpoints. The 600-frame paced
audio check accepts at least 441,881 native PCM frames with no unexpected active
loss. No cross-SDK checkpoint was imported.

**Sweep.** A hidden, muted 136-selector native room sweep ran 6,232,907,157
native instructions. It executed only **166** of the new static candidates
(4,745 retirements in 8 areas); the other candidates are compiled and guarded but
not yet witnessed. It also exposed **88** byte-variant identities outside the
catalogue, giving 3,233,937 interpreted retirements, 3,220,428 of them from two
identities in one area-28 loop. These are the next batch's inputs. Sweep cases are
discovery evidence, not native qualification.

Upstream: [#73](https://github.com/rages4calm/pcenginerecomp/issues/73) (analysis
graph over 64 MiB; a digest record fix was measured on this title) and
[#75](https://github.com/rages4calm/pcenginerecomp/issues/75) (bank-call thunk
effect contract). Story remains the living Tigre Mine boss opening. Campaign,
listening and hardware parity remain unqualified.

## 28 November - Fast room variants close 979 more native gaps

This milestone selects **94,567-identity** build on frozen ABI29
[SDK31a6968](https://github.com/rages4calm/pcenginerecomp/commit/31a69682345face7495862c90ce9387833027231).
Fast bounded room/input variants found 979 original fallback identities.
The 64 selected native/repeat/reference windows now pass TCP,
whole source/state/digital-PCM and hidden process-muted paced-audio checks.
All 93,588 prior identities survive; 979 new full-source keys execute natively.
31 windows replay full original routes and
33 use authenticated original-frontier prefixes. Every original
fallback key/count is promoted; omitted old-native tails are not claimed.
Fresh witnesses cover 67,942 identities; 26,625 compiled identities
remain unexercised in this milestone. Unvisited flags and combat phases may expose gaps.

The newer tested [toolkit4dda374](https://github.com/rages4calm/pcenginerecomp/commit/4dda374477a1b4a10fe8adb42d3c895c68ddbb99)
was reviewed separately and used for offline deterministic input authoring.
Its changed runtime endpoint is not adopted in this frozen producer. No old
checkpoint was rebound. Historical story remains the living Tigre Mine boss
opening. Whole-game completion, listening and hardware parity remain unqualified.

Fresh primary work: **3,274,591,899 native / zero interpreted / zero guards**, equal to reference. Native/repeat whole checkpoint bytes match. Source keys retain PC, all eight MPRs and original bytes.

The catalogue contains **94,567 emitted / 94,438 observed / 2,619 declared** identities.
History3 preserves all 345 inherited originals/stages plus 64 new captures (409 total).
The 176 older-package discovery windows remain separate from fresh qualification.
A new 22,570-frame authentic-reset opening creates owning checkpoints. The selected
low-HP area 32 regression starts at 1 HP and verifies actual damage/death with its tail;
living-only HP refills in other variants do not prevent instant hazards or resurrect Adol.
Prefixes omit 20,110 original exercise frames per role.
Those old native-only tails were not replayed; no wall-time speedup is inferred.

Separate 600-frame paced native/reference audio checks remain hidden and PID-muted.
Fresh accepted nonzero lower bounds are 441,881 native /
441,564 reference PCM frames, with exact queue accounting
and no unexpected active loss. Listening and hardware parity remain unqualified.

| Variant | Area / entrance | Input, HP mode and cohort | Fresh native instructions |
| --- | --- | --- | ---: |
| 0: low hp | 1 / 0 | offline:random_no_menu; low; random_no_menu | 4,201,322 |
| 1: escape right | 69 / 0 | escape-right; sustain; — | 62,416,638 |
| 2: escape right | 43 / 0 | escape-right; sustain; — | 61,336,204 |
| 3: escape right | 10 / 0 | escape-right; sustain; — | 60,210,625 |
| 4: escape right | 41 / 0 | escape-right; sustain; — | 58,658,812 |
| 5: escape right | 79 / 0 | escape-right; sustain; — | 54,818,132 |
| 6: escape right | 50 / 0 | escape-right; sustain; — | 44,538,490 |
| 7: cohort | 32 / 0 | offline:random_no_menu; sustain; random_no_menu | 31,504,519 |
| 8: escape right | 110 / 0 | escape-right; sustain; — | 13,407,407 |
| 9: escape right | 25 / 0 | escape-right; sustain; — | 10,014,355 |
| 10: escape right | 15 / 0 | escape-right; sustain; — | 65,014,137 |
| 11: escape right | 121 / 0 | escape-right; sustain; — | 61,428,916 |
| 12: escape right | 46 / 0 | escape-right; sustain; — | 60,281,475 |
| 13: escape right | 71 / 0 | escape-right; sustain; — | 59,212,252 |
| 14: escape right | 37 / 0 | escape-right; sustain; — | 55,201,085 |
| 15: escape right | 130 / 0 | escape-right; sustain; — | 54,622,915 |
| 16: escape right | 73 / 0 | escape-right; sustain; — | 31,972,021 |
| 17: escape right | 92 / 0 | escape-right; sustain; — | 20,185,912 |
| 18: cohort | 87 / 0 | offline:random_no_menu; sustain; random_no_menu | 15,553,306 |
| 19: escape right | 104 / 0 | escape-right; sustain; — | 12,017,573 |
| 20: escape right | 36 / 0 | escape-right; sustain; — | 6,131,142 |
| 21: escape right | 129 / 0 | escape-right; sustain; — | 63,110,191 |
| 22: escape right | 30 / 0 | escape-right; sustain; — | 61,510,427 |
| 23: escape right | 32 / 0 | escape-right; sustain; — | 60,673,204 |
| 24: escape right | 47 / 0 | escape-right; sustain; — | 59,981,773 |
| 25: escape right | 21 / 0 | escape-right; sustain; — | 57,191,424 |
| 26: escape right | 51 / 0 | escape-right; sustain; — | 52,588,484 |
| 27: escape right | 2 / 0 | escape-right; sustain; — | 36,382,017 |
| 28: escape right | 96 / 0 | escape-right; sustain; — | 16,644,244 |
| 29: escape right | 91 / 0 | escape-right; sustain; — | 14,646,858 |
| 30: escape right | 97 / 1 | escape-right; sustain; — | 13,165,686 |
| 31: escape right | 82 / 0 | escape-right; sustain; — | 62,761,119 |
| 32: escape right | 67 / 0 | escape-right; sustain; — | 61,681,330 |
| 33: escape right | 42 / 0 | escape-right; sustain; — | 61,027,144 |
| 34: escape right | 133 / 0 | escape-right; sustain; — | 59,758,089 |
| 35: escape right | 1 / 0 | escape-right; sustain; — | 58,174,312 |
| 36: escape right | 81 / 0 | escape-right; sustain; — | 47,119,340 |
| 37: escape right | 61 / 0 | escape-right; sustain; — | 36,497,965 |
| 38: escape right | 108 / 0 | escape-right; sustain; — | 23,195,030 |
| 39: escape right | 88 / 1 | escape-right; sustain; — | 14,025,734 |
| 40: escape right | 122 / 0 | escape-right; sustain; — | 10,113,775 |
| 41: escape right | 99 / 0 | escape-right; sustain; — | 9,531,185 |
| 42: escape right | 39 / 0 | escape-right; sustain; — | 62,705,866 |
| 43: escape right | 18 / 0 | escape-right; sustain; — | 62,281,443 |
| 44: escape right | 106 / 0 | escape-right; sustain; — | 60,491,826 |
| 45: escape right | 88 / 0 | escape-right; sustain; — | 59,610,196 |
| 46: escape right | 83 / 0 | escape-right; sustain; — | 58,443,059 |
| 47: escape right | 45 / 0 | escape-right; sustain; — | 44,576,760 |
| 48: escape right | 56 / 0 | escape-right; sustain; — | 41,831,147 |
| 49: escape right | 49 / 0 | escape-right; sustain; — | 18,531,496 |
| 50: escape right | 94 / 0 | escape-right; sustain; — | 14,556,886 |
| 51: low hp | 32 / 0 | offline:random_no_menu; low; random_no_menu | 12,490,348 |
| 52: escape right | 13 / 0 | escape-right; sustain; — | 5,746,566 |
| 53: escape right | 132 / 0 | escape-right; sustain; — | 62,524,736 |
| 54: escape right | 128 / 1 | escape-right; sustain; — | 62,390,824 |
| 55: escape right | 76 / 0 | escape-right; sustain; — | 60,660,666 |
| 56: escape right | 60 / 0 | escape-right; sustain; — | 59,287,036 |
| 57: escape right | 74 / 0 | escape-right; sustain; — | 58,465,525 |
| 58: escape right | 14 / 0 | escape-right; sustain; — | 52,457,413 |
| 59: cohort | 41 / 0 | offline:recorded_segments; sustain; recorded_segments | 31,671,828 |
| 60: escape right | 120 / 0 | escape-right; sustain; — | 22,272,206 |
| 61: escape right | 102 / 0 | escape-right; sustain; — | 14,205,754 |
| 62: escape right | 127 / 0 | escape-right; sustain; — | 11,148,763 |
| 63: escape right | 55 / 0 | escape-right; sustain; — | 7,457,595 |

## 28 November - Broad transition sweep closes 5,435 more gaps

Play retains tested SDK31a6968, ABI29, production SHA256 `f4da9deb88950384df409057a036ef73c6dad5a1dd21c3b3aa4fdfbc26a3e283`,
144 source files. The expanded catalogue preserves all 88,153 prior full-source
identities and adds **5,435 genuine original keys**, all freshly native:
**93,588 emitted / 93,458 observed / 2,619 declared**.
History3 retains all 273 inherited raw captures and chronological selection
stages; 72 new originals produce 345 inputs, without pruning or rewriting.

Cheap fresh-process discovery covers **136 starting selectors**, using immediate
leftward jump/combat input and at most four observed natural area changes.
Living-only HP assists do not prevent instant hazards or resurrect Adol.
Those older-package windows retire **7,259,302,188 native /
2,846,432 interpreted instructions**, with 2,846,432 guards.
Their counts remain discovery evidence; they are not fresh work in the new
qualification and do not establish every flag, encounter or boss phase.

The selected 72 original phase recipes close 5,435 fallback identities
and exactly promote 2,667,631 interpreted retirements.
36 windows replay their full original routes; 36 stop at authenticated
original boundaries after the final fallback. Every original fallback
key/count is promoted exactly. The omitted native-only tails are not
replayed or claimed. This omits 20,000 original exercise frames per role; no
host wall-time speedup is inferred.
A fresh
22,570-frame opening and its own loader checkpoint replace any need to rebind
older-package state. Native/repeat/reference windows pass:

| Starting selector | Fresh native instructions | Interpreted / guards |
| --- | ---: | ---: |
| 0 | 24,943,713 | 0 / 0 |
| 8 | 50,124,924 | 0 / 0 |
| 15 | 65,009,571 | 0 / 0 |
| 16 | 52,106,038 | 0 / 0 |
| 17 | 55,804,432 | 0 / 0 |
| 25 | 57,456,774 | 0 / 0 |
| 31 | 38,019,581 | 0 / 0 |
| 32 | 60,457,314 | 0 / 0 |
| 36 | 35,539,090 | 0 / 0 |
| 40 | 18,534,628 | 0 / 0 |
| 42 | 61,353,117 | 0 / 0 |
| 43 | 60,268,273 | 0 / 0 |
| 44 | 35,028,735 | 0 / 0 |
| 45 | 60,500,172 | 0 / 0 |
| 46 | 63,334,371 | 0 / 0 |
| 48 | 60,494,870 | 0 / 0 |
| 49 | 44,974,298 | 0 / 0 |
| 51 | 33,481,913 | 0 / 0 |
| 52 | 53,552,919 | 0 / 0 |
| 54 | 24,605,698 | 0 / 0 |
| 61 | 61,685,977 | 0 / 0 |
| 62 | 45,807,915 | 0 / 0 |
| 63 | 49,780,188 | 0 / 0 |
| 64 | 43,464,318 | 0 / 0 |
| 67 | 54,090,217 | 0 / 0 |
| 70 | 60,820,327 | 0 / 0 |
| 72 | 46,829,191 | 0 / 0 |
| 73 | 59,845,897 | 0 / 0 |
| 74 | 62,906,922 | 0 / 0 |
| 75 | 62,654,316 | 0 / 0 |
| 76 | 60,685,242 | 0 / 0 |
| 78 | 61,208,405 | 0 / 0 |
| 79 | 61,582,526 | 0 / 0 |
| 80 | 7,322,914 | 0 / 0 |
| 81 | 62,068,108 | 0 / 0 |
| 82 | 62,967,079 | 0 / 0 |
| 83 | 58,440,172 | 0 / 0 |
| 84 | 59,747,742 | 0 / 0 |
| 85 | 5,258,521 | 0 / 0 |
| 89 | 15,247,302 | 0 / 0 |
| 90 | 14,592,891 | 0 / 0 |
| 92 | 15,620,132 | 0 / 0 |
| 93 | 15,158,724 | 0 / 0 |
| 95 | 30,807,216 | 0 / 0 |
| 96 | 14,366,606 | 0 / 0 |
| 99 | 61,232,926 | 0 / 0 |
| 100 | 48,997,450 | 0 / 0 |
| 101 | 18,113,269 | 0 / 0 |
| 102 | 38,483,807 | 0 / 0 |
| 103 | 6,020,639 | 0 / 0 |
| 104 | 39,170,802 | 0 / 0 |
| 105 | 7,217,316 | 0 / 0 |
| 107 | 28,042,351 | 0 / 0 |
| 109 | 14,595,887 | 0 / 0 |
| 111 | 16,772,049 | 0 / 0 |
| 112 | 60,566,840 | 0 / 0 |
| 113 | 21,524,105 | 0 / 0 |
| 114 | 60,705,740 | 0 / 0 |
| 117 | 62,377,889 | 0 / 0 |
| 118 | 62,726,379 | 0 / 0 |
| 119 | 29,379,199 | 0 / 0 |
| 121 | 55,747,339 | 0 / 0 |
| 123 | 59,932,013 | 0 / 0 |
| 124 | 59,618,250 | 0 / 0 |
| 127 | 14,123,265 | 0 / 0 |
| 128 | 10,561,352 | 0 / 0 |
| 129 | 32,164,404 | 0 / 0 |
| 130 | 62,545,460 | 0 / 0 |
| 131 | 60,267,248 | 0 / 0 |
| 132 | 42,031,461 | 0 / 0 |
| 133 | 59,757,398 | 0 / 0 |
| 134 | 67,808,684 | 0 / 0 |

Primary cold, loader, phases and separate paced audio total **3,817,310,192 native /
zero interpreted / zero guards**, equal to reference source counts, RAM/RGB,
digital PCM and whole CORE/HOST under only the four-tier-counter projection.
Native/repeat checkpoint bytes match. Fresh witnesses total 71,748; 21,840
compiled identities remain unexercised in this milestone, not 21,840 known gaps.

Hidden PID-muted paced audio runs 600 frames per role. Fresh nonzero accepted
lower bounds are 441,881 native /
441,523 reference; generated frames are
442,268/442,268. Planned pause tails are
355/713; queue equations hold with no
unexpected active loss. Listening and hardware equivalence remain unqualified.

Latest tested [`ea11f01`](https://github.com/rages4calm/pcenginerecomp/commit/ea11f01c44d7c70661eb1f86f9b0e966ee91372c)
was reviewed as an analysis-only update: 57 affected checks pass and
1 optional probe check is skipped. Its startup-stack option is for HuCard
boot sources, not the CD overlay loader. Runtime SDK31 remains selected; no
new retail or atlas execution proof is inferred from that review.
Story progress remains the historical living Tigre Mine boss opening. Whole-game,
full-matrix, boss-defeat and campaign-completion claims remain unproven.

## 28 November - Low-HP and room-transition sweeps close 311 new gaps

Play selects ABI29 [`31a6968`](https://github.com/rages4calm/pcenginerecomp/commit/31a69682345face7495862c90ce9387833027231),
production SHA256 `f4da9deb88950384df409057a036ef73c6dad5a1dd21c3b3aa4fdfbc26a3e283`, 144 source files.
The new package preserves all 87,842 prior full-source identities and adds
**311 genuine original keys**, all freshly executed natively:
**88,153 emitted / 88,023 observed / 2,619 declared**.
History version 3 preserves all 268 prior raw originals and selection stages;
five new originals produce 273 admitted inputs without pruning or rewriting.

Twenty-four cheap discovery windows vary low HP, seeded input and multi-room
transitions. They retire **670,713,601 native / 40,039 interpreted instructions**,
with 40,039 guards. Those discovery counters belong to the older package and
are not fresh work in the new qualification. They expose 311 missing identities;
7,353 additional already-compiled identities receive new cheap execution
witnesses, a separate coverage measurement rather than new native code.
The historical-plus-discovery native witness union is 55,725; it is not the
fresh witness count of the new binary.

One new authentic-reset 22,570-frame literal-control opening creates owning
checkpoints. Five retained assisted recipes pass native/repeat/reference:
low-HP selector 102 and transitions 43→48, 84→85, 115→117 and 124→125.

| Starting selector | Fresh native instructions | Interpreted / guards |
| --- | ---: | ---: |
| 43 | 61,453,633 | 0 / 0 |
| 84 | 59,514,357 | 0 / 0 |
| 102 | 10,771,889 | 0 / 0 |
| 115 | 62,148,429 | 0 / 0 |
| 124 | 62,292,635 | 0 / 0 |

All 311 additions have original interpreted witnesses and fresh native execution
at exact PC/all-eight-MPR/physical/byte keys. Exact original source retirement
maps are preserved. This milestone witnesses 45,660 identities; 42,493 emitted
identities remain unexercised here.

Cold, loader, rooms and separate paced audio total **924,458,334 native / zero
interpreted / zero guards**, matching independent reference source maps, RAM/RGB,
digital PCM and complete CORE/HOST with only four tier counters projected.
Native/repeat checkpoint bytes match. No older-SDK checkpoint is imported.

Hidden PID-muted paced SDL checks cover 600 frames per role. Fresh nonzero
accepted lower bounds are 441,440 native /
441,564 reference; generated PCM frames are
442,268/442,268. Planned pause tails are
796/672; no unexpected active loss is observed.
Listening and hardware parity remain unqualified.

Latest coverage composition/viewer APIs retain both genuine original layers,
9,369 full contexts, 8,531 byte-mapped and 838 unmapped contexts, with an exact
embedded-JSON roundtrip. This is advisory feature use, not native qualification.
The story endpoint remains the living Tigre Mine boss opening. No whole-game,
full-matrix, boss-defeat or campaign-completion claim is made.

## 28 November - History-version-3 migration closes the retained twelve gaps

Play selects ABI29 [`9b8c311`](https://github.com/rages4calm/pcenginerecomp/commit/9b8c311eda8c539c2d37706fdd1d934aaf2b445f),
production SHA256 `2d194ccfd27e23d61e24ac7c8843283c7c66522cfb80a8c5f21fb775bc0004d1`, 142 source files.
The new package preserves all 87,830 previously compiled full-source identities
and adds **12 genuine original keys**, all freshly executed natively:
**87,842 emitted / 87,712 observed / 2,619 declared**.

Retained captures close the 12 remaining candidates from the earlier 828-key
sweep. The prior 816-key qualification remains bound to its original package.
History version 3 preserves all 256 inherited raw captures and selection
stages; 12 new originals produce 268 admitted inputs. No provenance is
pruned and no original capture bytes are rewritten.

One new authentic-reset 22,570-frame baseline uses retained literal controls
without memory assists or older-SDK checkpoints. Its own loader checkpoint
supports these independently checked bounded windows:

| Selector | Fresh native instructions | Interpreted / guards |
| --- | ---: | ---: |
| 0 | 17,144,747 | 0 / 0 |
| 8 | 6,288,781 | 0 / 0 |
| 12 | 19,976,210 | 0 / 0 |
| 21 | 11,449,160 | 0 / 0 |
| 50 | 19,429,001 | 0 / 0 |
| 60 | 43,976,325 | 0 / 0 |
| 68 | 12,488,722 | 0 / 0 |
| 69 | 24,203,918 | 0 / 0 |
| 83 | 23,820,556 | 0 / 0 |
| 88 | 13,208,562 | 0 / 0 |
| 119 | 22,796,181 | 0 / 0 |
| 134 | 30,087,794 | 0 / 0 |

All twelve added identities have original interpreted witnesses and fresh
native execution at exact full PC/all-MPR/physical/byte keys. Exact original
fallback retirement counts are promoted. This milestone freshly witnesses
48,372 identities; 39,470 emitted identities remain unexercised here.

Cold, loader, rooms and separate audio primary windows total **913,147,891 native /
zero interpreted / zero guards**, matching independent reference instruction
counts, complete source maps, RAM/RGB, digital PCM and whole CORE/HOST with only
four tier counters projected. Native/repeat checkpoint bytes match.

Hidden PID-muted paced SDL checks cover 600 frames per role. Fresh nonzero
accepted lower bounds are 441,854 native and
441,441 reference; generated PCM frames are
442,282/442,282. Planned pause tails are
396/809; no unexpected active loss is observed.
Listening and hardware parity remain unqualified.

Coverage-atlas JSON/PNG roundtrip and dark-viewer generation are separately
verified advisory tooling. Unmapped full identities remain unmapped; advice,
viewer output and static emission do not grant native-execution authority.
Resumable input exploration is available upstream; no retail headless campaign
claim is made. The story endpoint remains the historical Tigre Mine boss opening.

## 28 November - Fast room sweeps and combined native expansion

Play selects ABI29 [`5c3fdc4`](https://github.com/rages4calm/pcenginerecomp/commit/5c3fdc440514456fc96d6b95632013aac84da4d4),
production SHA256 `02581d8f816f4adce41e6a5362b92b3229a9d92d74ba8e9aff23aabe77453d01`, 138 files.
The package preserves all 87,014 prior compiled full-source identities and adds
**816 genuine original keys**, all freshly exercised natively:
**87,830 emitted / 87,700 observed / 2,619 declared**.

Cheap isolated sweeps cover 127 remaining selectors, using the original loader,
verified expected-byte assists and fresh processes. Discovery fallback counts
are collected without a full proof per room. One combined expansion then passes
the following 20 native/repeat/reference bounded windows:

| Selector | Fresh native instructions | Interpreted / guards |
| --- | ---: | ---: |
| 4 | 36,001,093 | 0 / 0 |
| 9 | 31,961,262 | 0 / 0 |
| 10 | 22,781,066 | 0 / 0 |
| 32 | 23,027,830 | 0 / 0 |
| 51 | 23,062,218 | 0 / 0 |
| 61 | 24,142,271 | 0 / 0 |
| 65 | 44,307,947 | 0 / 0 |
| 66 | 24,097,796 | 0 / 0 |
| 67 | 14,882,275 | 0 / 0 |
| 71 | 22,950,275 | 0 / 0 |
| 80 | 15,275,270 | 0 / 0 |
| 81 | 22,930,735 | 0 / 0 |
| 86 | 12,269,440 | 0 / 0 |
| 87 | 14,632,114 | 0 / 0 |
| 102 | 13,295,628 | 0 / 0 |
| 105 | 7,224,008 | 0 / 0 |
| 106 | 22,164,795 | 0 / 0 |
| 110 | 17,872,236 | 0 / 0 |
| 133 | 22,494,654 | 0 / 0 |
| 135 | 34,339,126 | 0 / 0 |

Exact original interpreted full-key retirement counts are promoted. All added
identities have genuine original interpreted witnesses and fresh native execution;
none of the additions remains unexercised in this milestone. The wider catalogue
has 52,633 fresh native witnesses and 35,197 emitted identities still
unexercised. Emission is not whole-game execution evidence.

An independent new 22,570-frame authentic-reset opening, original-loader stage,
room windows and audio total **1,117,989,973 fresh native / zero interpreted /
zero guards** in primary native roles. Full PC/all-MPR/physical/source retirement
maps, RAM/RGB/digital PCM and whole CORE/HOST agree with reference, projecting
only four tier counters. Native/repeat checkpoint bytes match. All imports are
own-package checkpoints; no older-SDK state is rebound.

Hidden process-muted paced SDL checks run 600 frames per role. Fresh nonzero
accepted lower bounds are 442,083 native /
441,854 reference; generated PCM frames are
442,282/442,282, with planned pause tails
167/396 and no observed unexpected active loss.
Listening and hardware equivalence remain unqualified.

The historical Tigre Mine boss opening remains the story position. This is
assisted native-gap qualification, not new campaign progress, boss defeat,
reward or complete-room/full-matrix native qualification. Earlier milestones
below retain their original package scopes and numerical evidence.

Discovery found 828 unique interpreted source identities across 36 gap-bearing
rooms. This frozen 256-input batch qualifies 816. Captures for the remaining
12 are retained. Upstream [PR66](https://github.com/rages4calm/pcenginerecomp/pull/66)
now provides reviewed history-version-3 support for 4,096 inputs; adoption and a
new owning baseline belong to the next consumer batch.

Three individually successful window proofs receive a separate source/raw/typed
state re-audit after interrupted workers; the other 17 use fresh successful
guests. Original failed batch receipts remain failed. The derived aggregate
does not relabel an interrupted epoch as successful.

## 28 November - New toolkit and nine-room native expansion

Play selects ABI29 [`5dc85af`](https://github.com/rages4calm/pcenginerecomp/commit/5dc85af120532465617937baa17c4732e019ecdd),
source SHA256 `274b5a01730e64a079819385bb97e42f4b03fef1b4145346eda67e6a5d262ee3`, 138 production files. One audited expanded package
contains **87,014 emitted / 86,884 observed /
2,619 declared** identities, adding 785 original full-source keys: 767 from the original
discovery batch plus 18 early-baseline corrections.

A fresh authentic-reset opening reaches frame **22,570** using retained literal
controls, without memory assists or old-package checkpoint import. It creates
new owning-package checkpoints for isolated original-loader room tests. The
historical B067 Tigre Mine boss opening at 224,324 and 82/100 HP stays unchanged
under its original package. This is a shorter discovery baseline, not new story
progress or requalification of the old campaign.

| Selector | Fresh native instructions | Interpreted / guards |
| --- | ---: | ---: |
| 74 | 36,017,475 | 0 / 0 |
| 75 | 15,541,181 | 0 / 0 |
| 90 | 14,360,439 | 0 / 0 |
| 95 | 17,497,368 | 0 / 0 |
| 98 | 17,653,279 | 0 / 0 |
| 111 | 41,921,923 | 0 / 0 |
| 114 | 19,560,255 | 0 / 0 |
| 120 | 19,947,654 | 0 / 0 |
| 128 | 18,006,830 | 0 / 0 |

Each selected room passes native/repeat/independent-reference full source counts,
RAM, RGB, digital PCM and complete CORE/HOST equality; only four tier counters
are projected. Native/repeat checkpoint bytes match. Verified loader/stack and
bounded player-data assists are journaled and excluded from captured code and
its mirrors. These are bounded assisted windows, not complete-room claims.

Cold, loader, room and audio primary native windows total
**868,784,338 native / zero interpreted instructions / zero guards**.
Fresh captures witness **47,491 identities**, leaving
**39,523 emitted identities unexercised**. Of the 785 additions,
**607 are freshly witnessed and 178 remain unexercised**. The
18 early-baseline corrections promote 22,620 previously interpreted
retirements under the exact new-seed recipe; old discovery
counts are not relabeled as new execution or exact prior-recipe closure.

Separate 600-frame paced native/reference audio checks remain hidden and muted.
Fresh nonzero device acceptance lower bounds are 441,454
native / 441,441 reference. Generated PCM frames are
442,282/442,282; planned pause tails are
796/809. Queue equations and
independent complete state/digital PCM comparisons pass with zero observed
unexpected active loss. Listening and hardware equivalence remain unqualified.

The public `host_startup.py` helper now waits for a complete port-announcement
line: a partial 6064 chunk can no longer be mistaken for the complete 60647 port.
Eleven regression tests cover complete-line parsing and bounded pre-command
refusal retries. Original failed attempts remain failed; this was a consumer
harness defect, not a shared toolkit runtime defect.

The prior full 136-selector matrix and historical campaign stay bound to their
original packages. This milestone does not import earlier-SDK checkpoints or
claim a new boss defeat, reward, full matrix, listening or hardware qualification.

## 28 November - Fast five-room native expansion

Play selects the new same-SDK additive build: **86,229 emitted / 86,099 observed /
2,619 declared**, preserving every prior compiled identity and adding **390**
genuine original-source identities. All **66,903** prior interpreted retirements
are promoted at the exact full PC/all-MPR/physical/byte keys and counts.

Five isolated native/repeat/reference recipes pass through TCP:

| Selector | Native instructions | Interpreted / guards | Bounded outcome |
| --- | ---: | ---: | --- |
| 80 | 16,557,663 | 0 / 0 | Room transition after 360 frames |
| 93 | 39,687,519 | 0 / 0 | Room transition after 1,120 frames |
| 101 | 43,122,868 | 0 / 0 | Alive after 1,200 frames |
| 109 | 42,458,727 | 0 / 0 | Alive after 1,200 frames |
| 127 | 13,031,271 | 0 / 0 | Death at 90 frames, then 180-frame tail |

Their primary native windows total **154,858,048 native / zero interpreted
instructions / zero guards**. Full source retirement maps, WRAM, RGB, digital PCM
and official complete CORE/HOST comparisons agree with independent reference;
only four tier counters are projected. Native/repeat checkpoint bytes match.
Original code stays disjoint from every journaled expected-byte assist and its
WRAM aliases. The original loader, stationary combat prefix and ten-frame
living-only HP checks expose tails missed by shorter tests; no resurrection or
invulnerability is claimed.

Audited recovery continuation admits the unchanged owning checkpoints at frames
224,324 and 223,924 into the new package. Saving destination-owned checkpoints
retires zero guest instructions and preserves full CORE/HOST, CPU and pending
PCM. Actual qualification then uses ordinary owning-package restores. The
imported 6,872,766,466/6,860,173,065 native counters remain imported; no cold
route replay, full matrix replay, checkpoint rebinding or new story progress is
claimed. The living Tigre Mine boss opening remains the progression checkpoint.

Separate 600-frame paced native/reference runs each retire 18,728,072
instructions, with zero native fallback/guards. They generate 442,281 PCM frames:
26 imported pending + generated = 442,270 submitted + 37 final pending. Both
real SDL sessions are muted before advance; fresh nonzero accepted lower bounds
are 441,415 native and 441,856 reference. Active unexpected loss is zero; planned
pause-tail clears are 829/388. Digital PCM and complete machine state match.
Listening and hardware qualification remain separate.

Fresh new-binary witnesses total **16,829**; **69,400** emitted identities remain
unexercised in this narrower milestone. Prior cold/matrix evidence remains under
its original package, not projected as fresh new-binary execution.

Discovery took 190.53 seconds. One build's preparation took 426.17 seconds and
compilation 187.87 seconds. Same-SDK admission still repeats full module lowering;
that measured scaling gap was reported upstream and confirmed from source.
No toolkit fork or mid-batch pin change was made.

Available consumer tests pass: 584 executed, 47 explicitly skipped historical
SDK/platform integrations, zero failures/errors (631 total). Precise fixture
availability guards replace missing-directory errors without retargeting old
ABI tests. New discovery, continuation, qualification and storage policy tests
also pass. Historical fixtures are not claimed as freshly executed.

After qualification, selected evidence and the previous package were compacted
with per-file readback. The checkout is about **887 MB (0.83 GiB)**, with current
source/build and live checkpoints ready to use. B066 is the single compact prior
package; the older SDK/runtime backup was retired. Before/after current-package,
ordinary-restore, recovery and Play checks pass with identical operational file
hashes and original build-root identity. All 833 current and 1,920 prior proof
bindings still verify without expanding the archives. Nothing was moved outside
the project; original media and saves were untouched.

## 28 November - Owner-requested storage cleanup

The checkout was reduced from **23.75 GiB to 0.93 GiB**. Duplicate preparation
outputs, unused SDK copies, obsolete builds and old raw runs were removed in
place. The current runnable package and live sweep/audio checkpoints remain;
one prior package, selected proof and replay inputs are compacted with verified
per-file hashes. All 1,920 current qualification files still verify, and Play
passes readiness without opening the game. The current producer, source files
and audited build-directory identity are unchanged.

Historical summaries remain, but retired raw runs and the old full-cold layout
probe are no longer reproducible fixtures. Current checkpoint sweeps use the
toolkit's supported typed inspection rather than that historical decoder.
Temporary restored replay inputs are released after use. Nothing was relocated
outside the project, and owner media and saves were untouched.

## 28 November - Area 135 frontier closed and Play updated

Play selects the newly qualified ABI29
[`53bbeef`](https://github.com/rages4calm/pcenginerecomp/commit/53bbeefc5a2d99076c30171cd2868404b42e5ce6),
source SHA256 `317daac84ef6c66bf5acaa3b8a682af04886f355a2465217f378857124b9d9b3`,
138 production files. Runtime and CMake bytes match the prior 62c706c SDK.
The update includes the sealed recovery continuation reader and authenticated
indirect-vector discovery. The existing immutable BRAM asset, scalar execution
and adapter-free configuration remain unchanged.

One fresh audited recoverable build adds all 525 retained area-135 frontier
identities together: **85,839 emitted / 85,709 observed / 2,619 declared /
130 declared-only**. Preparation takes 372.22 seconds and compilation 186.66
seconds. A new same-package cold reconstruction reaches frame 224,324 with
**6,872,766,466 native / zero interpreted instructions / zero guards** in
1,018.65 seconds. Its 1,068 RGB checks, 91 semantic checks, 70,173 full source
identities and 613 inherited expected-byte data assists match the retained
route. The full-route reference bridge remains historical; no new full-route
interpreter run is claimed.

Area 135's independent native/repeat/reference exercise passes at **25,108,214
retirements**, entirely native with zero guards in the native roles. Every one
of its 525 original interpreted PC/all-MPR/physical/source-byte identities retires
native at its exact prior count, promoting **726,584 interpreted retirements**.
Native/repeat checkpoint bytes match exactly. Complete RAM, RGB, digital PCM,
source counts and CORE/HOST agree with reference; only four tier counters are
normalized and guards remain strict.

Fresh native/reference regressions also pass for selectors 17 (25,080,654 native)
and 74 (11,478,618 native), both with zero interpreted instructions and guards.
The three native cases total 61,667,486 retirements. Areas 17 and 135 finish
600 exercise frames; area 74 leaves its selected room early. These bounded cases
do not establish complete rooms or boss phases. The B065 full 136-selector
matrix remains separately bound historical evidence from its original package;
other selectors were not replayed on this binary.

Current-binary captures freshly witness **71,679 native identities**, all exact
members of the emitted catalogue; **14,160 compiled identities remain
unexercised**. Fresh cold and selected checks contain zero interpreted source
identities. The earlier B065 witness union of 83,231 is historical and is not
added to this narrower current-binary measurement.

Independent auxiliary roles restore the new package's own safe frame-223,924
checkpoint directly. The 120-frame native/repeat/reference forks retire
3,743,555 instructions each; the 600-frame paced native/reference roles retire
18,728,072 each. Native fallback and guards are zero. Both paced roles generate
442,281 fresh PCM frames and submit 442,270; pending frames change from 26 to 37.
Each actual process-muted SDL device accepts at least 441,856 fresh nonzero
frames. Active loss is zero; each planned pause-tail clear is 388 frames.
The queue equation, complete reference state and exact native/repeat checkpoint
bytes pass. Tests remain hidden and muted; listening and hardware parity are
unqualified.

Qualification and launcher selection pass against the actual verified package.
The current and previous qualified builds remain runnable. Story progress stays
at the living Tigre Mine boss opening, frame 224,324 and 82/100 HP. No boss defeat,
new reward, old-package checkpoint import, cross-package continuation, portable
save or campaign completion is claimed.

## 28 November - Prior B065 room-sweep qualification

Story progression remains the living Tigre Mine boss encounter at frame 224,324,
82/100 HP; no boss defeat, new reward or campaign completion is claimed. Play
now selects the new qualified package; the previous qualified package remains
available.

One fresh recoverable build uses ABI29
[`62c706c`](https://github.com/rages4calm/pcenginerecomp/commit/62c706c51e3e7b8d59c235c30093cc47f95af1f3),
source SHA256 `9ecc5b33581e830aaa10547b4173f8fdaee525334a4e58e7906d57ce9bbf664e`,
138 source files. The existing merged history from 135 isolated selectors adds
12,854 emitted identities in one build: 85,314 emitted / 85,184 observed / 2,619
declared / 130 declared-only. Original full PC/all-MPR/physical/source-byte
memberships, machine/media and LLVM/SDL closures are preserved.
Fresh current-binary native execution witnesses 83,231 full source identities;
2,083 compiled identities remain unexercised. All native witnesses are checked
against the exact emitted catalogue. The remaining 525 interpreted identities
are selector 135's explicit frontier.

One fresh cold reconstruction completes 224,324 frames and 6,872,766,466 native /
zero interpreted instructions, with zero guards, in 975.90 seconds. It retains
1,068 RGB checks, 91 semantic checks, 613 expected-byte data writes and exact
source counts for 70,173 identities. The inherited assists remain labeled;
this is controlled route reconstruction, not a new unassisted campaign.

All 136 isolated native/reference cases close successfully. Selectors 0..134
retire 2,256,852,676 native / zero interpreted instructions / zero guards, promoting
37,007,421 formerly interpreted retirements on the same 135 selectors. The full
matrix totals 2,281,234,306 native + 726,584 interpreted instructions and 726,584
guards. Independent full RAM, RGB, digital PCM, controls and exact original-source
retirement counts agree. Native/reference full CORE/HOST comparisons normalize
only four execution-tier counters and retain guards as strict fields.

Selector 135 now completes after the shared CD-audio fix: 24,381,630 native +
726,584 interpreted instructions, 726,584 guards and 525 observed identities.
Its guard frontier retains no full CORE/HOST equality or native qualification
claim. Sixty room cases complete 600 exercise frames; 16 end on death and 60
leave the selected room. These 76 incomplete exercises remain bounded measured
coverage, not complete room, boss-phase or campaign qualification.

Separate 120-frame native/repeat/reference forks pass at 3,743,555 instructions
each; 600-frame paced native/reference checks pass at 18,728,072 each, with zero
native fallback/guards. Each audio run generates 442,281 fresh PCM frames. The
actual process-muted SDL device accepts at least 441,856 fresh nonzero frames,
with zero observed active loss and an exact pending/generated/submitted equation.
Planned pause tails are 388 native / 362 reference frames. Native/repeat checkpoint
bytes match exactly; native/reference full CORE/HOST matches with only four tier
counters normalized and guards strict.

These auxiliary runs directly restore the new cold safe checkpoint at 223,924.
The earlier active-endpoint attempt remains failed. All five replacement roles
closed successfully; their parent's post-run comparison hit a consumer checker
bug. A separate sealed comparer reaudited those closed artifacts and passed the
three official comparisons without replaying guests or relabeling that failed
parent. Listening and hardware parity remain unqualified.

[Toolkit issue 59](https://github.com/rages4calm/pcenginerecomp/issues/59) is fixed
and closed: the reviewed runtime change is limited to the CD-audio leadout endpoint.
[Issue 60](https://github.com/rages4calm/pcenginerecomp/issues/60) is now fixed
and closed upstream in
[`98a5e83`](https://github.com/rages4calm/pcenginerecomp/commit/98a5e83d20d41a56676ca8d932417f7b05971f75),
but that fix is not in this frozen 62c706c consumer. The qualified upstream
handoff reports 2,764 Python tests, all native suites and authored recovery-to-
recovery/cache-MISS-to-recovery proofs; these are toolkit evidence, not Ys III
execution. Adopting 98a5e83 requires new preparation and a new cold baseline;
there is no controller-only admission of older 2143123/62c706c packages.
This package uses a fresh baseline and same-package restores, with no cross-package
checkpoint transfer, receipt flattening or certification of the old failed cache
output. Hidden tests preserve guest PCM; paced tests mute only their owned process.

## 27 November - Cavern crossing and next boss reached

Adol has crossed the large cavern, climbed its alternating wooden stairs and
left-wall landings, reached the next boss and survived opening combat. The
selected frontier is frame 224,324 with 82/100 HP. Fire and blue projectile phases
are observed; no boss defeat, new reward or full-campaign completion is claimed.

The SDK remains ABI29 [`2143123`](https://github.com/rages4calm/pcenginerecomp/commit/2143123c0b9fa9fec064c55dad14973dfc6eca5b).
One audited additive build adds 541 emitted identities and 542 observed memberships
(including one formerly declared-only identity): 72,460 emitted,
72,309 observed, 2,619 declared and 151 declared-only.
Compiler, dependency, media and SDK identities remain unchanged. Supported
continuation admission imports the qualified frame 220,836 state without retiring
an instruction; original package checkpoints are not rebound.

Fresh native and independent-reference reconstruction of the selected 3,488-frame
suffix passes: 110,485,710 native / zero interpreted / zero guards versus
110,485,710 interpreted. All 55 semantic waypoints match full RAM, RGB, digital
PCM and HOST/CORE state, with only four tier counters normalized
between fresh execution tiers. All 55 raw comparisons are retained, with one
official final typed comparison as an additional anchor. The 71 expected-byte
data writes include 14 reviewed position-sync groups; original code and all
work-RAM source aliases are protected.
Development's 29,400 interpreted instructions remain historical discovery;
they are not promoted to native execution. The selected original partial prefix
lacks exact per-key counts; fresh whole-suffix per-key counts match exactly.

Fresh 120-frame native/repeat/reference and 600-frame paced audio/reference checks
pass from the safe pre-boss frame 223,924 waypoint. Native/repeat checkpoint bytes
match. Paced audio accepts at least 441,856
fresh nonzero PCM frames, with zero unexpected active drops and an exact queue
equation; planned pause tails are separate. These neutral pre-boss windows do not
claim boss combat/death coverage, listening or hardware parity.

The new binary freshly witnesses 14,296 source identities;
58,164 compiled identities remain unexercised.
Of 541 newly emitted identities, 534 execute in fresh qualification;
7 remain discovery-only. The prior cold campaign prefix is retained
separately and was not replayed by this new binary. All 595 consumer tests pass.
Play selects the expanded build. Closed raw proof is archived with per-file hash
verification; current/prior runnable packages and required ancestry remain.

## 27 November - Migration-only toolkit refresh and typed qualification

Story progress is unchanged: Power Ring, Crystal, Tablet and Plate Mail are
collected, Plate Mail and Power Ring are equipped, and Adol has 90/100 HP at the
Plate Mail chest. The next boss has not been reached. The selected checkpoint
is the fresh 120-frame fork at frame 220,836; the cold endpoint is 220,716.

The selected ABI29 SDK is
[`2143123`](https://github.com/rages4calm/pcenginerecomp/commit/2143123c0b9fa9fec064c55dad14973dfc6eca5b),
source SHA256 `71b32e4bb580b239fda4beeb370a697831ac500595c140edb51462628e54f159`,
136 source files. Official preparation and one audited compiler-cache miss
preserve the complete 71,919 emitted / 71,767 observed / 2,619 declared catalogue,
with 152 declared-only identities. No native identity, story milestone or assist
recipe is added. Compiler, dependency, media and original-source memberships
remain unchanged; old checkpoints are not rebound.

One fresh cold reconstruction passes 220,716 frames and 6,758,540,315 native /
zero interpreted instructions in 907.61 seconds. It witnesses 69,619 source
identities and matches retained exact source counts, complete HOST/CORE,
1,068 RGB checks and 35 semantic boundaries. Its 542 historical CAS transactions
are 418 older transactions plus 124 B062 position/HP transactions; no broader
claim about the older transaction types is made.

Fresh 120-frame native/repeat/reference and 600-frame paced native/reference
checks pass using source-bound typed inspection/comparison. Native/repeat
checkpoints are byte-identical. Guards remain zero; only four tier counters are
normalized. Current-binary execution witnesses 69,619 identities,
leaving 2,300 compiled identities unexercised.
The paced window executes 18,702,174 native / zero interpreted instructions,
accepts at least 441,857 fresh nonzero PCM frames and observes zero unexpected
active drops; 388 planned pause-tail frames are separate.

Typed checkpoint inspection/comparison, corrected frame-latched burst border
color, immutable port-render layers and completed-frame presentation effects are
available. Softness and persistence remain at their default zero; the original
Ys III world view remains selected. These helpers do not implement a game-specific
widescreen renderer, settings UI or persistent saves.

Six scoped upstream native suites pass against the retained runtime archives;
45 affected Python checks pass and 18 compiled-environment cases are recorded
as skipped. These scopes are separate. No speedup, listening, hardware,
usable-save or full-campaign qualification is claimed.

All 86 affected consumer tests pass. Play selects the qualified build. Cleanup
archives 77 obsolete-package and closed-log files with per-file hash readback
before removing their loose copies. Current and prior runnable builds, required
ancestry, fixtures and all selected checkpoints remain available.

## 27 November - Tigre Mine rewards and hot-path SDK qualification

Power Ring, Crystal, Tablet and Plate Mail are collected. Plate Mail and Power
Ring are equipped. The selected living endpoint is frame 220,716 with 90/100 HP
at the Plate Mail chest. The next boss has not been reached. SAVE/LOAD menus
were exercised; usable original-game saves remain unverified.

The selected ABI29 SDK is
[`25ead81`](https://github.com/rages4calm/pcenginerecomp/commit/25ead81d73ac3ea555db6d5d25e4171ce9f5cd0c),
source SHA256 `37df6dad3b173ba3501f01631cd6474a90d480e928e07c718d7490fe332f7b97`,
130 source files. It includes inactive-adapter hot-path removal and official
source-bound offline BRAM extraction. The throughput benchmark was inconclusive.
The subsequent checkpoint-report update is reviewed but not adopted in this
frozen producer. No throughput improvement or portable-save claim is made.

One fused preparation and audited cache-miss build retain all 69,689 previous
identities and add 2,230 emitted identities. The resulting module contains
71,919 emitted / 71,767 observed / 2,619 declared, with 152 declared-only.
The 2,240 new observation memberships include ten formerly declared-only entries.
Only 2,087 of the new emitted identities execute in qualification;
143 remain unexercised. No new static declarations were added.

One new-SDK cold reconstruction executes 6,021,101,711 native / zero interpreted
instructions over 197,076 frames, witnessing 66,692 identities. Full original
HOST/CORE, exact source counts, 1,068 RGB checks, twenty semantic checks and
418 historical expected-byte assists match. No old checkpoint is rebound.
The new 23,640-frame native route executes 737,438,604 native / zero interpreted
instructions, replacing 14,358,536 original fallback retirements. Its fifteen
own-build waypoints compare full RAM, RGB, digital PCM and machine state with
the independent reference. Fresh native/reference guards remain zero; only four
tier counters are normalized. Historical source joins separately project their
old guard counter and do not weaken the fresh comparison.

One selected original discovery prefix lacks saved per-key retirement counts.
Its exact checkpoint state, aggregate retirement total and full-capture per-key
upper bounds are checked. Fresh whole-route native/reference encoded source
counts match exactly. This is not an unavailable original-prefix per-key oracle.

| Execution scope | Witnessed identities | Unexercised compiled identities |
| --- | ---: | ---: |
| Fresh current-binary qualification |69,619|2,300|
| New story route alone |25,706|Separate route scope|
| Current-binary cold baseline |66,692|Separate baseline scope|

The 6,758,540,315 native / zero interpreted lifetime combines this binary's cold
prefix with its restored assisted suffix. It is not continuous campaign proof.
The 124 new expected-byte edits synchronize reviewed position copies or refill
living HP. No MAX HP, experience, money or quest flags are edited. Natural game
execution raises MAX HP from 90 to 100 and awards the Tablet.

Fresh 120-frame native/repeat/reference forks pass, including byte-identical
native/repeat checkpoints. The 600-frame paced SDL check executes 18,702,174
native / zero interpreted instructions, accepts at least
441,703 fresh nonzero PCM frames and observes zero unexpected
active drops. Its 542 planned pause-tail frames are accounted separately.
This is bounded delivery evidence, not listening or hardware equivalence.

The official offline BRAM diagnostic exports identical 2,048-byte images from
the qualified native/reference endpoints, with zero guest retirements and no
live restore, TCP or presentation. The images remain opaque: extraction does
not prove a usable original-game save or portable persistence.

Collection combines coherent areas before one build; the forward pair uses one
34.90-second admission and two continuous guests, closing in 732.13 seconds.
This is a bounded timing observation, not a controlled comparative benchmark.
No shared toolkit defect was confirmed during this batch.

All 86 affected consumer tests pass. Play selects this build. Cleanup archives
2,638 closed raw-proof and obsolete-package files with per-file hash readback
before removing their loose copies, and retires the unused SDK clone. Current
and prior qualified runnable builds, required ancestry, fixtures and all selected
waypoints remain available.

## 27 November - New toolkit baseline and Tigre Mine qualification

The new ABI29 pin is
[`824bb7a`](https://github.com/rages4calm/pcenginerecomp/commit/824bb7afaa9d0f35c25c7a8c834c22fdaaafb3a8),
source SHA256 `8a5fdb41a5385451d40b04dcca6f06ecc3a0343b4587a4e22358d6a8f9e64f07`, 127 files.
Official regeneration and an audited compiler-cache miss preserve all 69,314
Time Ring module identities. One new cold baseline reaches frame 186,482 with
5,686,836,373 native / zero interpreted instructions and 66,373 executed source
identities. Complete HOST/CORE, exact source retirements, 1,068 original RGB
checks, eleven semantic boundaries and all 411 historical expected-byte assists
match the retained original-program evidence. This necessary SDK migration reset
is separate from new story work. Later module-only extensions reuse the supported
continuation path; ordinary old checkpoints are never rebound.

Development reaches Tigre Mine's lower passage and NPC/chest room, completes its
dialogue and ends alive at frame 197,076 with 88 HP. The original chest remains
closed; no named reward is claimed. Three verified local position placements
and one HP55-to90 refill use seven expected-byte writes. They remain explicit
assisted progression with saved unassisted cuts and literal reference replay.

The nine-phase source discovery retires 334,138,032 native and 127,306 interpreted
instructions over 10,594 frames. These are discovery counts, not a native pass.
The qualified native module contains 69,689 emitted / 69,527 observed / 2,619 declared
identities, with 162 declared-only. Its 375 new emitted identities comprise 291
executed-source gaps and 84 static candidates not yet observed. The 938 added
declaration memberships include identities already compiled; they are not 938
new native identities. The new native route executes 334,265,338 native and zero
interpreted instructions, replacing all 127,306 fallback retirements. All 291
newly observed source gaps execute; the 84 new static candidates remain
unexercised. Full CORE except four tier counters, RAM, RGB, PCM and exact source
retirements match the independent reference across all nine semantic phases and
seven expected-byte writes. The imported 5,686,836,373 plus fresh 334,265,338
native retirements give 6,021,101,711 linked native / zero interpreted; this is a
qualified multi-package lineage, not one binary's cold campaign.

| Execution scope | Witnessed identities | Unexercised compiled identities |
| --- | ---: | ---: |
| Fresh current-binary execution |22,583|47,106|
| New story route alone |22,580|Separate route scope|
| Imported cold baseline |66,373|Separate baseline scope|
| Mixed qualified lineage |66,692|2,997|

Fresh 120-frame native/repeat/reference forks pass, including byte-identical
native/repeat checkpoints. The 600-frame paced SDL audio check executes
18,379,842 native / zero interpreted instructions, with at least 441,441 fresh
nonzero audio frames accepted, zero unexpected active drops and 818 planned
pause-tail frames accounted separately. This is bounded delivery evidence,
not listening or hardware equivalence. All 68 affected consumer checks pass.
Play selects the newly qualified build. B059's obsolete generated package was
archived with per-file readback and an index before unlinking 58 files; 86
unbound compiler products were removed. Current B061, prior B060, required
audited baselines and fixtures remain. The cleanup CMD preview passes in 17.4s.

Gap collection now combines coherent phases before one build, expands from 256
source-matched roots in the current mine overlay and uses one admission with two
flat qualification guests. The closed pair takes 192.23s, including one 23.09s
project admission. This avoids repeated admission at each assist; it is not a
controlled comparative performance benchmark. The toolkit's title adapter and verified-input reuse APIs are
available after [PR49](https://github.com/rages4calm/pcenginerecomp/pull/49);
Ys III's timer/reward rules, launcher options and remaster presentation remain
consumer work. No optional game enhancement is enabled by this update.

## 27 November - Time Ring received and Sarina mayor return

Adol returns to Sarina, receives the named Time Ring from the mayor at frame
185,562, and reaches the outside of the mayor's house at frame 186,482 with
90/90 HP. The 12,655-frame continuation uses ordinary controls and no new
assists. Earlier verified development assists remain in its ancestry. No new
mine-key award or campaign completion is claimed.

The new segment executes 364,331,034 native and zero interpreted instructions,
replacing 87,262 fallback retirements. All 518 new exact source identities
execute. The module contains 69,314 guarded identities: 69,236 observed and
1,681 declared, with 78 declared-only identities still unexercised.

| Execution scope | Witnessed identities | Unexercised compiled identities |
| --- | ---: | ---: |
| Fresh execution by the current binary |25,206|44,108|
| Imported cold-baseline evidence |65,651|Separate baseline scope|
| Mixed-package qualified lineage |66,373|2,941|

The current-binary union includes its new route, bounded frontier forks/audio
and overlapping cold-entry smoke. It does not count imported source witnesses
as execution by the destination binary. The new story route alone executes
20,538 exact identities.

The selected toolkit is public ABI29
[`d14ce0763271a66a2a7d9d7be5f100774c897d51`](https://github.com/rages4calm/pcenginerecomp/commit/d14ce0763271a66a2a7d9d7be5f100774c897d51),
with 123 source files and canonical source SHA256
`2346d6fe1fdf95932b072e8ce15ee192206d36f60678797322d44c0b4949e96d`.
One new audited baseline actually cold-replays the retained route to frame
173,827, executing 5,322,505,339 native and zero interpreted instructions.
Its complete serialized HOST/CORE matches the prior original-program endpoint.
The toolkit's supported additive continuation admits the native-only extension
and creates a destination-own checkpoint with zero new guest retirements and
an unchanged full HOST/CORE payload. No older ordinary-build checkpoint is
rebound or retroactively admitted.

The destination then executes the fresh story suffix. Its linked lifetime
5,686,836,373 native / zero interpreted count is a qualified multi-package
lineage, not a single binary's cold campaign. Subsequent supported module-only
extensions can use this audited baseline rather than repeat the full reset.
SDK, compiler, machine or media-policy changes still require a new baseline.

The original route and interpreter reference match full RAM, guest RGB, digital
PCM, CPU/MPR/source context and exact source retirements at all 71 control
boundaries, with 27 persisted states. The native candidate keeps all 71 inputs
and six semantic checkpoints. Its source counts and complete HOST/CORE match
the reference with only four tier counters projected; guard remains strict zero.
Fresh 120-frame native/repeat/reference forks pass as a separate current-package
check, including byte-identical native/repeat checkpoints.

A no-WAV 600-frame paced SDL/reference check passes with at least 441,438 fresh
nonzero audio frames accepted, zero active drops, and 814 planned pause-tail
frames accounted separately. An earlier startup-counter harness failure remains
failed. The separate retest records a settled initial state and passes the
unchanged strict delivery criterion. This is bounded device-delivery evidence,
not a listening or hardware-equivalence claim.

The current binary also cold-starts independently for 1,802 frames using the
original literal controls. It retires 51,263,972 native and zero interpreted
instructions and matches a fresh interpreter process for full RAM, guest RGB,
digital PCM, exact source counts and complete HOST/CORE except four tiers.
Golden CPU/timing/PCM checks occur at frames 600, 602, 1,202 and 1,802. No
historical golden image exists at that endpoint. This overlapping smoke is
separate from new story work and does not establish a full current-binary cold prefix.

Affected checks pass: 251 upstream Python, 35 consumer, 21 authored host Python
and five native suites, with seven cached-admission, seven startup-audio and
six path-parser checks. These are scoped check sets, not a repeated full suite. After launcher and pin integration, 49 affected consumer
tests pass, including 14 launcher contract cases. The manual launcher derives
its command from one verified project object and rechecks raw inputs before launch.

Final launcher, pin, package, private-evidence and cleanup checks pass all 68
tests. The cleanup CMD preserves historical text audit summaries saved with a
JSON suffix, reports malformed metadata by filename and still refuses unknown
formats. Its real checkout preview completes with visible progress and no
remaining disposable compiler files. Obsolete generated build files are retired
into hash-verified private evidence; current and prior runnable builds remain.

One authentic existing-root offline CD-load declaration is verified; declaration
and verification add no newly executed coverage. A broad Ys III loader selector,
room preset or room-warp adapter is not available. Shared continuation
re-admission remains expensive on the real consumer; the measured performance
request is tracked in [toolkit issue 48](https://github.com/rages4calm/pcenginerecomp/issues/48).
Continuation correctness does not establish an overall speedup. The adapter requested in
[toolkit issue 47](https://github.com/rages4calm/pcenginerecomp/issues/47)
was unavailable for this historical batch and is supplied by the later pin;
see [remaster direction](REMASTER_DIRECTION.md).

## 27 November - Elena and Chester return scene and outside frontier

Adol leaves the Moon Statue arena, returns to Elena and Chester, waits through
their scene and reaches the outside of Alcaino Ruins. The living frontier is
frame 173,827 with 90/90 HP and ordinary movement restored. No new RAM edits occur;
this continuation inherits the prior assisted Moon Statue checkpoint.

The 9,576 new frames execute 300,913,373 native and zero interpreted instructions,
replacing 42,412 fallback retirements. All 409 new exact source identities execute.
The 68,796-entry mixed module preserves the original observed and declared source
classes; 78 declared-only entries remain unexercised. Its own-build linked
checkpoint records 5,322,505,339 native and zero interpreted.

Both original source segments match the same-build original-program interpreter
across 49 dense cuts for RAM, pixels, PCM, HOST, controls and source retirements.
Their fallback-related guard differences remain explicit discovery evidence.
A failed 900-frame harness request is preserved. All 33 completed prefix
checkpoints were reproduced byte for byte before the resumed segment was used.
The corrected helper enforces the server's 600-frame request limit.

One official preparation combines all 409 missing identities; one ordinary build
uses the unchanged qualified toolkit. A single admitted host reconstructs the
retained 45-role canonical lineage with every original input, expected-byte edit
and settled check. It omits intermediate checkpoint persistence and auxiliary
branches. Historical auxiliary qualifications remain tied to their old builds.
The new native scenario retains all 49 steps with five semantic proof cuts;
strict same-build frontier forks and a continuous 600-frame paced SDL check
also pass, including a matching 600-frame interpreter reference.

An earlier 120-frame paced test with WAV recording and nominal 10 ms durable
polling failed audio delivery: seven queue-budget clears dropped 30,689 active
frames. Its failed receipt remains unchanged. The normal no-WAV Play path with
50 ms polling passed 600 continuous frames, accepting at least 441,808 fresh
nonzero audio frames with zero active drops; final pause-tail loss is separate.
WAV output, polling, duration and concurrent checker load changed, so causality
is unresolved. The diagnostic interaction is tracked in
[toolkit issue 45](https://github.com/rages4calm/pcenginerecomp/issues/45).

The new authored scenario-plan builder passes 20 synthetic cases, including the
actual 600/601/900 boundary, and 15 affected toolchain checks pass. Runtime/tooling
source did not change, so previously passed upstream suites are reused.

The measured automated 2,600-frame/33-cut prefix spans 57.89 seconds, compared with
238.41 seconds of interactive steering. Checkpoint envelopes account for 45.71
seconds of the automated span. Journals lack timestamps, so these measurements
do not establish socket-only latency. Sparse cuts and one admitted session
address demonstrated workflow costs; they do not prove every intermediate frame.

Shared follow-ups are [checkpoint continuation](https://github.com/rages4calm/pcenginerecomp/issues/43)
and [offline CD load maps](https://github.com/rages4calm/pcenginerecomp/issues/44).
The latter draws on PCERecomp/YsRecomp's load-family mapping approach. Ys III
still needs its own verified loader/table adapter; Ys I&II addresses and flags
are not transferable game data. No unsupported checkpoint transfer or SDK fork
was used. Optional new GPU shader presets remain unqualified locally.

## 27 November - winged boss defeated and Moon Statue received

Adol finishes the winged boss and receives the Moon Statue. The original game
names the reward at frames 163,835 and 164,075. The qualified continuation ends
at frame 164,251 with 90 HP, after opening Equipment.
The return to Elena and Chester remains ahead.

The 3,794-frame continuation runs 121,514,843 native instructions
and zero interpreted instructions, replacing 7,304 fallback
retirements. Its own-build linked lineage records 5,021,591,966 native
and zero interpreted instructions. Earlier aiming and teleport experiments are
separate discovery branches and are excluded from these progression totals.
The selected route uses 9 verified current-HP refills,
a boss-HP reduction from 233 to 9, and a second reduction from 7 to 3 at an
independently verified successful hit. Ordinary attacks execute the lethal
hit and the original death and reward logic.

The toolkit upgrades to public `1c765dcd96923e806bf8009245d8fe4d1e16c402` with ABI29,
118 source files and source SHA256 `17eb1bb582ffbaf1ae9b338e05e5218a1e370c117eb4a08208f0ee49ea87fa10`.
It builds a fresh checkpoint lineage and preserves all 50 retained roles,
including the prior natural Game Over branch. Original-program interpreter
checks match full RAM, guest pixels, digital PCM, literal controls and edits,
and exact source retirements. The paced 120-frame defeat-sequence overlap
confirms fresh nonzero PCM accepted by SDL. All 567 consumer
and 338 affected Python checks pass. The focused
C++ disc-origin, desktop and TCP suites also pass.

Bulk overlay discovery uses 256 authenticated roots from the paused boss RAM.
It derives 1,681 static identities, including 78 absent from the prior module,
without advancing or writing the guest. The new mixed module emits
68,387 identities. The verified route union witnesses
65,396; 2,991 compiled identities remain unexercised, including the
78 declared-only identities. The analysis retains 2,692 explicit frontiers.
Returns, possible code writes and unknown mappings remain conservative boundaries.
A wider partitioned root plan is prepared separately. The selected bounded
sweep avoids repeated admission of a larger graph during this qualification.

Disc-origin queries retain original PC, all MPRs, physical bytes and diagnostic
epochs. Restored RAM starts with unknown ancestry. These diagnostics supply
source provenance when known. They do not add execution counts.

The optional new GPU shader probes retain a startup failure caused by unavailable
WinPixEventRuntime.dll. The selected shader-off game route and ordinary SDL
software tests pass. Those new GPU shader presets remain unqualified locally.

## 26 November: native winged-boss combat, Healing Herb and Game Over

Adol lands four points of damage and takes three 16-point hits, reducing his HP
from 52 to 4. Equipping the Healing Herb and pressing Run restores 90/90 HP
in the living branch at frame 160,457. A separate fork from 4 HP takes a fatal
hit and shows Game Over at frame 161,377. Both use ordinary controller inputs.

The living segment retires **42,297,936 native and zero interpreted**
instructions in 1,327 frames, replacing 17,187 fallback retirements. The
separate Game Over fork retires **39,282,912 native and zero interpreted**
instructions in 1,226 frames, replacing 1,654,690 fallback retirements.
All 439 added exact source identities execute across the two branches.

The same-build interpreter matches RAM, guest pixels, PCM, and exact source
counts at 73 recorded cuts. The candidate preserves exact retirements across
46 retained roles. The 120-frame paced boss-room TCP check confirms fresh
nonzero PCM acceptance by SDL. All 567 consumer and 126 affected toolkit tests
pass. The boss remains alive at the living checkpoint.

## 20 November: native castle stairs, Elena and winged boss entrance

Adol climbs from the volcanic corridor to the stone stairs, meets Elena,
waits through the voiced scene, and takes the passage behind the statue.
The winged boss is visible with a full health bar at **frame 159,130**.
Adol enters the encounter at **52/90 HP**.

The 14,691-frame segment retires **456,111,387 native and zero interpreted**
instructions, replacing 2,295,708 fallback retirements. All 2,814 new
exact source identities execute. Two independently verified current-HP refills
occur on the approach. The remainder uses controller input alone, and the
maximum HP rises naturally from 80 to 90.

Same-build interpreter replays agree across 135 cuts for literal inputs and
writes, full RAM, guest pixels, PCM and exact retirements. The candidate
reproduces those results and preserves exact retirements on 34 retained
roles. A separate paced 120-frame TCP replay during Elena's dialogue confirms
fresh nonzero PCM acceptance by SDL. All 567 consumer and 126
affected toolkit tests pass.

## 20 November: native Stone Idol and lava bridge

Adol advances to the lava shore and automatically raises the Stone Idol. The
bridge forms in stages and control returns when the lava finishes solidifying.
Adol crosses the bridge, fights through the far corridor, and reaches the next
room at **frame 144,439** with **60/80 HP**. The castle staircase and Elena
remain beyond the qualified checkpoint.

The 3,852-frame segment retires **123,032,643 native and zero interpreted**
instructions. All 993 added exact source identities execute, replacing
1,390,916 previous fallback retirements. There are 17 independently
verified current-HP refills on the approach and far-side corridors. The item
activation, bridge animation, and crossing use ordinary controller inputs.

The same-build interpreter agrees across 74 cuts for literal controller and
write effects, full RAM, guest pixels, PCM, and exact source counts. The rebuilt
candidate reproduces the route and preserves exact retirements across 29
retained roles. A separate paced 120-frame TCP check confirms fresh nonzero
PCM acceptance by SDL. All 567 consumer and 126 affected toolkit
tests pass.

## 20 November: native climb and exit from the volcano cavern

Adol uses the pointed rock in the middle of the cavern to reach the upper
east bank. The route climbs the bank and loads the next volcanic room at
**frame 140,587**, with **60/80 HP**. The continuation uses ordinary
controller inputs. Its origin is the earlier assisted return-slope checkpoint.

The new module adds **139 exercised source identities**. The **1,154-frame**
continuation retires **36,722,963 native / zero interpreted**, converting all
**4,447** prior interpreter retirements. The linked checkpoint contains
**4,278,635,157 native / zero interpreted** instructions. The union of
verified routes exercises 60,861 of 63,813 compiled
identities.

Same-build interpreter replays agree across 45 observed cuts for full RAM,
guest pixels, PCM, and exact source counts. The candidate replay also matches
those cuts and preserves exact per-source retirements across 25 retained
roles. The fresh 120-frame TCP device check passed with nonzero PCM accepted
by SDL. All 567 consumer and 126 affected toolkit tests passed.

Separate assisted exploration reached the lava lake. The Stone Idol bridge
sequence is farther than the qualified exit checkpoint.

## 20 November: native return through the volcano

Adol crosses the flame corridor after collecting the Stone Idol and reaches
the volcanic return slope. The linked checkpoint advances 2,928 frames to
frame 139,433. The final section of the climb and the exit toward the pit
remain open, and the next boss is still ahead.

The rebuilt module adds 23 source identities, all exercised in this route.
The new section runs **93,613,082 native instructions with zero fallback**,
converting all 1,264 interpreter retirements measured in the selected prior
build. It starts with 240 frames of ordinary controls and includes 18
verified living current-HP refills farther into the route. The selected
checkpoint records **4,241,912,194 total native and zero interpreted**
instructions along its linked lineage.

Same-build interpreter checks on the prior module matched the route's controls,
CPU, full RAM, guest frames, PCM and source counts. The new build reproduced
the actual control and write requests, their RAM effects, and exact source
counts. Guest frames and digital audio matched at the recorded cuts. Fresh
cold and checkpoint replays of the retained routes also passed. A
separate paced TCP smoke check confirmed fresh audio reached the SDL device.

Later exploration reached a higher shelf and recorded more fallback for
follow-up. The shelf still needs native qualification. The 567 consumer tests
and 126 affected toolkit tests passed.

## 20 November: presentation readiness and remaster direction

The selected ABI29 revision still matches the latest public toolkit main.
Eight read-only own-build TCP forks exercise integer, fractional square-pixel,
4:3 and 16:9 output, plus Sharp, CRT, Smooth and LCD shaders. Every 60-frame
fork retires **1,838,044 native / zero interpreted** instructions without new
memory writes. Whole ending checkpoints, guest RAM, guest pixels and digital
PCM match across all eight runs. Completed SDL-present captures are distinct.
Raw journal audits validate the actual steps, source counts, checkpoint ACKs
and clean process exits. Visual inspection confirms rendered gameplay output.
This is a bounded presentation readiness check, not additional story progress,
coverage, an independent shader-math/backend matrix or whole-game qualification.

The [remaster direction](REMASTER_DIRECTION.md) records the intended polished
native PC experience. The current Ys III view remains original-size game content;
16:9 display mode stretches it. True widescreen needs a game-specific renderer,
camera/room rules and HUD placement using the existing shared callback interface.
A unified options interface and persistent saves also remain implementation work.
Manual Play defaults and the qualified native build are unchanged. No confirmed
shared-tool defect required an upstream issue or chat message.

## 20 November: ABI29 history migration and native boss traversal

The selected toolkit is public revision `6a4c547aec434c504e90092262b2ee66fcba3998`
(111 source files). Official history-v2 preparation and feedback preserve the
original histories and all 59,258 prior keys, adding 4,393 genuine source identities.
All additions execute natively; the 63,651-key module has 48 shared C++ units and
46,798 translated bodies. The actual history capacity is 1,048,576; runtime
captures use 262,144. No legacy inline size limit was raised or history pruned.

The player-facing milestone remains the volcano snake's defeat and Stone Idol.
The fresh own-build lineage now reaches frame 136,505 with **4,148,299,112 native /
zero interpreted**, converting the former 8,691,740 interpreted retirements.
It starts from the cold route's own Town checkpoint at 100,214, then replays the
original verified continuation and assists. It is not a single-process cold
136,505-frame run. The independent cold 104,745-frame route and retained forward
114,813-frame route also pass, at 3,209,517,525 and 3,527,737,024 native / zero
interpreted respectively. Overlapping branches are excluded from route totals.
The native witness union is 60,693 keys; 2,958 compiled keys remain unexercised.
No next boss or campaign completion is claimed.

Separate raw TCP audits compare literal controls and expected-byte assists,
original PC/all MPR/source identity, CPU timing, full RAM at every write, recorded
RAM/image checkpoints, guest PCM and exact per-key tier promotion. Old sparse
RAM observations are not relabeled as complete snapshots. ABI28 opaque machine
serialization is not guessed into ABI29. Two fresh 60-frame native forks and a
same-build interpreter fork instead establish strict whole CORE/HOST parity,
except four tier counters; the guard remains strict. RAM, pixels, PCM and source
counts match. Fresh paced reward/frontier runs confirm nonzero SDL acceptance
and zero observed active drops. These are internal digital and device checks,
not independent console, analog or listening evidence.

All 567 consumer tests pass. The affected upstream checks pass: 126 Python tests, 75 C++ suites and 12
fresh-process PSG cases. The full upstream Python suite was not rerun. Original
local harness preflight/import and metadata mistakes remain recorded separately;
no confirmed shared-tool defect required upstream contact. New presentation,
rewind and captured-Q features are not qualified by this migration. The owner
media retains synthesized default Q and the selected `nec-invalid` unknown-CD policy.

Earlier dated sections below describe their original selected builds and limits.
The ABI29 history workflow supersedes their inline-profile composition blocker.

## 9 November: historical artifact cleanup

The local project was reduced from **53.1 GiB to 3.03 GiB**, removing about
**50 GiB**. Obsolete executable copies, generated build output and unneeded older
run data were deleted. Nothing was moved to the Desktop or another folder.
The current and one prior qualified build remain ready to use, together with
required source ancestry and the separate toolkit observer fixture.

Required closed verification evidence occupies about **640 MiB compressed**
inside the private project directory. Each retained original path and SHA256 is
indexed; every archive entry was read back before loose copies were removed.
The unchanged current 5,450-file proof, prior 4,372-file proof and 368-file
observer proof all verify across loose and archived bytes. Historical summaries
remain, but older unreferenced raw runs were retired and are not currently
replayable qualifications.

Play and Native Files readiness pass with the same selected executable and
module. No game/runtime contract changed and no campaign replay was needed.
All **567 consumer tests** pass, including nine new evidence-tool tests covering
exact restoration, verification without extraction, changed data, duplicate or
nonfinite JSON, path escapes and refusal to overwrite existing files. The root
cleanup CMD now explicitly states that it handles compiler intermediates;
historical evidence retention is a separate operation.

## 8 November: post-reward native coverage

Play selects the rebuilt **59,258-key** C51 ABI28 module. It preserves all 59,249
prior identities and adds nine from two genuine, disjoint one-frame capture
windows. The official capture gate records the second window's actual start;
no synthetic capture merging, discarded history or raised size limit is used.
The composed profile is 134,178,925 bytes, 38,803 below the unchanged 128 MiB
limit. Stable emission remains 947 C++ units, one header and 83 MPR contexts.

The new executable passes its own full retained reset (**104,745 frames /
3,209,517,525 native / zero interpreted**) and all fourteen forward windows
through **114,813 / 3,527,737,024 native / zero interpreted**. The separate
auxiliary branch stays excluded from forward totals. Both assisted boss windows
again pass at **54,081,800 native / zero new interpreted** over 1,764 frames.
The post-reward 48-frame return window passes at **1,577,731 native / zero new
interpreted**, converting all nine prior interpreted retirements with exact
PC/all-MPR/physical-address/encoded-byte key counts. All non-tier CORE/HOST bytes,
CPU timing, complete RAM and images match the original route.
The native witness union is **54,844 keys**; 4,414 compiled identities remain
unexercised. Mixed traversal and repeat/audio forks remain outside that union.

The own-build checkpoint at frame **136,505** retains **8,691,740 imported
interpreted** retirements from the mixed prefix. It is a post-reward checkpoint,
not an all-native campaign. Two fresh 60-frame checkpoint branches pass whole
immediate/continued checkpoint, CORE/HOST, RAM, pixels, source-count and PCM checks.
Separate paced 120-frame frontier and reward-popup checks pass, with zero observed
active drops and fresh nonzero PCM accepted by SDL beyond imported pending audio.
The reward check retires **3,767,954 native / zero new interpreted**.
It explicitly checks the one known negative FF response, with no accepted unknown
commands. The original post-reward audio failure remains failed; this is a new
qualified build and separately audited run. Original-probe source counts,
non-tier CORE/HOST, full RAM and guest PCM/WAV match; that failed probe did not
produce a final screenshot.

Assisted discovery returned from the flame corridor to a ledge. Two deaths and
unstable vertical-position experiments remain separate from the qualified route;
no next boss or successful ledge traversal is claimed. Original-reference field
mapping and current 80/80 HP/context evidence support the narrowly reviewed living
current-HP refill to 60. Maximum HP, quest, item, EXP, program and boss bytes are
untouched. A read-only control probe confirms button I jumps and button II attacks.
The unused alternative Chester generated profile/C++ output was retired while
preserving original captures, receipts and exact regeneration instructions.
Guarded compiler cleanup retains qualified packages and replayable evidence.

The consumer's **558 tests** and **72 affected frozen-toolkit tests** pass without
skips. The reviewed public toolkit media update is
[`eb89a37`](https://github.com/rages4calm/pcenginerecomp/commit/eb89a37a9ae52c64bc01b0d9c0ff9a25b9c6d505);
its CHD bounds work does not change this selected C51 runtime or emitter.

A separate unselected ABI29 fixture tests the new software bus observer at
frozen producer `0222955`,
using the verified canonical committed-source digest. Observed/unobserved cold
0-to-1 runs each retire 19,632 native instructions; own-checkpoint 1-to-2 runs
retire 27,780 natively or 27,780 through same-executable reference mode. Tracing
preserves whole checkpoints, CORE/HOST, RAM, pixels and guest PCM. Native/reference
comparison changes only four tier counters; guards and remaining machine state
stay exact. Resume WAV bytes match. Each trace is a complete **256-call prefix**,
with 15,932 cold data accesses or 84 resume data accesses. Native/reference resume
traces match exactly. These are bounded software-callback observations, not
full-frame electrical bus, hardware, listening or campaign qualification. Results
were reported upstream; Play retains C51. Harness and source-pin refusals are
preserved separately.

## 8 November: native volcano boss qualification

Play now selects the rebuilt **59,249-key** official C51 ABI28 module. It retains
all 58,041 prior identities and adds **1,208**, every one witnessed executing
natively in the boss encounter. Stable emission remains 947 C++ units, one header
and 83 MPR contexts, with zero unsupported or excluded observations.

The new executable passes its own **104,745-frame reset / 3,209,517,525 native /
zero interpreted** route and all retained checkpoint windows through **114,813 /
3,527,737,024 native / zero interpreted**. The separate auxiliary branch remains
excluded from forward totals. The complete native witness union, including the
two boss windows, is **54,835 keys**; 4,414 compiled keys remain unexercised.

From its own town checkpoint, the new build replays the actual assisted route
through the Small Shield chest, Chester's pit sequence and the volcano. Every
stage matches original CPU timing, all eight MPRs, fetched source, complete RAM,
pixels and all non-tier CORE/HOST bytes. This prefix remains mixed execution.
The subsequent **300 + 1,464 boss frames** retire **54,081,800 native / zero new
interpreted** instructions, converting **2,887,781** prior interpreted retirements
with exact full-source-key counts. The snake disappears and the named **Stone
Idol** popup appears at frame **136,384**, HP/max HP **80/80**. Its lifetime counters
are **4,135,808,556 native / 8,691,740 interpreted**; imported prefix fallback is
explicitly retained. Ten verified living-current-HP refills occur in the two boss
windows. Boss HP, maximum HP, EXP, gold, items, quest and program bytes are untouched.

Two fresh 60-frame attack branches each retire **1,861,027 native / zero new
interpreted** instructions, matching whole immediate and continued checkpoint
files, CORE/HOST, RAM, pixels, per-key counts and guest PCM hashes. Separate paced
120-frame checks cover the retained frontier and the active boss encounter with
fresh nonzero PCM accepted by SDL and zero observed active drops. Imported PCM,
planned pause clearing and shutdown tails are accounted separately. These forks
are excluded from route totals. A separate offline process audits actual raw TCP
steps, expected-byte writes, decoder/file/ACK joins and complete encoded tier
conservation. No new independent-console, hardware or listening claim is made.

Two harness failures remain preserved: a retained test's preflight encountered an
unfinished concurrent capture, and the first completed native boss run's post-run
checker passed a string where its API requires a Path. The former resumed from
the last passed checkpoint after source guests closed; only the short boss window
was repeated for the latter. The corrected runs and their separate audits pass.
The earlier post-reward audio probe failure described below also stays failed.

The consumer's **558 tests** and **72 affected frozen-toolkit tests** pass without
skips. The latest reviewed toolkit main is
[`8355fa6`](https://github.com/rages4calm/pcenginerecomp/commit/8355fa64543c0e338b74a2eaa6cd4e25c054592f):
its diagnostic case parser changes no runtime, emitter or ABI semantics. The
consumer retains its verified C51 pin. The unchanged profile-size limit still
blocks a combined broader traversal module; the focused report remains upstream.
Next work starts from the living own-build Stone Idol checkpoint. Existing HP
assists admit maximum 60/70 only; maximum 80 and the new raw context need a new
review before any further assist. Post-reward exploratory audio has nine
uncompiled source variants, outside the qualified windows. This is a bounded
assisted encounter, not all boss behavior, death paths or campaign completion.

## 8 November: volcano boss and Stone Idol

Assisted discovery continues from the living blue-curtain checkpoint. Chester's
capture and pit sequence completes, followed by the volcano traversal, descent
and flame-arc rooms. The snake boss is defeated: its displayed health empties,
the enemy disappears, and settled EXP changes from 2,024 to 3,024 and gold from
1,902 to 2,902. The named **Stone Idol** reward popup is visible in the living
own-build checkpoint at frame **136,384**, with HP/max HP **80/80**.

| Actual new work | Native / interpreted retirements |
| --- | --- |
| Chester sequence, 4,338 frames | 136,981,296 / 1,439,963 |
| Two boss windows, 300 + 1,464 frames | 51,194,019 / 2,887,781 |
| Complete discovery continuation, 10,110 frames | 312,753,034 / 8,370,343 |

These are mixed-tier discovery counts, excluded from the selected native-only
route below. The continuation uses 25 verified one-byte living-HP refills;
item, equipment, boss HP, quest, EXP, gold, maximum HP and program bytes are
untouched. Combat naturally raises maximum HP from 60 to 70; the existing policy
refuses a refill when that change occurs. The refusal stays failed. A new child
imports the actual living checkpoint saved before the rejected write. A narrowed
policy admits the observed maximum of 70 while retaining a refill target of 60.
The boss reward naturally raises maximum HP to 80 and restores living HP.

An independent offline audit checks complete encoded source/window conservation,
paired actual TCP journals and unchanged frozen inputs for every discovery
window, including the retained failed write-refusal episode. It verifies all
actual writes target only the current-HP byte and that none of its four physical
aliases appears in executed code. This is internal source and transport evidence;
there is no new independent-console, hardware or campaign qualification.

The post-reward paced TCP run advances **120 frames / 3,756,698 native /
11,256 interpreted** retirements. Its original probe **fails** because it requires
unchanged unknown-CD counters and observes one additional `$FF` command. That
command receives the configured `nec-invalid` response; accepted unknown-command
responses remain zero. A separate offline audit of the completed run passes
raw request/poll/checkpoint/source joins and digital-audio delivery: **88,456**
generated PCM frames, fresh accepted lower bound **88,012**, fresh nonzero
accepted lower bound **44,061**, and zero observed active drops. The planned pause
clears 407 frames; 37 pending shutdown frames are accounted for separately.
The failed probe is preserved. This does not implement or hardware-qualify an
unknown command, establish listening quality or qualify native-only execution.

Native preparation also advances. A narrower original Chester capture fits the
unchanged composer limit: **59,274 full identities**, preserving all 58,041 prior
identities and adding **1,233**, in a **133,596,029-byte** profile. Official stable
emission produces 947 C++ units with zero excluded or unsupported observations;
the generated artifact hashes pass review. This module is **emitted, uncompiled,
unexecuted and unselected**. No new native execution gain is claimed.

A separate genuine continuous town-to-Alcaino source episode advances 17,116
frames / 474,753,655 native / 5,752 interpreted instructions without developer
writes. Its entire endpoint checkpoint file, complete RAM and PNG match the
original contemporaneous cut exactly. That capture still exceeds the official
128 MiB profile serialization limit. Both the refusal and narrower success are
reported upstream; no synthetic history merge, pruning, raised bound or weakened
MPR guard is used. History bundles remain a queued toolkit feature.

At the discovery stage, the reviewed toolkit revision was
[`45c243b`](https://github.com/rages4calm/pcenginerecomp/commit/45c243bab3d847bfb92a683bce61390dc3ef6709).
Its additions are CPU vector diagnostics; runtime/emitter/ABI semantics remain
unchanged. The consumer pin remains C51 ABI28. The narrower boss alternative is
now compiled and qualified as described above; this Chester module stays unselected.

## Progression correction

Named inventory checks in the selected native build and the retained original
reference both show Roy's Pendant already owned at the frame 114,813 checkpoint.
The blue cavern and pendant chest are in **Tigre Mine**, not Alcaino. Earlier
Alcaino, ruins and waterfall labels for the post-lodge route were mistaken;
those historical narrative labels do not establish progression to those areas.
The retained instruction, checkpoint, RAM, image and audio measurements keep
their original scope and values. This correction does not imply a new pendant
reward or an Alcaino boss defeat.

A separate read-only replay from the selected build's own mine-boss checkpoint
returns to town in 15,976 frames: **502,785,218 native / zero interpreted**.
It matches 43 settled source CPU/device statuses, 17 RGB observations and
14 complete RAM observations. This is a checkpoint navigation check, excluded
from the selected forward totals; it is not a new full native qualification.

## New Alcaino discovery: Small Shield acquired

A separate assisted discovery route now enters the actual lodge, completes the
Dogi/Elena scene, selects the named **ALCAINO** destination and traverses its
exterior, jungle and stair rooms. The named chest popup confirms **Small Shield**
acquisition at frame 123,300; a living own-build checkpoint is saved at 123,318.
The 102-frame pickup window retires **3,074,682 native / 81,082 interpreted**
instructions, with no developer writes in that window. Earlier traversal uses
verified living-HP refills and a referenced, paired horizontal-position edit.
The Small Shield is subsequently selected through the equipment menu; the
status screen confirms DEF 40 to 50. No equipment, item, quest, experience,
maximum-HP or program bytes were edited.
The route returns upstairs and reaches the blue-curtain room at frame 126,274,
with a living own-build checkpoint. This is assisted discovery, excluded from
the selected native route below.

A fresh 120-frame paced TCP/audio fork after the reward retires **3,594,477 native
/ 159,341 interpreted** instructions. It generates 88,456 PCM frames, with a
fresh nonzero device-acceptance lower bound of 88,165 frames and zero observed
active drops. The planned pause clears 288 frames; three pending shutdown frames
are accounted for separately. This verifies bounded digital audio delivery,
without a listening, hardware, native-only or campaign claim. The next Alcaino
boss remains unverified.

A second paced TCP/audio fork at the blue-curtain checkpoint passes 120 frames:
**3,912,767 native / 5,273 interpreted**, 88,456 generated PCM frames and a fresh
nonzero device-acceptance lower bound of 85,064 frames. Observed active drops
remain zero; 687 planned-pause frames and 24 shutdown-pending frames are separate.
It does not advance the saved discovery parent or qualify the cut-scene or boss.

The first lodge/map/Alcaino capture composition discovers 179 additional full
source identities but exceeds the official 128 MiB serialized-profile limit.
The refusal is retained and reported upstream; no history pruning, private
limit increase or weakened MPR guards were used. Further discovery remains
captured privately rather than being presented as newly qualified native code.
RomAtlas-style analysis of authenticated banked snapshots helped locate the
actual stair cells; static analysis is not execution coverage.

The latest reviewed toolkit adds opt-in checkpoint reference execution at
[ABI29](https://github.com/rages4calm/pcenginerecomp/commit/81b5c231e452c6879d58585c8863012e438f1d55).
An isolated, unselected consumer build passed a bounded intro fixture upstream:
3002 native boot frames and two 120-frame own-checkpoint branches, with
3,204,842 retirements each in native versus interpreter execution. The branches
match complete CPU/device state with only declared execution counters treated
separately, all 188 encoded source counts, RAM, pixels and captured PCM. Fresh
nonzero SDL delivery was also checked. This is an internal bounded comparison;
it is not independent-console evidence, a selected ABI29 migration or Alcaino
qualification. Play continues to use the qualified ABI28 build.

## Selected ABI28: two new native variants and Tigre cavern traversal

The new selected build keeps toolkit `cd5bff67b323098979345f76d5b87075fc628e72`,
ABI28, source84 SHA256
`16679df8f6758cbac67e97dc2a3cb20d327ee80631e3cce25601dc0672b0734a`.
CD timing is `fixed`; unknown-CD policy is `nec-invalid`. This is an official
additive composition, emission and rebuilt executable, with its own fresh reset
and checkpoint lineage. No old-build checkpoint was imported.

| Actual verification | Result |
| --- | --- |
| Fresh reset | 104,745 frames; 3,209,517,525 native / zero interpreted |
| Fourteen forward checkpoint windows | 432 / 2,232 / 960 / 1,716 / 504 / 678 / 522 / 336 / 342 / 288 / 336 / 960 / 330 / 432 frames |
| Forward endpoint | 114,813 frames; 3,527,737,024 native / zero interpreted |
| Newly compiled identities | Two additions; both execute once natively in the auxiliary test |
| Official module | 58,041 identities; all 58,039 prior keys retained; 83 MPR contexts; 947 C++ units and one header |
| Executed identities | 53,621 forward; 53,623 including the auxiliary test; 4,418 compiled keys unexercised |
| Retained keys newly exercised | Five |
| New forward progress | 762 frames; 23,767,693 native / zero interpreted; no new developer writes |
| Separate auxiliary branch | 546 frames; 17,139,991 native / zero interpreted; two prior fallback retirements converted |
| Fresh checkpoint repeat | Both 60-frame branches: 1,869,682 native / zero interpreted; complete immediate/continued files, CORE/HOST/RAM/pixels/per-key counts equal |
| Fresh paced audio | 120 frames; 3,739,261 native / zero interpreted; fresh nonzero PCM accepted by SDL |

The forward route follows the stairs into the next cavern room and its combat
and treasure-chest area. The pendant was already owned; the separate Alcaino
discovery above is excluded from this native qualification. Its next boss remains unverified.
Mine/wizard/boss/town/lodge milestones remain from earlier assisted verification.
The canonical route retains 315 validated data edits, with no new forward writes.

The auxiliary test restores the new executable's own checkpoint at frame 114,051.
It does not become a parent of the forward continuation and is excluded from
forward frames and lifetime instruction totals. Its source receipt retains its
original two interpreted instructions; new native execution is proved separately.
All 16 captures contribute to the explicitly labeled qualified test union.

Audio accounts for 6 imported + 88,456 new = 88,446 submitted + 16 pending frames.
Fresh accepted and fresh nonzero lower bounds are 87,753 frames. Observed active
drops are zero; planned pause clearing and shutdown draining remain separate.
No listening or hardware qualification is claimed.

Other exploratory forks preserve nine additional uncompiled variants, with their
own original-source comparisons and verified HP assists. They are excluded from
the selected native route, its counts and qualification. The current profile
selects 260,565 of 270,232 original contributions within unchanged public limits.
Source84 producer and historical source82 decoder remain distinct. Original and
failed/refused receipts retain their original status and context.

The new shared gap report and RomAtlas structural checks support future discovery;
catalog membership and static boundaries are separate from execution evidence.
Captured-Q development remains ABI29 and is not selected. This disc declares no
captured subchannels. Owner inputs are read-only; guest saves remain volatile.
The campaign remains unfinished.

# Historical qualification notes

## Prior ABI26: complete retained route, zero interpreter fallback

That qualification selected the verified ABI26 package at
`1be93679c3318c667f97f55cb37af625a86ad875` (79 source files,
SHA256 `d17bdc9159b53b00144a388ebe45a6f7e5e7c5767b7de1989df0e50db24e213c`).
The separate semantic-step helper is pinned at
`929dcc3b9affe3af70eeaa49c6091baceb1bf056`; its published release changes no
runtime/compiler semantics. The previous qualified ABI18 package is retained.

| Actual qualification | Result |
| --- | --- |
| Complete fresh reset route | 102,802 frames; 3,122,661,937 native / zero interpreted |
| Same ABI26 discovery baseline | 3,122,658,504 native / 3,433 interpreted |
| Per-key conversion | All 54,610 executed PC/MPR/physical/byte identities conserve total hits; 3,433 retirements promoted, including 68 block instructions |
| Official composed module | 57,752 identities; all 57,545 old keys retained; 207 new keys compiled and executed |
| Compiled keys not exercised here | 3,142 retained keys; no execution claim for them |
| Emission | 83 contexts; 943 stable translation units + one header; zero unsupported/excluded observations |
| Semantic protocol | 5,257 exact step endpoints; 94,286 sealed records; timing-dependent progress polls retained separately |
| Render/state evidence | 535 exact guest images, strict settled statuses and raw RAM/source/device/audio comparisons |
| Assisted transactions | 300 single-attempt literal data writes with complete RAM and typed effects |
| Same-build checkpoint suffixes | 60 fresh frames each; 1,851,616 native / zero interpreted; complete immediate and continued file/core equality |
| Paced audio suffix | 120 fresh frames; 3,703,226 native / zero interpreted; at least 87,720 fresh frames accepted by SDL beyond imported PCM |
| Digital audio endpoint | 75,779,095 frames; PCM hash 6699622511181680977; synthesis loss zero |

The route includes actual miner dialogue, deeper-boss combat/defeat and +600
EXP/+600 gold, lodge return, Alcaino first-room combat and the next diagonal
stair room. All 33 case boundaries close, but only six historical case rules
are nonempty; labels alone are not outcome proof. Separate reviewed images and
bound RAM/controller trajectories establish the later scenes. In the stable
stair room, Down moves (84,20) to (108,44), Up moves to (104,40), and Down to
(116,52), with camera (-16,0), actor0 and maximum60. This proves down/up
movement, not a return to the staircase top. Raw HP is60 while the HUD remains
030 at the endpoint.

The early state-aware prefix and four reviewed ordinary-control overrides
plus bounded navigation/menu/reward inputs differ from the old ABI18 recipe.
The remaining 2,016 inherited requests and the 234-frame tail are retained.
Total length is 791 frames beyond the old 102,011-frame qualification. Exact
same-control conservation is between the new ABI26 discovery and candidate;
no identical cross-ABI positions, rewards, pixels or timing are claimed.

Four original captures are composed without relabeling ABI/checkpoint origins.
The profile's overlapping historical totals are not one execution. All new
execution counts come from the fresh reset capture and per-key comparison.
Sixteen cross-module checkpoint cores match after only five explicitly proved
tier-counter conversions; fingerprints/files remain distinct. Fresh same-build
restores additionally match whole files and complete cores without projection.

Full-route fast-forward audio remains muted. A separate paced-device probe
shows zero active drops and new nonzero PCM accepted beyond39 imported frames.
Its planned pause clears729 queued presentation frames; shutdown separately
drains/drops seven pending frames. The exact generated/submitted/pending queue
equation holds. An earlier overstrict zero-drop probe remains failed; it was
not relabeled. Two auxiliary receipt prose/identity errors have explicit
hash-bound corrections with original receipts and executed sources retained.
These are metadata corrections, not new gameplay execution.

Full campaign, listening, hardware/analog parity and cross-process game saves
remain unfinished. The `gear-good` unknown-CD compatibility condition remains
visible. No program/quest/item/equipped-weapon/STR bytes were edited. Owner media
is read-only and BRAM is an explicitly blank, volatile seed.

## Separate ABI27 CD-policy candidate: bounded retail checks

The candidate uses `d71add52a88ab18084ecd3ea856b9b4df80a7469`, ABI27 / source80,
SHA256 `7c2771ff590fcd2cdfdfd51e71c8a34aab2a6a86b48d275d6071b8832647e8c4`.
All 57,752 retained identities are officially composed, re-emitted and compiled;
original capture ABI/checkpoint labels remain unchanged. This bounded cohort
executes 6,816 distinct source identities, all from that compiled catalogue.
It does not qualify the full ABI27 route or change the selected ABI26 package.

Closed-route characterization found 27 uses of the BIOS `$FF`
bus-resynchronization byte. The legacy profile accepts one byte with GOOD.
The new opt-in `nec-invalid` profile receives a complete group-framed command
and supplies CHECK CONDITION / illegal-request sense. These are distinct explicit
policies; neither implements an unknown operation or establishes hardware parity.

| Actual new ABI27 evidence | Result |
| --- | --- |
| Each policy's unassisted cold prefix | 4,204 frames; 115,734,126 native / zero interpreted; no unknown attempt yet |
| NEC direct continuation | 60 fresh frames; 1,749,499 native / zero interpreted |
| NEC own-checkpoint continuation | 12 fresh frames; 423,360 native / zero interpreted |
| Actual NEC response / caller | One ten-byte invalid command, zero accepted GOOD responses; BIOS proceeds to a real sector read |
| Legacy direct / restored suffixes | 1,751,039 / 424,900 native, zero interpreted; all per-key hits match the retained ABI26 captures |
| Same-build checkpoint files | Complete immediate and continued bytes match separately for both policies |
| Paced NEC suffix | 120 fresh frames; 3,689,416 native / zero interpreted |
| Fresh device audio | At least 87,759 new PCM frames accepted by SDL, including at least 7,896 new nonzero frames |
| Audio loss accounting | Zero active drops; 696 planned pause-tail frames and two shutdown frames counted separately |
| Consumer checks | 550 passed; ten focused pre-command guards and eight audio-phase checks also passed |
| Shared frozen release checks | 1,478 Python tests without skips, 66 C++ suites and 12 fresh-process audio checkpoint cases passed |

All candidate hosts exit naturally with code zero. No development RAM writes,
program edits, cross-policy or cross-ABI checkpoint imports were used. The older
strict-policy baseline deliberately faults at the first unknown byte with exit
code 3; its closed
forensic journals remain distinct from successful routes. New closed journals
have verified lossless archives with originals retained. NEC and legacy timing
and instruction totals differ; no cross-policy numeric parity is claimed.
Full campaign, ABI27 full-route, listening and hardware qualification remain open.
Cleanup also recognizes numbered candidate build folders, with synthetic checks
that protected objects, executables and similarly named backup folders survive.

## Historical diagnostic adoption before full migration

At that stage, the diagnostic-only toolkit pin was `1be93679c3318c667f97f55cb37af625a86ad875`,
ABI26 / source79. It was separate from the then-selected ABI18 runtime and the
retained ABI26 gameplay executable. Exact Git bytes and six helper hashes are
checked before use. Helpers execute from verified source bytes, with cached
modules, mixed origins and bytecode substitution refused.

The new consumer adapter made one freshly authorized living-HP data CAS on
an isolated fork of the closed discovery checkpoint. Complete original and
retained full-reset source captures plus the fresh checkpoint-window origin
bind the footprint. Every submitted backing alias and current fetched byte is
excluded before sending. Fresh full RAM, expected bytes, title policy, source
clock and overflow guards precede durable intent; failures consume the
capability, and uncertain delivery is never retried. The typed upstream
relation admits the exact declared debug counters and seven observed fetched
generation deltas. Other aliases' bank deltas remain predictions.

| New bounded evidence | Result |
| --- | --- |
| Imported assisted prefix | 69,891 frames; 2,117,569,044 native / 614 interpreted; remains unqualified |
| Writer and fresh-restorer suffix, each | 60 neutral frames; 1,951,472 native / zero interpreted; 21,536,028 ticks |
| Endpoint | Frame 69,951; living HP40 / read-only maximum40 |
| Checkpoint equality | Complete immediate round-trip and continued file/core bytes match |
| Digital audio | Equal endpoint PCM hash; 44,220 new mixed nonzero frames; synthesis loss zero |
| Closure | Both owned hosts quit naturally with exit zero; clients and streams closed |
| New closed journals | 381 writer / 271 restorer request-reply pairs; gzip streaming audits pass |
| Diagnostic helper checks | 76 affected upstream tests passed, zero skips |
| Consumer checks | 547 tests passed, including 24 new authored adoption tests; zero skips |

Fast-forward SDL output remains muted; this is digital audio evidence, not
listening parity. Supplemental archive manifests bind raw journal hashes and
separate gzip container hashes. Originals and historical receipts are retained.
The old failed preflight remains failed historical evidence; it was not retried
or relabeled. A new full discovery route and fresh composed-native replay are
still required at that stage. No game module, selected runtime, owner media,
installed save, launcher or campaign milestone changed in this diagnostic batch.

## Historical ABI26 progress before this qualification

At this earlier stage, the selected ABI18 pin and 102,011-frame qualification
were unchanged. The then-current ABI26 preview was uncompiled and the full
migration was unqualified; the completed qualification above supersedes it.

| Evidence | Result |
| --- | --- |
| Reviewed composer | `e171b398d02dccdfb3313a7f18b81c7aed3488ae`; 79 source files |
| Affected composer/capture/emission/project checks | 126 passed; zero skips |
| Profile preview | 57,593 identities; original input labels/origins retained; emitted but uncompiled |
| Actual gameplay build | ABI26 `d6b599c9e4d619fe7d81846e84a954e8386f67aa`; 78 source files; 57,545 identities |
| Wizard reward boundary | Frame 64,746; cumulative 1,959,774,497 native / 602 interpreted |
| Actual rewards | EXP 182 to 382; gold 358 to 558; natural HP/maximum 40 |
| Full discovery run | Did not pass; stopped during deeper navigation; natural exit zero |

Actual TCP/audio observations and reviewed images show wizard combat, defeat,
the cleared room and both rewards. Verified HP/movement data assists remain
explicit; combat and reward progression execute the original game code with
ordinary inputs. No item, equipped-weapon, STR or quest flags were written.
These cumulative retirement counts describe the assisted reset prefix, not a
boss-only execution count or native qualification. No same-route native
candidate comparison has passed.

Read-only checkpoint suffix probes bind the exact executable, package, inputs,
module and machine recipe. Imported work remains separate from fresh execution;
these checkpoints do not supply cross-build or full-reset CAS authority.
Ordinary Select/Left/Right controls were separately checked within this
build: actual Equipment/Long Sword images and Status LEVEL4 / STR55 / DEF35
confirm selection. Failed menu/navigation branches remain failed. A maximum-HP
value of 50 alone does not prove the miner dialogue or quest outcome.

The final canonical discovery attempt stopped at frame 69,891 when the
consumer assist preflight refused a RAM write that would change the current
fetched-bank generation. It retired 2,117,569,044 native / 614 interpreted
instructions cumulatively and closed naturally with exit zero. This is a
consumer guard limitation, not an established runtime defect. No source
regeneration or launcher selection followed. Campaign completion, native-qualified ABI26 bosses, reference/hardware
parity, listening and cross-process saves remain unqualified.

## Retained ABI26 gate: shop exit and checkpoint continuation

The new candidate uses the official stable emitter and desktop build on the
reviewed ABI26 toolkit. The existing 57,545 source identities are retained;
943 stable translation units plus one header are compiled. This is a separate
migration candidate; the selected launcher and full Alcaino qualification
remain on ABI18.

| Evidence | Result |
| --- | --- |
| Fresh reset route | 23,311 frames; 674,792,529 native / 25 interpreted |
| Complete original-source capture | 39,222 identities; zero loss |
| New fallback source identities | 23 identities / all 25 interpreted retirements |
| Previously compiled identities falling back | Zero |
| Exact-build checkpoint prefix | 22,570 frames; 652,223,627 native / 14 interpreted imported |
| Fresh checkpoint suffix | 741 frames; 22,568,902 native / 11 interpreted |
| Suffix replay wall time | 13.67 seconds; natural exit zero |
| New suffix capture | 11,809 identities; zero loss; imported origin preserved |
| Digital audio endpoint | 17,183,386 frames / hash 15827572198103811262 / synthesis loss zero |
| Affected upstream checks | 93 passed / zero skips |

Actual images show the shop interior, outdoor doorway and Tigre Mine warning
dialogue. Source-backed guest controller samples prove Right, Up, neutral and
Right consumption. Both processes close naturally with no forced cleanup or
RAM writes. Streaming wire audits show all 9,809 reset and 1,683 continuation
requests paired, with no failures or unanswered requests.

Checkpoint import preserves the exact encoded machine payload; the doorway
payload also matches after continuation. All three images match byte for byte.
Reported guest state and digital PCM match at the same boundaries. Across
processes, checkpoint telemetry, fresh WAV markers and recreated SDL presentation
are recorded separately; each process's paused-observation pairs stay strict.
The new WAV is a capped suffix window with 28 imported pending PCM frames.
Unthrottled SDL presentation is muted, so this establishes digital synthesis,
not listening parity or real-time playback quality.

At this earlier gate, supported mixed-ABI additive composition was still an
upstream feature gap. The reviewed composer above now addresses that gap while
preserving original capture labels, bytes and checkpoint origins. Its emitted
preview is not an execution receipt or native-gain qualification. Full-route
migration, campaign, hardware and listening qualification remain unfinished.

## Current Alcaino stair-room qualification on ABI18

The assisted route retains all prior progression and first-room combat, then
enters the next diagonal stair room and verifies downward and upward movement.
The independent Geargrafx route confirms those bounded outcomes separately;
its 235 frames and the native route's 234 frames are not timing parity.

| Evidence | Result |
| --- | --- |
| Fresh native replay | 102,011 frames; 3,113,677,066 native / zero interpreted |
| Same-control prior module | 3,113,676,979 native / 87 interpreted |
| Catalogue | 57,545 identities; all 57,523 prior keys retained |
| Additions executed | 22 identities / 87 promoted retirements; none compiled-only |
| Previously compiled code newly exercised | 1 identity / 1 native hit |
| Module | 83 MPR contexts / 278 translation units + 1 header |
| Recipe | 2,184 controls / 4,896 states / 8,049 actions / 2,132 images |
| New interval | 234 frames; 7,159,222 native / zero interpreted |
| Assists | 284 retained transactions plus one living current-HP CAS |
| Visible rewards | EXP 1,280 to 1,324; gold 1,360 to 1,380 |
| Digital audio | 75,196,020 frames / hash 7520645438990754195 / synthesis loss 0 |

Full reset captures are complete and lossless. Every observed original-source key and
retired-hit total, CPU/all-eight-MPR/fetched-source generation, clock, CD/PCM value,
image and capped WAV matches after proved tier conversion. All 22 additions
execute; no previous key is removed and no historical exclusion is repeated.
Fourteen affected shared-PC/full-MPR source-variant groups remain distinct.
No unsupported observed variant remains in this bounded route.

The additional assist changes only living current HP30 to the read-only
maximum60. Full 8 KiB RAM comparisons and paused source/device/clock/PCM/SDL
checks remain strict within each CAS. The four retained plans stay unchanged.
Cross-run HP proofs validate each own call before comparing canonical TCP IDs
and the same indexed, source-proved tier counters. Raw journals are retained.
HUD030 can remain stale; displayed HP60 is not qualified.

Read-only observers persist raw status pairs and seven stat readbacks before
assertions. Their bounded legacy audio-delivery check permits only previously
synthesized presentation data; it does not prove hidden queue contents or all
unreported state. The toolkit's frozen legacy helper separately accepts all
69 discovery pairs: one observed 12-frame delivery and 68 zero deliveries.
The earlier missing AFTER reply supplies no retrospective delta.

The discovery game closed naturally. Its feeder later failed reading the
completed receipt through a small metadata limit; a separate bounded offline
adjudication preserves that failed helper/group status and proves every
control completed. Failed early candidate probes are excluded from coverage.
The final candidate replays the literal recipe, and both its helpers and game
exit zero with no forced cleanup. Reader bounds, watchdog guards and exact
owned-process failure cleanup have dedicated regression checks.

The selected SDK remains ABI18 at
`6935e46ff8aefacf8ea058a385198299c4e2cd5c`. The batch passes 68 affected upstream
capture/emission/project checks. Consumer tests remain 523 cases without skips.
The toolkit revision reviewed for that batch,
`2e203024ae4e03984c8000783d3c762e3855b9a2`, is ABI26; runtime/emitter/project sources
are unchanged from the candidate's pinned toolkit. Its state-aware controls, checkpoints and
wire-journal tools underpin the separate finite migration gate above. That
success does not establish a universal timing repair or a CPU defect.

Direct TCP supervision uses an external 1,200-second host watchdog and
1,500-second group bound; the descriptor's historical 600-second option is
omitted. Offline proof verification has its separate 1,800-second bound.
Unknown-CD `gear-good` remains a compatibility condition. No new boss defeat,
full campaign, reference phase/audio parity, cross-process saves, listening or
hardware qualification follows from this room test.

## Retained first-room Alcaino combat qualification on ABI18

The assisted route retains lodge departure and the Alcaino entrance, then
verifies incoming damage, jumping and sword attacks, increased EXP/gold and
eastward traversal of the first hostile room. Four new current-HP-only assists
were verified independently before native use.

| Evidence | Result |
| --- | --- |
| Fresh native replay | 101,777 frames; 3,106,517,844 native / zero interpreted |
| Same-control prior module | 3,106,510,958 native / 6,886 interpreted |
| Catalogue | 57,523 original identities; all 57,335 prior keys retained |
| Additions actually executed | 188 identities / 6,886 promoted retirements |
| Other newly exercised compiled code | 2 identities / 3 native hits |
| Module | 83 MPR contexts / 278 translation units + 1 header |
| Recipe | 2,114 controls / 4,736 states / 7,890 actions / 2,085 images |
| New interval | 529 frames; 16,530,773 native / zero interpreted |
| Verified assists | 280 retained data-CAS transactions plus 4 current-HP CAS |
| Visible rewards | EXP 1,180 to 1,280; gold 1,300 to 1,360 |
| Digital audio | 75,023,530 frames / hash 983883635080047048 / synthesis loss 0 |

Every actual source-key hit total, settled CPU/all-MPR/source generation,
device clock, CD/PCM value and image matches after source-proved native
promotion. Prefix gain is zero; all 6,886 promotions belong to the new combat
interval. Every added identity executes. Cross-run equality uses the retained
input-status and SDL transport comparison views. No original key is removed,
no historical subtraction repeats, and no new identity is compiled-only.

The four assists use expected-byte native CAS on the living player's current
HP low byte: 5, 30, 35 and 35 become 60. Maximum HP and its high byte remain
read-only. Complete 8 KiB RAM comparisons prove that only that byte changes;
paused CPU/MPR/source/device/clock/PCM and SDL audio-host fields remain equal.
The fresh full-reset capture excludes every mirrored HP and other assist-data
alias from executed source. Native HUD 035 may remain stale after a raw refill
to 60; no displayed-HP60 claim is made.

The original 101,248-frame prefix and all 280 transactions match their retained
qualification. The bounded controller closed the completed 529-frame case with
end-case and finish at its deadline, advancing no extra frames; this was a
recorded automatic closure, not a manual finish. All owned helpers and the game
exited zero. The candidate replays the complete literal recipe.

Independent Geargrafx confirms the bounded functional combat/traversal and
current-HP assist scope. Different starting stats, positions and phases remain
separate. The previous unassisted first-room HP/phase mismatch is unresolved.
No new stairs/room transition, boss defeat, full campaign, cross-process saves,
listening or hardware parity is qualified.

## Prior toolkit review and migration hold

The selected runtime remains ABI18 at
`6935e46ff8aefacf8ea058a385198299c4e2cd5c`. This batch freshly passes 68
upstream capture/emission/project tests; retained native/reference SDK fixtures
keep their original scope. Consumer tests pass 523 cases without skips.

Public toolkit revision `e2e3b2f16d0ee5498556459b79803932fbe458c4` was reviewed.
Its ABI26 audio-domain comparer and bounded state-aware TCP route client are
useful future tools. Separate ABI26 builds/diagnostics did not qualify the
retained frame-based route: the queued VDC profile misses the old shop-exit
transition. The difference appears before any developer writes. Upstream
reproduced a bounded state-aware repair on the retained diagnostic executable;
this is not a complete migration or a diagnosed runtime/hardware defect.
See [upstream state routes](https://github.com/rages4calm/pcenginerecomp/blob/e2e3b2f16d0ee5498556459b79803932fbe458c4/docs/STATE_ROUTES.md).

The ABI26 SDK also encountered repeated Windows cache-publication access-denied
failures in two full suites. Focused passes and a later upstream full pass do
not waive those failed epochs. Managed cache is unused here. Diagnostics and
source epochs remain private; no failed ABI26 capture enters this ABI18 module.

## Retained Alcaino entrance qualification on ABI18

The assisted route leaves the lodge and Sarina, selects Alcaino on the world map and reaches the ruins exterior. The new interval needs no additional assists.

| Evidence | Result |
| --- | --- |
| Fresh native replay | 101,248 frames; 3,089,987,071 native / zero interpreted |
| Same-control prior module | 3,089,059,623 native / 927,448 interpreted |
| Catalogue | 57,335 original identities; all 56,461 previous keys retained |
| Additions actually executed | 874 identities / 927,448 promoted retirements |
| Other newly exercised compiled code | 124 identities / 640 native hits |
| Module | 83 MPR contexts / 277 translation units + 1 header |
| Recipe | 2,017 controls / 4,541 states / 1,988 images |
| New interval | 3,768 frames; 116,067,424 native / zero interpreted |
| Verified assists | 280 retained data-CAS transactions; zero additional |
| Digital audio | 74,633,585 frames / hash 11074858586060174213 / synthesis loss 0 |

Every source hit total, settled CPU/all-MPR/fetched source generation, device
clock, CD/PCM value and image matches. All additions execute; none are compiled
only. Complete lossless original-program captures preserve the historical
temporary identity omission as lineage, with zero recurring subtraction.

Independent Geargrafx confirms lodge departure, map selection and arrival at
the Alcaino ruins exterior. Its stats, timing and position differ;
no new developer writes were needed. That qualification kept HP60 refills disabled and unverified.
The first hostile-room observation ends at native 5/60 HP versus reference 60/60.
Native already shows the room at frame 101,128 while reference is still loading
at its corresponding frame 3,648. The 55 HP drop occurs during the next 120
neutral native frames. The cause and combat parity remain unverified.
Unseen code retains interpreter fallback. Full campaign and cross-process saves remain unfinished. Matching digital PCM does not establish listening or hardware parity.
The selected toolkit remains ABI18; newer upstream ABIs are not selected.

## Retained town and lodge qualification on ABI18

The assisted route returns to Sarina, observes the guard return dialogue, enters the lodge with Dogi and Elena and verifies player control after the scene with opposite-direction inputs. The new interval needs no additional assists.

| Evidence | Result |
| --- | --- |
| Fresh native replay | 97,480 frames; 2,973,919,647 native / zero interpreted |
| Same-control prior module | 2,973,855,853 native / 63,794 interpreted |
| Catalogue | 56,461 original identities; all 56,205 previous keys retained |
| Additions actually executed | 256 identities / 63,794 promoted retirements |
| Other newly exercised compiled code | 101 identities / 73,059 native hits |
| Module | 81 MPR contexts / 273 translation units + 1 header |
| Recipe | 1,977 controls / 4,478 states / 1,948 images |
| New interval | 7,924 frames; 224,888,939 native / zero interpreted |
| Verified assists | 280 retained data-CAS transactions; zero additional |
| Digital audio | 71,856,055 frames / hash 6791363767405779560 / synthesis loss 0 |

Every source hit total, settled CPU/all-MPR/fetched source generation, device
clock, CD/PCM value and image matches. All additions execute; none are compiled
only. Complete lossless original-program captures preserve the historical
temporary identity omission as lineage, with zero recurring subtraction.

Independent Geargrafx confirms the gate dialogue, lodge scene and restored input
control with a reversible left/right probe. Its stats, timing and position differ;
no new developer writes were needed. HP60 refill remains disabled and unverified.
Unseen code retains interpreter fallback. Full campaign and cross-process saves remain unfinished. Matching digital PCM does not establish listening or hardware parity.
The selected toolkit remains ABI18; newer upstream ABIs are not selected.

## Retained post-statue qualification on ABI18

The assisted route retains the Sunset Statue reward and continues through the
Chester confrontation, automatic return to the mine entrance and dialogue
confirming the Mayor is safe. The new scene needs no additional assists.

| Evidence | Result |
| --- | --- |
| Fresh native replay | 89,556 frames; 2,749,030,708 native / zero interpreted |
| Same-control prior module | 2,748,944,570 native / 86,138 interpreted |
| Catalogue | 56,205 original identities; all 55,723 previous keys retained |
| Additions actually executed | 482 identities / 86,138 promoted retirements |
| Other newly exercised compiled code | 101 identities / 2,703 native hits |
| Module | 81 MPR contexts / 272 translation units + 1 header |
| Recipe | 1,937 controls / 4,393 states / 1,917 images |
| New scene interval | 8,052 frames; 256,505,896 native / zero interpreted |
| Verified assists | 280 retained data-CAS transactions; zero additional |
| Digital audio | 66,014,986 frames / hash 1782564511339026912 / synthesis loss 0 |

Every source hit total, settled CPU/all-MPR/fetched source generation, device
clock, CD/PCM value and image matches. All 482 additions execute; none are
compiled-only. Original-program capture is complete and lossless. The historical
temporary identity remains omitted as lineage, with zero recurring subtraction.

Independent Geargrafx confirms the bounded scene and Mayor-safe text with zero
new data writes. Its stats, timing and position differ. HP remains 60/60; a refill
to that value is not verified or enabled. The full campaign and cross-process
saves remain unfinished. Muted fast-forward and matching digital PCM do not
establish listening or hardware parity. The selected toolkit remains ABI18.

## Retained miner and deeper-boss qualification on ABI18

This assisted route returns to the miner, reaches the deeper mine, observes boss
attacks and incoming damage, defeats the boss and receives the Sunset Statue
through ordinary game actions.

| Evidence | Result |
| --- | --- |
| Fresh native replay | 81,504 frames; 2,492,524,812 native / zero interpreted |
| Same-control prior module | 2,489,901,359 native / 2,623,453 interpreted |
| Catalogue | 55,723 original identities; all 54,046 previous keys retained |
| Additions actually executed | 1,677 identities / 2,623,453 promoted retirements |
| Module | 81 MPR contexts / 269 translation units + 1 header |
| Recipe | 1,919 controls / 4,359 states / 1,899 images |
| Boss combat and reward interval | 2,096 frames; 64,737,130 native / zero interpreted |
| Verified assists | 280 data-CAS transactions; 20 additional |
| Digital audio | 60,079,564 frames / hash 7743071514475414998 / synthesis loss 0 |

Every source hit total, settled CPU/all-MPR/fetched source generation, device
clock, CD/PCM value and image matches. Only measured new execution tiers change.
The derived profile starts from the already filtered catalogue; the historical
temporary identity's omission is preserved as lineage, with no repeated
subtraction from new captures. Raw capture labels and loss counters remain intact.

Unseen code retains interpreter fallback. The full campaign and cross-process
saves remain unfinished. Digital PCM matching does not establish listening or
hardware parity.

## Retained original-source qualification on ABI18

The same 69,896-frame TCP/audio route now executes all observed retirements
natively. Three approved original identities cover the 75 previous fallbacks.
The historical temporary cheat identity remains omitted with explicit provenance.

| Evidence | Result |
| --- | --- |
| Fresh rebuilt replay | 69,896 frames; 2,128,894,622 native / zero interpreted |
| Same-controls prior build | 2,128,894,547 native / 75 interpreted |
| Additions | Three source identities, all executed / 75 promoted retirements |
| Preserved catalogue | All 54,043 prior identities; 54,046 total / 80 MPR |
| Generated module | 262 translation units + one header |
| Fresh reset-to-end captures | 50,649 source identities; zero loss/unreadable |
| Former fallback split | 22 before the previous capture window / 53 afterward |
| Whole recipe | 1,547 controls / 3,570 states / 1,549 images / 260 retained data-CAS |
| Independent instruction checks | 12 authored Gear/native/interpreter cases match |
| Digital audio | 51,522,885 frames / hash 312110894808343229 / synthesis loss 0 |

All CPU state, MPRs, fetched bytes and source generations, guest/device clocks,
RGB images, per-source total hits and digital audio match the prior build.
At every checkpoint, the new native count equals the old native plus interpreted
count, and the new interpreted count is zero. No other source-tier conversion
is permitted.

Original-only selection keeps full source identity, validates the restored
journal, preserves all unaffected keys and explicitly subtracts one temporary
identity / 101 aggregate historical hits. The derived profile is separately
identified; raw captures, actual ABI labels and loss counters remain unchanged.
The legacy selector defaults are unchanged. No shared runtime fork is used.

Fresh Gear physical readback confirms the original bytes, with its different
paused mapping disclosed. The authored tests cover both branch outcomes and
compare boundaries, including registers, flags and timing. They do not establish
whole-retail cross-context execution or hardware parity.

No assists or gameplay were added. The retained mine/combat segment stays
70,887,459 native / zero interpreted; native HP ends at 38/40. Miner, deeper-room
arrival, the next boss, full campaign and cross-process saves remain unqualified.
Fast-forward audio is muted; digital matching does not establish listening parity.

## Retained mine return and corridor combat on ABI18

The rebuilt TCP/audio replay extends the retained wizard reward, natural death,
Continue and ordinary Long Sword reacquisition route. It opens actual Status,
exits the cleared room, descends the mine hub and reaches the long corridor for
a bounded 600-frame ground-combat test.

| Evidence | Result |
| --- | --- |
| Fresh same-control replay | 69,896 frames; 2,128,894,547 native / 75 interpreted |
| New catalogue execution | Seven new keys, all executed / eight newly native retirements |
| Additional execution coverage | 26 already-compiled keys / 38 native hits beyond the prior route |
| Same-route prior module | 2,128,894,539 native / 83 interpreted |
| Module | 54,043 identities / 80 MPR / 262 translation units + header |
| New mine-return interval | 67,628..69,896; 2,268 frames; 70,887,459 native / zero interpreted |
| Corridor combat interval | 69,296..69,896; 600 frames; 18,930,942 native / zero interpreted |
| Whole recipe | 3,570 states / 1,549 images / 5,939 actions / 1,547 requests |
| New developer writes | Three living current-HP byte refills to fresh read-only max HP 40 |
| Digital audio | 51,522,885 PCM frames / hash 312110894808343229 / synthesis loss 0 |

Every settled CPU/all-MPR/fetched source generation, CD/PCM value, RGB image and
per-key total matches. All 54,036 prior identities remain. The 75 fallbacks remain
in the historical six-byte exclusion; the new interval is native-only.

The actual native Status view shows Level 3, STR 50, DEF 30 and NEXT 500. The final
combat view shows HP 38/40, EXP 487 and gold 644. Equipment names do not establish
a numeric weapon attack gain. Independent Geargrafx confirms the route and
HP-only assist behavior, with differing stats and positions. Its natural max HP 50
observation is reference-only; native max remains 40 in this segment.

Assists retain fresh expected bytes, intent-before-write, ACK/readback, unchanged
paused CPU/MPR/source/clock/CD/PCM and complete data-alias exclusion. No new
max-HP, quest, equipment or program edits occur. Cursor blink and native slope
alignment caused two incomplete probes; neither supplies code for this module.

Miner dialogue, deeper-room arrival, the next boss, full campaign and
cross-process saves remain unqualified. Digital PCM and muted fast-forward do
not establish listening/device/hardware parity.

## Retained post-reward death and Continue on ABI18

The closed rebuilt TCP/audio replay retains the wizard defeat and reward, exits
the cleared room, then observes mine damage, natural HP0, visible Game Over and
ordinary Run/Continue. Continue returns 40/40 HP while removing the Long Sword.
Ordinary pickup restores it, with the toast and named second Sword slot captured.

| Evidence | Result |
|---|---|
| Fresh same-control replay |67,628 frames; 2,058,007,088 native / 75 interpreted|
| New catalogue execution |36 new keys, all executed / 39 newly native retirements|
| Additional execution coverage |489 already-compiled keys / 78,230 native hits beyond the prior route|
| Same-route prior module |2,058,007,049 native / 114 interpreted|
| Module |54,036 identities / 80 MPR / 262 translation units + header|
| New post-reward interval |65,044..67,628; 2,584 frames; 79,905,621 native / zero interpreted|
| Whole recipe |3,422 states / 1,486 images / 5,701 actions / 1,476 requests|
| New visible outcomes |HP0, Game Over before Run, Continue 40/40, Long Sword lost then reacquired|
| Developer writes |257 retained transactions; zero additional writes in the new interval|
| Digital audio |49,851,059 PCM frames / hash 11441753128665845047 / synthesis loss 0|

Every settled CPU/all-MPR/fetched source generation, CD/PCM value, RGB image and
per-key retirement total matches. All 36 added keys execute; all 54,000 prior keys
remain. The 489 already-compiled keys are additional measured execution coverage,
not extra newly compiled identities or interpreter-to-native promotions. All 75
fallbacks remain in the original six-byte exclusion; the entire new interval has
zero interpretation. Source capture is complete and lossless, with every assist
data alias excluded from original executed code.

No new current/maxHP, quest, STR, equipment or program writes support this case.
HP0 is reached naturally, and only an ordinary Run after visibly rendered Game
Over begins Continue. The new inventory loss/reacquisition observations are
separate from the retained wizard victory. Earlier wrong navigation labels,
timeout and controller failures are retained but never used as qualifying source.

Independent Geargrafx also shows the Long Sword disappearing after Continue and
returning after ordinary pickup. Its four living-HP refills keep max HP40 read-only;
the native new interval needs none. Checkpoint positions, stats and timing differ;
the 4,810-pixel Game Over text crop matches, without claiming whole-image parity.

The final consumer suite passes 488 tests with zero skips. Digital PCM and muted
fast-forward do not establish listening/device/hardware parity. Miner return,
the next boss, full campaign and cross-process saves remain unqualified.

## Retained wizard defeat and Long Sword on ABI18

The fresh matching TCP/audio route defeats the wizard and acquires the Long Sword
with ordinary Up input. The native pickup toast and named Equipment slot are both
verified, alongside a separate original-program Geargrafx defeat/reward reference.

| Evidence | Result |
|---|---|
| Fresh same-control replay |65,044 frames; 1,978,101,467 native / 75 interpreted|
| New catalogue execution |698 new keys, all executed / 30,879 newly native retirements|
| Same-route prior module |1,978,070,588 native / 30,954 interpreted|
| Module |54,000 eligible identities / 80 MPR / 262 translation units + header|
| Whole recipe |3,334 states / 1,437 images / 5,525 actions / 1,427 requests|
| Victory |Actual effects, wizard gone, settled EXP 210→410 / gold 374→574 / HP/max HP 40|
| Named reward |Long Sword pickup toast and newly occupied second sword slot|
| Data assists |1 inherited + 256 new byte-CAS requests; no quest/equipment/code edits|
| Digital audio |47,946,299 PCM frames / hash 4333397609570816573 / loss 0|

Every settled CPU/all-MPR/fetched source generation, CD/PCM value, RGB image and
per-key retirement total matches. All 698 newly emitted keys execute; no new key
is merely compiled. The 75 fallbacks remain in the original six-byte exclusion.
Complete original-code capture and every assist-data alias exclusion pass.

Earlier zero-bar observations still contained a living wizard. Defeat is qualified
only by later effects, disappearance and two settled victory-statistic views.
The natural maxHP return to 40 and ordinary Long Sword pickup involve no developer
writes. The 257 data-CAS requests remain explicitly assisted progression.

Independent Geargrafx confirms the defeat and Long Sword by named Equipment and
ordinary acquisition, with separate stats and timing. Its paused HP assists use
expected-read/write/readback, rather than the native runtime's atomic CAS.
No matched whole-route reference audio or damage formula is claimed.

The final consumer suite passes 488 tests with zero skips. Silent capped boot WAV
and later digital PCM do not establish listening/device/hardware parity. Campaign,
other bosses, unseen overlays and save persistence remain open. Failed or timed-out
experiments remain preserved and excluded from emission/qualification.

## Retained wizard combat phases on ABI18

The closed matching TCP/audio route normally earns the Pendant and miner's Key,
then observes the wizard, clones/projectiles, incoming damage and ordinary sword
damage. The boss remains alive; no reward or campaign completion is claimed.

| Evidence | Result |
|---|---|
| Fresh same-control replay |59,622 frames; 1,811,024,403 native / 66 interpreted|
| New catalogue execution |149 new keys / 1,701 newly native retirements|
| Older baseline comparison |1,879 -> 66 interpreted; includes 112 already-published hits|
| Module |53,302 eligible identities; all prior 53,153 preserved|
| Clean boss interval |56,346..56,820; 474 frames; 14,740,660 native / zero interpreted|
| Combat observations |RAM HP99 ->59; enemy yellow239 ->224/red0 ->15 across eight rows|
| Whole recipe |2,055 states / 801 images / 3,009 actions / 791 requests|
| Data assists |1 inherited +251 new byte-CAS requests; 16 living-HP99 setups, 25 Y24, 45 UP8|
| Digital audio |43,949,545 PCM frames/hash12114718313764246034/mixed41,381,501/loss0|

Every settled CPU/all-MPR/fetched source generation, CD/PCM value, RGB image and
per-key total matches. Only eligible execution tiers change. The 66 original
fixed-span fallbacks remain outside the zero-interpreter boss interval. Original
program bytes, quest/room/equipment fields and owner inputs remain unmodified.
The bounded cheats include current/max HP and source-guarded actor/queue data;
all edits have fresh expected bytes, intent, ACK/readback and paused checks.
A paused HP refill can leave the rendered HUD at its earlier value until the
game naturally refreshes it; RAM and visible health observations remain distinct.

Independent original-program Geargrafx testing also normally earns the Key and
observes wizard damage. Its enemy-bar loss is 47 pixels, while this native recipe
observes 15; timing and defensive stats differ, so no matched damage-formula or
whole-route independent parity is claimed. Pixel counts are not numeric boss HP.
Raw mistaken anteroom labels have an explicit review erratum; correct later boss
images establish the phase claims. Failed experiments remain excluded.

The final suite passes 488 consumer tests with zero skips. The silent capped boot
WAV and later digital PCM do not establish listening/device/hardware parity.
Boss defeat/reward, unseen overlays, campaign and save persistence remain open.

## Retained native starter-gear and combat batch on ABI18

Ordinary controls purchase and select the Short Sword and Leather Armor, then
exercise mine attacks, kills, EXP/gold rewards, incoming damage, natural death,
Game Over and Continue. The new case uses one verified paused HP16-to20 refill;
the earlier HP20-to1 setup remains visible in the retained prefix. Both edits
use expected bytes, durable intent, ACK/readback and raw counter checks.

| Evidence | Result |
|---|---|
| Fresh matching replay | 37,463 frames; 1,114,973,224 native / 66 interpreted |
| Measured gain | Baseline 143 interpreted -> 66; 77 promotions on 59 new keys |
| Module | 53,153 identities / 79 MPR contexts / 259 translation units + header |
| Compilation versus execution | 399 added; 59 execute here, 340 compiled-only |
| Combat interval | Frames 35,323..35,563; 7,623,762 native / zero interpreted |
| Visible combat outcomes | HP20 ->16, EXP0 ->62, gold200 ->204; later Game Over/Continue |
| Exact recipe | 757 states / 340 images / 1,413 actions / 330 requests |
| Current HP assists | Two transactions / two bytes total; one inherited, one new |
| Complete source window | ABI18 frames 28,249..37,463; 22,587 keys / no loss |
| Digital audio | 27,615,340 PCM frames, hash `4692142117000696351`, zero synthesis loss |
| Original exclusion | Four profile variants / 1,072 aggregate hits; 66 actual fallbacks |

Every settled CPU/MPR/fetched byte/source generation, CD/PCM value, RGB image,
capped WAV and per-source total retirement count matches the repeat. Only the
proved new-key interpreter-to-native promotions differ; immediate input intent
is validated inside each run. The original opening timing witness is retained.
The profile union is multiple captures, not one execution. Max HP, quest flags,
scene state, equipment fields and program code receive no developer writes in
this qualified recipe. Purchases and equipment selection use the game UI.

The ten-second WAV covers silent boot. Later audio is checked through cumulative
PCM with muted fast-forward presentation; no listening or paced-device test is
claimed. Boss navigation/reference experiments remain separate. The outage
interrupted a later boss approach before a complete capture/closeout, so it is
excluded from native qualification. No boss victory, all-native campaign,
hardware parity, owner-save change or cross-process persistence is claimed.

## Retained assisted native death and Continue case on ABI18

The final consumer suite passes 476 tests with zero skips.

One verified current-HP data edit, 20 -> 1, sets up natural bat damage. HP then
reaches zero, Game Over is visibly observed before Run, and Continue restores
20 HP at the bridge/cave entrance. Gold is observed at 900 after recovery.
The 1-HP setup is proved by RAM readback; the first rendered HUD is still cached
and is not claimed to show 001. Zero HP, Game Over and recovered 020 are visible.

| Evidence | Result |
|---|---|
| New case | Frames 27,490..28,249; 23,924,761 native / zero interpreted |
| Whole replay | 834,041,172 native + 22 interpreted; total 834,041,194 |
| New executed coverage | 832 keys absent from retained reset-route captures / 1,731,089 native hits, all already compiled |
| Native package | Unchanged 52,754 identities / 79 MPR contexts / 258 translation units + header; zero compilation gain, no rebuild |
| Recipe | 455 states / 187 images / 811 action rows / 177 requests; fresh exact same-package repeat |
| Source capture | ABI18, actual post-27,490 window, 10,100 keys, complete/lossless |
| Assist | One transaction / one changed current-HP byte; intent and commit are two journal records for that same transaction |
| Digital audio | Raw44100 Gear: 20,823,365 PCM frames / hash `15233839849680885939` / 19,390,686 mixed-nonzero / zero runtime loss |
| Original exclusion | Unchanged four variants / 1,009 profile hits; 22 actual prefix hits, zero case hits |

The retained prefix verifies 167 nonterminal controls, 438 preterminal states,
779 action rows and 178 images before the fresh paused boundary. Two completed
prior code captures prove HP/mirror absence from instruction fetches before the
CAS, and the completed new window proves absence afterward. No zero-HP, refill,
death-flag, scene, actor, item or program-code write is used. Continue recovery
comes from the game. Raw write counters stay zero before the CAS and one after;
comparison views validate those phases before any control-field projection.

Both executions preserve exact settled CPU/MPR/fetched bytes/source generations,
CD/PCM, all images, capped WAV and per-source execution tiers. Immediate input
status uses strict within-run intent validation. The fixed opening54/55 witness
remains unchanged. Retained-history plus case is a three-capture union of 44,206
identities, not one full raw capture or a campaign coverage claim.

This is assisted bounded damage/death/Game Over/Continue qualification. Both
this case and the retained Herb case execute without interpretation, while the
full route still discloses 22 prefix fallbacks. Bosses, other combat phases,
listening, hardware parity and cross-process save persistence are not qualified.
No new source profile, generated module or build was required. Original inputs
remain read-only and owned test processes quit normally.

## Retained native Healing Herb case on ABI18

The consumer suite at that milestone passed 476 tests with zero skips.

The tool remains exact 6935/ABI18/schema1 with the same clean 60-file source.
A fresh reset replay preserves the prior 26,510-frame route and adds 980 ordinary
frames. Equipment selection names the Healing Herb, Run activates it, HP rises
11 -> 17 -> 20, and reopening the screen shows the Herb slot empty. All actions
are ordinary guest controls. Raw development-write permission remains enabled,
with zero requests/changed bytes and an empty ledger; there is no HP or code edit.

| Evidence | Result |
|---|---|
| Whole baseline | 810,116,290 native + 143 interpreted |
| Whole expanded replay | 810,116,411 native + 22 interpreted; total 810,116,433 |
| Item-case baseline | 28,321,746 native + 121 interpreted |
| Item-case expanded replay | 28,321,867 native + zero interpreted; exactly 121 promotions |
| Module | All prior 52,709 identities retained; 45 new; 52,754 total / 79 MPR contexts / 258 translation units + header |
| New executed coverage | 220 identities absent from prior route: 175 already compiled + 45 new; 7,156 native hits |
| Source window | ABI18, frames 26,510..27,490, 7,048 identities, complete/lossless; prefix+window union 43,374 keys |
| Recipe | 439 states / 178 images / 781 action rows / 168 requests: 165 advances, begin, end, finish |
| Digital audio | Raw44100 Gear: 20,263,879 PCM frames / hash `10159753993186495202` / 18,947,032 mixed-nonzero / zero runtime loss |
| Original exclusion | Four profile variants / 1,009 aggregate hits; 22 actual prefix hits, zero item-case hits |

All settled CPU/MPR/fetch bytes/source generations/CD/PCM, per-key total hits,
images and the capped boot WAV match. Both composed profile inputs retain their
ABI18 labels and the original ABI17 lineage. A union is not one execution. The
new capture begins at the actual paused frame 26,510 boundary with strict tier
conservation; it is not passed through the reset-zero validator or relabeled.

The first menu-navigation attempt ended without item use and remains failed.
A fresh run selected and consumed the item; its state and capture evidence were
retained before expansion. The native candidate repeats that exact successful
recipe. Equipment category selection and the Inventory grid use different visual
cues; no shared runtime defect was established by that investigation.

This qualifies one item-use/healing/consumption case. The remaining 22 interpreted
instructions are disclosed prefix work, not hidden inside this native-only case.
HP setup, damage/death/Continue and boss-phase tests remain follow-up work.
No all-boss, campaign, listening, hardware, owner-save or persistence claim is made.
The official build passed on its first attempt; no cleanup was performed here.

## Retained unassisted town-to-Tigre extension on ABI18

The consumer suite at that milestone passed 476 tests with zero skips.

The exact tool remains `6935e46ff8aefacf8ea058a385198299c4e2cd5c`, ABI18/schema1.
This route adds 4,576 frames beyond the qualified 21,934-frame prefix, reaching
26,510. It leaves the shop, advances the injured-miner dialogue, exits town,
selects Tigre on the world map, crosses the bridge and enters the cave. Gold
remains 900; visible HP falls from 020 to 011 during ordinary gameplay. There
are no new assists, RAM writes, payloads, forced PC/MPR, state restores, BRAM
files or input scripts. Equipment use, boss victory and campaign completion
are not established.

| Evidence | Result |
|---|---|
| Same-route baseline | 781,794,444 native + 122 interpreted; total 781,794,566 |
| Expanded replay | 781,794,544 native + 22 interpreted; exactly 100 promotions |
| New emission | 29 new eligible identities; all prior 52,680 retained; 52,709 total / 79 full MPR contexts |
| Generated artifacts | 258 translation units + one header; partition growth verified rather than assuming the previous count |
| Executed source coverage | 43,154 keys; 3,868 absent from the prior route, including 3,839 already compiled cold identities and 29 new ones |
| New-key native work | 7,627,905 retirements in the expanded replay; separate from the 100-retirement compilation gain |
| Block work | 100,581 native blocks / zero interpreted blocks; guards fall from 122 to 22 |
| Recipe | 349 raw states / 132 images / 601 action rows / 122 requests, including 121 ordinary advances and finish |
| Prefix preservation | First 467 action rows, 88 retained controls and 99 images; prefix 639,924,808 native + three interpreted |
| Digital audio | Raw44100 Gear: 19,541,485 PCM frames / hash `10917741165598528734` / 18,224,638 mixed-nonzero / zero runtime loss |
| Fixed exclusion | Four profile variants / 1,009 aggregate hits; actual three excluded identities retire 8, 7 and 7 times |

The additional 19 excluded retirements occur after the prefix; they are not
mistaken for new eligible source gaps. All 100 newly promoted retirements belong
to the 29 new identities. Per-key total hits, settled CPU/MPR/physical fetch
bytes/source generations/CD/PCM, all images and bounded WAV remain exact.
Immediate input-intent status stays a within-run diagnostic; raw ACK masks are
not asserted identical across runs. Prefix54/55 remains the sole fixed witness.

Both merge inputs are format18, and the original17 lineage remains unchanged
through the retained prior profile. This is a multi-run profile, not one raw
execution. Fresh captures are ABI18, complete and lossless. The original
temporary-code variant remains excluded; it is never promoted as original code.

The successful official build followed a failed link caused by a missing private
temporary directory. The failed attempt, source, log and cache evidence were
preserved; no success receipt was fabricated. Only that failed attempt's 285
unneeded object/archive files were removed after path/hash/protection checks.
All 578 protected files and 18 retained failure-metadata files stayed unchanged.
No old cleanup plan, qualified package, generated source or original input was
removed. Owned game processes quit naturally with exit0.

The current route remains unassisted. Follow-up assisted testing uses verified
low-HP, damage/death/Continue, item-use and boss-phase cases. Assists must create
the needed condition without suppressing the behavior being tested. A case is
called fully native only when its own retired interpreted count is zero;
inherited prefix work and planned boss cases are not counted as completed tests.
Hardware, listening, host save persistence and complete-campaign claims remain
outside this qualification.

## Retained unassisted inventory extension on ABI18

The consumer suite at that milestone passed 476 tests with zero skips.

The tool pin remains `6935e46ff8aefacf8ea058a385198299c4e2cd5c`, ABI18/schema1,
with the same clean 60-file canonical source. A complete 19,126-frame TCP/audio
replay first closed the earlier ABI17-to18 migration: all 38,235 source keys
and per-key native/interpreted hits, 71 images and cumulative PCM match. Its
counts remain 564,285,827 native and three interpreted instructions.

The new route adds 2,808 ordinary-input frames, ending at 21,934. It preserves
the original opening and the next 60 retained control requests before testing
shop movement and the Equipment/Inventory windows. There are no new assists,
RAM edits, state restores, payloads, PC/MPR overrides, BRAM files or input scripts.
Gold remains 900 and visible HP remains 020. Equipping, item use, leaving town
and campaign completion are not established by this route.

| Evidence | Result |
|---|---|
| Same-route baseline | 639,923,899 native + 912 interpreted; total 639,924,811 |
| Expanded replay | 639,924,808 native + three interpreted; exactly 909 retirements move to native |
| Newly generated identities | Three; 52,680 eligible identities / 79 full MPR contexts / 257 translation units + one header |
| Executed source coverage | 39,286 source keys; 1,051 absent from the retained route, including 1,048 already compiled identities and the three new ones |
| New-key native work | 2,424,502 retirements in the final replay; distinct from the 909-retirement compilation gain |
| Block work | 77,809 native blocks / zero interpreted blocks; guard misses fall from 912 to three |
| Raw route evidence | 283 states / 99 images / 469 action rows / 89 requests, including 88 ordinary advances and finish |
| Retained prefix | First 355 action rows, 60 retained advances and 71 images preserved; final quit deferred |
| Source/audio parity | Exact per-key total hits and settled CPU/MPR/physical fetch/source generations/CD/PCM; only measured execution tiers change |
| Raw44100 Gear audio | 16,168,349 PCM frames; hash `16485684417233013891`; 15,092,682 mixed-nonzero; zero runtime loss |
| Exclusions | Entire six-byte span retained across four profile variants / 987 aggregate profile hits; this route executes three excluded identities once each |

Original capture labels remain 17 and 18 in the composed ABI18 source profile;
the union is not single-execution evidence. Fresh discovery and replay captures
are actual ABI18, complete and lossless. All 52,677 prior eligible identities
are retained. Immediate extension input observations validate the paused guest
within each run; settled advancing input is strict. The original prefix54/55
witness remains explicit. Raw ACK masks are not asserted identical across runs.

Both owned hosts quit naturally with exit0 and preserve all seven original
inputs. WAV evidence remains capped at 441,000 frames of boot silence; later
audio is cumulative digital PCM. These unthrottled SDL-muted runs establish no
new paced-device, listening or hardware qualification. Unknown-CD `gear-good`
remains an explicit compatibility condition; unknown operations, REQUEST SENSE
and cross-process saves remain unimplemented. No cleanup was executed.

## Retained ABI18 module regeneration and finite CD regression

The current tool is `6935e46ff8aefacf8ea058a385198299c4e2cd5c`, ABI18/schema1,
with 60-file canonical source SHA256
`9414ed390229b8d411f2f79f6c22080d68fef7b09aef2bf99db0046751e34cf0`.
It adds explicit base HuCard startup/mapping upstream. This consumer protects
the existing System Card super/CHD path with a finite regression.

The original ABI17 profile is unchanged. Re-emission retains 52,677 eligible
identities, 79 full MPR contexts and all 258 generated artifacts; only 257 ABI
assertions differ. The entire six-byte exclusion remains across all four
profile variants. This regeneration adds no observed native coverage.

A fresh official SDL build passed 5,526 frames through TCP: all 20 states, two
images, literal input masks and 11,679 executed source identities match the
closed ABI17 baseline. Results are 152,630,394 native instructions, zero
interpreted, 6,440 native blocks and zero guard misses. CPU/MPR/physical fetch
bytes/source generations, CD state, 177 sectors and two explicit `gear-good`
responses are exact. No mapper diagnostic field is silently projected away.

Raw44100 Gear PCM matches 4,073,415 frames, hash `16759294491241433069`,
3,307,345 mixed-nonzero frames and zero runtime loss. The matching 441,000-frame
WAV covers boot silence; later audio is cumulative digital evidence. The host
ran unthrottled with muted SDL output and quit naturally with exit0. All seven
original inputs remain unchanged. There were no RAM writes, forced PC/MPR,
payload, BRAM file, input script or new assists.

The final consumer suite passes 466 tests without skips.
Upstream separately passed 36 shared suites / 468 Python tests without skips,
26 HuCard host tests, eight authored ROM sizes / 56 Gear cases / 23,200
observations, native/interpreted comparisons and two official native TCP/PSG
hosts. These fixtures do not establish retail HuCard, hardware or listening
qualification. The retained 19,126-frame result below remains ABI17 evidence;
it was not repeated on ABI18. Campaign completion and host save persistence
remain unfinished. No cleanup was executed in this batch.

## Retained reset extension and separate ABI17 toolkit migration

The current primary evidence extends the unassisted reset route from 14,680 to
19,126 frames, then repeats the exact closed recipe through a separately built
host on the newer shared media pin. Native gain and runtime migration are two
different comparisons.

| Evidence | Result | Scope |
|---|---|---|
| Final host tool | `95fe3e07e63b0869de8c9d7b70681b5c557abf01`, ABI17 / schema1, exact 57-file source | Read-only mixed BIN/CUE support; retail input remains CHD |
| Native generation | Original ABI17 `bb3b695b782352bdfacd8db877f2a843bd1242f1`, exact 54-file source | Expanded module reused without re-emission for newer host |
| Expanded module | 52,677 eligible identities / 79 MPR contexts; 257 translation units + one header | 121 new eligible identities; multi-run ABI17 source union |
| Same-route native gain | Old: 564,265,156 native + 20,674 interpreted; expanded: 564,285,827 native + three interpreted | Exactly 20,671 retirements move to native; total work unchanged |
| Block work | 63,473 native blocks / zero interpreted; three guard misses | Retained separately from instruction retirement counts |
| Closed route | 19,126 frames / 4,446-frame suffix / 61 requests | Sixty ordinary advances, then finish; no RAM edits or assists |
| Raw observations | 227 states / 71 images / 357 action rows | 105 opening states, fresh boundary, 60 input-intent statuses, 60 settled advances and terminal state |
| Opening preservation | First 114 actions / 105 states / ten images / frame14,680 exact | Original action115 quit is explicitly deferred; 432,875,213 native / zero interpreted at boundary |
| Input diagnostics | Immediate extension statuses validate static guest/source/CD/PCM and prior/requested mask within each run | Settled advancing input is strict; original witnessed prefix54/strict55 remains the only prefix variant |
| Settled equality | All CPU/MPR/fetch/source-generation/CD/PCM observations exact apart from native tiers | No broad IRQ or timing projection; raw diagnostic differences retained |
| Audio | Raw44100 Gear: 14,098,470 PCM frames; hash `4270652294026774565`; 13,022,805 mixed-nonzero | Zero runtime loss; strict matching 441,000-frame boot-silent WAV; later audio cumulative |
| Separate toolkit migration | Full19,126 route on new host retains native counts and byte-identical full code capture | Same expanded module, same CHD, no re-emission or extra native-gain claim |
| Migration raw input-status difference | Exactly state204: old prior mask1, new released mask0 | Transport-only observation; all other guest fields static within each run, every settled state exact |
| Additional CHD gate | 5,526 frames / 20 states / two images / 177 sectors | 152,630,394 native / zero interpreted; 4,073,415 PCM / 3,307,345 mixed-nonzero; two `$FF` responses |
| Source exclusions | Four variants / 984 profile hits across the original six-byte span | Actual new route: three excluded identities / three interpreted hits |
| Visible progression | Arrival/town traversal/shop entry; Healing Herb100G, gold1000 to 900, HP020 | No inventory/equipping, campaign or boss-victory claim |
| CUE scope | Synthetic checks and six independent Gear fixtures; finite authored native/TCP cases | No retail CUE run, conversion, extraction, whole-game native-only, hardware or listening claim |
| Tests | 452 consumer tests; 35 shared suites / 420 Python tests; zero skips | Exact clean source verification and separate native/migration qualifications |
| Historical evidence | Prior14,680 reset qualification, paced silent-menu check and95,686 IPL route retained | Older IPL route was not repeated; inherited709 assists/723bytes stay historical |
| Cleanup | Existing reviewed plans remain owner-run; no deletion | Readiness must be revalidated after final metadata/source changes; root CMD unchanged |

All current reset discovery/replay inputs are ordinary controls. Immediate
button ACK/status is intent visibility, not an applied-input barrier; the next
advance must expose the exact requested mask. The original failed idle explorer
and its immutable source remain retained. The corrected explorer uses read-only
status keepalives, stored separately from deterministic route states/actions.

The new host has full unthrottled audio/capture evidence, without a new paced
device test. Guest BRAM remains implicit blank-unformatted at reset and volatile
within the process. `gear-good`, unsupported unknown/REQUEST SENSE semantics,
hybrid fallback for unseen code, host-save persistence and campaign completion
remain visible limits. The records below retain their original historical scope.

---

## Historical first-reset milestone (original ABI17 toolkit)

The current primary route starts at the System Card reset vector with clean US
BIOS, deterministic zeroed initial CPU/MPR state and implicit blank-unformatted,
volatile BRAM. There is no IPL payload, forced PC/MPR override, input script,
BRAM seed file or development RAM edit.

| Evidence | Result | Scope |
|---|---|---|
| Tool | `bb3b695b782352bdfacd8db877f2a843bd1242f1`, ABI 17; exact 54-file source | Shared runtime/emitter; no consumer fork |
| Source composition | 52,556 eligible identities / 79 full MPR contexts; 7,674 new identities | 257 translation units + one header; multi-run profile, not one execution proof |
| Actual reset route | 14,680 frames / 105 states / 115 actions / ten images | Ordinary BIOS/menu/Run/Beginning/BRAM Proceed/town-opening route; zero assists |
| Native retirement | 432,875,213 native / zero interpreted | Actual complete, lossless reset0 capture; baseline native count is zero |
| BIOS boot proof | At frame 600: 17,483,730 BIOS-native + four RAM-native instructions | Same package/module; 120-frame image is additional visual evidence, not a before-120 source histogram |
| State comparison | Guest/source/CD/PCM exact except one audited paused input-status mask | Raw state54 masks differ only at the witnessed immediate release; strict advancing state55 confirms zero input |
| Digital audio | Raw 44.1 kHz Gear; 10,821,162 frames; hash `16077886581937742416` | Zero runtime discard; first-ten-second WAV is boot silence, later cumulative PCM is nonzero |
| Paced menu device | 755,486 source frames accepted; zero runtime loss; empty final queue | Silent samples, actual default SDL device; controls/captures/pause/resume pass; raw negotiated format triplet omitted |
| Retained IPL-entry regression | 95,686 frames / 68 images on ABI 17 | 2,980,431,691 native + 981 interpreted; 470,652 native blocks; exact filtered 48 kHz PCM |
| Assists and exclusions | New reset route has zero RAM edits | Older route retains 709 transactions / 723 changed bytes; original four excluded variants / 981 profile hits remain excluded |
| Unknown CD | Reset: two `$FF` responses; old route: 54 | Explicit `gear-good`; unknown operations and REQUEST SENSE remain unimplemented |
| Geargrafx evidence | Aligned 237 rows / 60,672 pixels match at menu frames 120 and 600 | Raw full frames differ; fifty finite authored checks retain 36 CSH differences of 18 ticks; no whole-retail CPU/hardware parity |
| Tests | 411 consumer tests; 34 shared suites / 386 Python tests; zero skips | Fresh 204-target shared build; authored and finite reference scopes remain separate |
| Closeout | Six bounded hosts closed; seven original inputs unchanged | Packaged adjacent SDL, sanitized child PATH, empty cwd and source/build bindings checked |
| Cleanup | Approximately 119 MiB + separate 63 MiB + newer 9 MiB reviewed plans | Owner-run only; none executed; root cleanup CMD unchanged |

The strict qualifier binds 1,117 artifacts. Failed earlier harness/qualifier
outputs and exact executed source epochs remain retained. No raw evidence was
rewritten. The input-status exception acknowledges deferred status visibility,
not CPU/device divergence or an applied-input barrier. The next checkpoint is
required to match strictly.

The launcher now selects the qualified reset build. Guest SAVE/LOAD remains
process-local. Unseen instructions still use hybrid fallback, and full campaign,
host-save persistence, listening, analog and hardware qualification remain
unfinished. The records below describe their original historical scopes.

---

## Native coverage extension

The qualified 95,686-frame route adds 886 normal-input frames beyond the
retained 94,800-frame prefix. Two actual default-Gear filtered 48 kHz TCP
replays complete all 68 image and state checkpoints on the old and expanded
modules. The strict native-source qualifier confirms a 43-retirement gain on
that same route, preserving total work, source identity and digital audio.

| Evidence | Current result | Scope |
|---|---|---|
| Tool | Retained ABI 16 pin, exact 54-file source | No runtime or ABI migration |
| Expanded source | 44,882 eligible identities / 57 MPR contexts | Three new identities; four excluded identities / 981 hits unchanged |
| Official build | One fresh 234-step desktop build | 208 translation units and one header; 209 generated source artifacts |
| Actual TCP execution | Old and expanded packages each complete 95,686 frames / 68 images and states / three endpoints | Default Gear filtered 48 kHz only; exact old/new conservation except measured tiers |
| Native execution | 2,980,431,691 native + 981 interpreted | Exactly 43 retirements move from interpreted to native on the same extended route |
| Native block work | 470,652 native / zero interpreted | Block retirements and total instruction work conserved |
| Retained prefix | All 39 original checkpoints exact through frame 94,800 | Guest/source/native counts, raw/processed PCM and restored six-byte code readback |
| Suffix capture | 886 frames / 26,993,285 retirements; 10,800 observed identities | Actual ABI 16 old/new captures, exact source identities and hits, no loss; composition is separate from execution proof |
| Route endpoint | Corridor traversal, boss combat, equipment-menu return; HP 20/40 | Boss alive; no equipment change or campaign victory |
| Assists | Zero new transactions | Inherited 709 transactions / 723 changed bytes remain disclosed |
| Digital audio | 76,771,220 output / 70,533,559 source frames | Processed hash `3837543589595640322`, raw-source hash `15217400529352030934`; zero runtime loss, exact same-profile PCM/WAV |
| Unknown CD | 54 `$FF` attempts / 54 accepted reference responses | Compatibility profile only; old 94,800-frame record remains 53 |
| New-package paced device | 773,361 submitted frames; zero runtime discard; final queue empty | Real stereo 48 kHz device, SDL numeric format 33056; 2,481 host drops, peak queue 1,518; separate bounded startup check |
| Paced controls and binding | Input, guest/window captures, source-clock/processing/timing/CD pause freeze and resume pass | Same-PID adjacent SDL, sanitized PATH, empty cwd; seven protected originals unchanged |
| Consumer tests | 339 pass / zero skips | Final full regression includes native-source/provenance and inherited PNG-context checks |
| Shared tests | 33 suites / 328 Python tests pass / zero skips | Unchanged checker on the retained empty-module desktop build; no fresh shared build |
| Cleanup | Approximately 119 MiB old plan plus separate approximately 63 MiB newer-intermediate plan | Owner-run only; neither executed; root CMD unchanged |

The final qualifier binds all eight source-profile provenance roles, verifies
actual suffix source identities and retired hits, retains all 39 prefix
checkpoints and compares all 68 extended states/images and three endpoints.
Inherited capture roots and exact PNG hashes are preserved. The original failed
qualifier output and earlier failed explorer remain immutable; the path-resolution
correction passed in a new output. No guest evidence was rewritten to pass it.

SDL submission counters are validated separately from cumulative guest PCM;
a checkpoint can precede output drain while guest audio remains exact.
The full route uses muted unthrottled presentation; the paced device check is
separate. No new independent headless retail route, listening, analog, hardware,
authentic reset, host-save persistence, boss victory or campaign claim is made.
The existing six-byte source exclusion stays interpreted across all variants.
All prior ABI 16 migration, three-mode and headless evidence is retained below.

## Retained ABI 16 compatibility baseline

ABI 16 is qualified on the retained 94,800-frame route. This remains a real
guarded C++/SDL hybrid build, with unseen code interpreted. The upgrade changes
shared compatibility semantics; it adds no new native-coverage or campaign claim.

| Evidence | Current result | Scope |
|---|---|---|
| Tool | `3bd06b5055c92e9f368aab7023098ff8aa796854`, ABI 16 / schema 1 | Exact clean canonical source, 54 files; no runtime fork |
| Regeneration | 208 translation units and one header | All 209 artifacts rehashed; only 208 ABI assertions change from 15 to 16; operations/guards/header/exclusions exact |
| Native execution | 2,953,438,406 native + 981 interpreted | 44,879 eligible identities / 57 full MPR contexts; 466,118 native blocks, zero interpreted; 981 guard misses |
| Actual TCP matrix | Three fresh packaged builds, each 94,800 frames / 39 image and state checkpoints / three endpoints | Legacy, default Gear and off; no new assists |
| Independent headless regression | Two fresh official ABI 16 headless builds/runs | Legacy and explicit Gear match same-profile desktop guest/source/native/CD/PCM/WAV exactly |
| Gear selection bridge | Desktop omits timing; headless explicitly selects Gear | Actual argv, descriptors and three-key selection metadata retained |
| ABI 15 conservation | Both same-profile routes retain every old guest/source/native/image/PCM/WAV value | Only the validated added CD diagnostic is handled separately; no IRQ/generation normalization |
| PCM | Gear hash `1852331864136332503`; legacy `13785118638779356764` | 76,060,360 output / 69,880,456 source frames, zero runtime loss; first 30-second WAV retained separately |
| Audio off | All exposed guest/source/native/CD state exact | No PCM, WAV or device-output diagnostics |
| Unknown CD diagnostics | 53 attempts, all opcode `$FF`, 53 accepted reference responses | Retained last CDB and supplying latch-write CPU/source origin; no unknown-operation semantics |
| Strict diagnostic | Separate prefix reaches the expected `$FF` bus fault | One attempt / zero accepted; not a full-route pass; natural OS exit is unverified |
| Paced device | 773,361 output frames; zero runtime discard; final queue empty | Adjacent SDL/same PID, sanitized PATH, empty cwd, TCP input/captures/pause/resume; 2,617 presentation drops distinct from source loss |
| Official project.run | Separate 60-frame dummy-SDL TCP smoke | 2,014,178 native / zero interpreted; 600-second descriptor bound; full routes instead use direct 1,800-second supervision |
| Consumer tests | 324 pass, zero skips | Includes actual frozen-16 BRK capture-loader and strict diagnostic/source/selection mutation checks |
| Shared tests | 33 suites / 328 Python tests pass, zero skips | Fresh empty-module embedded SDL build, unchanged shared checker |

Source SHA256 is
`720e3c1e980e3ad9d03b28cb4b31db696fe3bb27e687c0cf19bc3d0f3f1c9440`.
All seven original inputs, original ABI 13 profile and all prior generated files
remain unchanged. Entire restored six-byte source exclusion stays interpreted
across all variants: four identities / 981 profile hits, zero unsupported input.

The toolkit adds base PC Engine F8-FB work-RAM mirrors while retaining mapped
source identities, documented BRK behavior and guest-clock sprite collision/
overflow events independent of framebuffer presentation. It supports 234 opcode
encodings; 22 reserved slots remain traps. Independent Geargrafx evidence covers
3,040 BRK cases / 5,280 checkpoints per execution tier, 81 sprite cases /
125,922 checkpoints per video mode, 131,072 alias reads and four actual
instruction aliases. These finite profile checks do not certify hardware.

The route inherits 709 assist transactions / 723 changed bytes and adds none.
It includes Game Over/Continue recovery, without boss victory or campaign
completion. Unknown-command `gear-good`, BIOS-backed IPL entry and volatile
process-local BRAM remain visible limits. REQUEST SENSE remains unsupported;
CD origin is the last latch write supplying the initial byte before its ACK,
not an ACK-time or retirement trace. No independent retail-mix/listening,
analog, authentic reset, persistent host saves or physical-controller claim.

Exact prior source epochs and failed harness attempts remain private and
explicitly mapped; frozen historical receipts are not rewritten. Runtime and
final docs/config/launcher/publication graphs are separate. All owned consumer
test hosts are stopped. No cleanup was executed in this compatibility batch.

## Retained ABI 15 migration baseline

ABI 15 is qualified on the expanded 94,800-frame route. This is a real guarded
C++ module and compiled SDL host, with unseen code still interpreted. The
previous batch added 47 source identities and 3,461 native retirements; the
ABI migration preserves that coverage and adds no new native-execution claim.

| Evidence | Current result | Scope |
|---|---|---|
| Tool | `e0f67bf64fe670723acd4443b0da76f3bfe8276f`, ABI 15 / descriptor schema 1 | Clean exact source, 53 files, no runtime fork |
| Regeneration | 208 C++ translation units and one header | All 209 artifacts rehashed; only 208 ABI assertions change from 13 to 15, every operation/guard and source exclusion retained |
| Coverage | 44,879 eligible source identities / 57 full MPR contexts | 2,953,438,406 native + 981 interpreted retirements, 981 guard misses; 466,118 native block transfers, zero interpreted |
| Full TCP matrix | Three fresh official desktop builds; each completes 94,800 frames / 39 image and state checkpoints / 3 endpoints | Explicit legacy filtered 48 kHz, default Gear filtered 48 kHz and audio off; exact guest clocks/PC/all MPRs/fetch source/tier counts |
| Legacy bridge | Processed/raw-source PCM and bounded WAV exactly reproduce ABI 13 | 76,060,360 output / 69,880,456 source frames; PCM hash `13785118638779356764` |
| Gear reference | All PCM fields and WAV match a separately frozen ABI 15 headless run | Same frame counts, peak 13,355, zero runtime discard; PCM hash `1852331864136332503` |
| Gear source timing | Source frames equal `floor(ticks*44100/21477273)` at every checkpoint and endpoint | Output frames equal `floor(source_frames*160/147)`; 31-source-frame latency, no tail flush |
| Audio off | PCM/WAV/device telemetry absent; exposed guest/native/source state exact | No invented internal CDDA/latch telemetry or retail port-use claim |
| Paced Gear 48 kHz | 773,361 output frames, zero runtime loss, final queue empty | Actual default device stereo 48 kHz / SDL format 33056; same-PID adjacent SDL path/hash, sanitized PATH, empty cwd, TCP controls/captures/pause freeze/resume |
| Official project.run | Separate 60-frame TCP startup; 2,014,178 native / 0 interpreted | Dummy SDL, descriptor 600-second bound; separate from full direct-route 1,800-second consumer watchdog |
| Consumer tests | 283 pass, zero skips | Actual parser duplicate timing rejection, narrow frozen-headless two-key / consumer three-key metadata, clock-edge and artifact mutation checks |
| Shared tests | 30 suites / 316 Python tests pass, zero skips | Fresh empty-module embedded desktop build, unchanged shared checker |

The exact source SHA256 is
`38573f59cd17b1b9c640337ac6c1d9db80b3dc926d42312f8cedfd28d7959dd7`.
All seven protected originals, retained captures and old generated modules stay
unchanged. New sources are emitted through the upstream API from the original
ABI 13 profile; capture data is not relabeled. Compiled objects are rebuilt.
The whole restored six-byte source span remains excluded across all variants:
four identities / 981 original-profile hits; unsupported observations remain zero.

Default Gear timing uses ceiling-rational sample edges and held PSG DAC values.
Legacy timing must be selected explicitly to reproduce ABI 13 PCM. The default
Gear full-route raw-source hash is `12743162666852437487`, versus legacy
`4016269554691743388`. Both have 69,880,456 source frames. The first 30-second
WAV is unchanged because it does not reach the later timing-sensitive section;
full cumulative hashes and all 39 checkpoint PCM values verify that section.

The original helper used for the three actual runs is retained byte-for-byte.
A later parser-only change rejects duplicate timing flags. Actual single-mode
command namespaces and every non-parser runtime function remain equivalent;
the new parser is tested separately and is not described as a rerun of gameplay.
The actual early manifest epoch and every historical source epoch are likewise
preserved before documentation or current metadata changes.

Upstream independent evidence remains finite and distinct: the ABI 15 CDDA latch
matches nine authored cases /367 unique checkpoints with PCM on and off, before
mixer headroom. Retained ABI14 timing evidence covers 102 cases / 1,551 checkpoints /
75,137 stereo frames after integer mixer headroom. Its stopped-phase and
single-master-tick overdue-callback limits remain explicit. These do not observe
unexposed held-DAC/latch state in this retail route or certify hardware.

The route retains 709 assist transactions / 723 changed bytes from its prefix and
adds no new assists. Game Over/Continue recovery establishes no boss victory,
unassisted full encounter or campaign completion. The explicit gear-good
unknown-CD profile, BIOS IPL-entry sandbox and volatile process-local BRAM
remain compatibility limits. Physical-controller play, persistent host saves,
authentic reset and the full campaign are unfinished.

The root Play/Native Files commands expose the privately selected qualified
build without distributing game code or assets. Launcher readiness is checked
without opening a game. Cleanup is separate: automatic tool policy blocked the
reviewed old-intermediate deletion before execution; the owner-run command
retains its exact guarded plan. No cleanup deletion is claimed.

## Retained ABI13 native-coverage baseline

Native coverage now extends beyond the original first-boss approach through
normal combat, a rendered Game Over, Continue and full-health recovery. This
remains a bounded hybrid milestone; unvisited code and the full campaign are
unfinished.

| Evidence | Result | Scope |
|---|---|---|
| Current tool | `c5aa9a26125edabdbe98a68bf716bff6eacd310e`, ABI 13, schema 1 | Exact clean capture-only pin; no runtime fork or audio-semantics change |
| Expanded module | 44,879 identities / 57 full MPR contexts | 47 new identities; 208 translation units and one header built through the official shared project contract |
| Extended route | 94,800 frames, including 1,065 new normal-input frames | Same frozen TCP recipe on old and expanded modules; no new RAM edits |
| Guest reproduction | All 39 image/checkpoint states and three endpoints match | Exact PC, all eight MPRs, fetch bytes/physical identity and source generations |
| Native execution | 2,953,438,406 native + 981 interpreted | Total 2,953,439,387; 466,118 native block transfers, zero interpreted |
| Measured gain | 3,461 retirements move from interpreted to native | Compared with 2,953,434,945 native + 4,442 interpreted on the same extended route |
| Original prefix | All 25 original checkpoints remain exact through frame 93,735 | Guest/source/images, original native counts and raw/processed PCM match the frozen prior package |
| Source window | Frame 93,735 to 94,800; 12,138 observed identities / 32,946,624 retirements | Fresh paused restored-byte proof; exact actual start frame/ticks/counters; complete with zero loss/unreadable instructions |
| Observation composition | 44,883 identities across two retained epochs | Original totals preserved; multi-run provenance is separate from execution proof |
| Exclusions | Four identities / 981 profile hits remain excluded | Entire restored temporary-code span excluded across all mappings/variants; zero unsupported observations |
| Digital audio | Filtered 48 kHz processed and raw-source PCM exact throughout the extended route | 76,060,360 output frames; peak 13,355; zero runtime discard; cumulative PCM hash `13785118638779356764` |
| Bounded WAV | First 1,440,000 output frames / 30 guest seconds are byte-identical | The boot WAV does not reach the late frontier; checkpoint/cumulative PCM verifies that section |
| Packaged device check | Separate paced filtered 48 kHz run passes | Adjacent pinned SDL, empty working directory, sanitized PATH, TCP input/captures, pause freeze and resumed advancement |
| Consumer checks | 237 tests pass, zero skips | Capture boundary/proof, profile union, source conservation and qualification rejection cases |
| Shared checks | 28 suites / 294 Python tests, zero skips | Fresh empty-module embedded desktop build; unchanged shared checker |

The exact source SHA256 is
`740f6a5f87aa865c49d538d7c424a8e5b88e903cb022ea0cfab5ab0e387e4b36`
(53 relevant files). Clang 22.1.8, CMake 3.31.12, Ninja, Python 3.14.5 and
SDL 3.4.18 are the qualified local toolchain. All seven protected inputs,
the original capture and all 208 old module artifacts remain unchanged. No
owner installation or saves are used. Older evidence remains frozen through
explicit source-epoch preservation mappings.

## What the new qualification proves

The baseline and expanded packages use the same verified capture-only runtime,
inputs, audio profile, controls and assistance journal. The native qualifier
conserves retired instruction and block totals at every exposed observation,
then requires positive native gain overall and after the original endpoint.
Every source identity and its total hit count also match between the two fresh
window captures; only native/interpreted attribution changes. Complete logical
PC, all MPRs and exact physical/fetch bytes remain distinct across overlays.
Emission and source-union counts alone are never accepted as execution evidence.

Before the source window starts, fresh TCP readback proves the six original
bytes restored and the guest paused without retired work. The actual runtime
gate begins at frame 93,735, tick 33,650,360,835, before the next instruction.
The shared capture loader independently validates both raw captures. The same
six-byte source exclusion is retained across the complete composed profile.
All 709 inherited edit transactions / 723 changed bytes are checked against
observed instruction fetches. The added combat/failure/recovery section makes
no further RAM edits.

This is consumer-supervised route qualification with a 1,800-second watchdog
and official descriptor/build verification before and after. The shared
descriptor's 600-second project.run limit is not applied. A newly built module,
an executed route and independent-reference evidence remain separate tiers.
The new section is a same-runtime reproduction check; no independent retail
oracle or hardware qualification has been added for it.

## Audio and package limits

The current pin adds capture gating and leaves the prior ABI-13 DSP unchanged.
Its default is raw 44.1 kHz; filtered playback is opt-in. The extended comparison
uses filtered-v1 48 kHz. It preserves 69,880,456 source frames, raw PCM hash
`4016269554691743388` and source activity as well as processed output at every
checkpoint. The boot WAV retains the original first-30-second bytes. Runtime
loss is zero. Full route playback is hidden and unthrottled: SDL presentation
is intentionally muted while PCM generation continues. Submitted/dropped
presentation frames are therefore equal; this is separate from runtime loss.

The separate paced package check opens the default stereo device at 48 kHz,
SDL numeric format 33056, unmuted, with an empty final queue and no runtime
discard. Actual loaded SDL path/hash matches the adjacent packaged DLL. TCP
input, guest/window captures, source/PCM pause freeze and resume advance pass.
Device acceptance and exact PCM do not establish listening, analog loopback,
whole-mix independent retail parity or hardware correctness.

The prior raw 44.1 kHz and filtered 48 kHz packages retain their full original
93,735-frame route and separate matching headless-reference evidence. Raw PCM
hash `7177686580420813080` and filtered prefix hash `8515195911678413936`
remain exact. Prior paced checks cover both 44.1 and 48 kHz. The initial
audio-off ABI-12-to-13 bridge is retained; it was not rerun for this source-only
coverage expansion.

Independent Geargrafx 1.8.4 evidence retains its finite scope: 49,258 raw PSG
stereo pairs across 3,262 authored cases, raw ADPCM decoder/control state at
all 16 rates, 59,505 filtered PSG frames across 3,266 cases and 34,112 filtered
held-ADPCM frames across 17 cases. The ADPCM stop-edge phase limitation remains.
Separate authored FIR checks qualify the deterministic 64-tap, 160-phase Q30
resampler, with 31 source frames of latency, zero initial history and no tail
flush; they do not establish Geargrafx resampler parity. No later timing/audio
ABI is adopted by this batch.

## Native history and unfinished work

The initial original-route replay retired 5,050,558 native instructions
(0.17%). The first 2,048-identity module reached 95.34%; the prior
44,832-identity module reached 2,920,491,782 native + 981 interpreted on that
93,735-frame route. The expanded module retains that prefix exactly and adds
qualified source for the later failure/recovery paths. Its 981 interpreted
retirements remain associated with the excluded temporary-code span; unseen
overlays remain hybrid and unqualified.

The inherited prefix uses assistance. The new normal-input continuation
establishes no boss victory, unassisted full encounter or campaign completion.
The explicit gear-good response remains a visible condition for unknown CD
commands; it does not implement those operations. Startup is still the
BIOS-backed IPL-entry sandbox. Initial formatted blank BRAM is read-only and
guest SAVE/LOAD is volatile within one process. Persistent host saves,
authentic console reset, other hosts/controllers and the full game remain
unfinished.
