# Ys III native-port project

An incremental PC Engine CD native port of *Ys III: Wanderers from Ys* (USA),
built with [pcenginerecomp](https://github.com/rages4calm/pcenginerecomp).
**Development has reached the next boss beyond the Plate Mail cavern in Tigre Mine.**
The opening fight, fire and blue projectiles are captured; Adol is alive with
**82/100 HP** at frame **224,324**. The boss has not been defeated.
Power Ring, Crystal, Tablet and Plate Mail remain held; Plate Mail and Power Ring
are equipped.

Play uses the qualified **88,153-identity** build on frozen ABI29
[`31a6968`](https://github.com/rages4calm/pcenginerecomp/commit/31a69682345face7495862c90ce9387833027231).
Fast low-HP and multi-room transition sweeps found **311 new original source
identities** across five retained captures. All 311 are now compiled and freshly
exercised natively; all 87,842 prior compiled identities remain preserved.
Unvisited paths and source variants may still expose gaps.

History version 3 retains all 268 inherited originals and selection stages;
five new originals bring the ledger to 273, without rewriting raw bytes.
One new **22,570-frame authentic-reset opening** creates owning checkpoints,
then **five assisted native/repeat/reference windows** test low-HP room 102
and transitions 43→48, 84→85, 115→117 and 124→125 through TCP.
This is coverage discovery and verification; story progress stays at the living
Tigre Mine boss opening recorded above.

Cold, loader, room and audio primary windows total **924,458,334 fresh native /
zero interpreted instructions / zero guards**. Full source retirement maps,
RAM/RGB, digital PCM and complete CORE/HOST agree with reference, projecting
only four execution-tier counters. Native/repeat checkpoint bytes match.
Fresh captures witness **45,660 identities**; **42,493 emitted identities**
remain unexercised in this milestone. Whole-game native completion remains unproven.

Separate 600-frame paced native/reference audio checks remain hidden and
process-muted. SDL delivery accepts at least **441,440 fresh nonzero PCM
frames** per role with exact queue accounting and no unexpected active loss.
Listening and hardware equivalence remain unqualified.

Latest-toolkit layered coverage composition and the improved dark viewer were
exercised on two genuine retained source-bound layers. Original documents and
unmapped contexts remain explicit; advisory maps never authorize code admission
or prove new execution. The input explorer still requires a headless package;
this milestone uses qualified hidden desktop room controllers.

Typed checkpoint diagnostics and upstream rendering helpers are available.
Softness and persistence remain at zero; the original world view remains selected.
Game-specific widescreen, settings UI and persistent saves remain future work.
SAVE/LOAD menu exercise does not establish usable saves or cross-process
persistence. Unseen source variants retain fallback.

See [STATUS](docs/STATUS.md) for measured scopes and historical evidence.
Generated source, builds, game inputs and raw proof remain private.
The [remaster direction](docs/REMASTER_DIRECTION.md) records presentation,
controller and save improvements and their individual readiness.

## Play the local build

In a prepared checkout, double-click **Play Ys III.cmd**. Press Enter/Run at
the System Card menu, choose Beginning, then Proceed at the blank-BRAM prompt.
**Native Files.cmd** opens the selected generated C++ folder. A fresh clone
needs owner-supplied media and a qualified private build; generated game source,
assets, captures and saves are excluded from Git.

Arrows move; Z jumps (button I), X attacks (button II). Shift opens the
Command menu (Select), and Enter is Run. Space pauses, F11 toggles fullscreen
and Esc exits. The launcher verifies the selected inputs, module, runtime and
adjacent SDL package; it downloads and installs nothing.
`python scripts/play_local.py --info` checks readiness without opening a game.
Guest saves are volatile; cross-process game saves are not implemented.

**Controllers:** the host automatically uses the first SDL-recognized gamepad,
including one connected during play. Keep the game window focused.

| Controller input | Ys III action |
| --- | --- |
| D-pad or left stick | Move |
| A / Cross (bottom face button) | Jump / button I |
| B / Circle (right face button) | Attack / button II |
| Back / Select | Command menu |
| Start | Run / confirm |

Keyboard controls remain available for pause, fullscreen and exit. The shared
host's virtual-device checks cover mapping, hot-plugging and input release;
physical-controller verification is separate.

The build [ABI29 toolkit](https://github.com/rages4calm/pcenginerecomp/commit/31a69682345face7495862c90ce9387833027231)
provides mixed live-overlay and history preparation, feedback, shared emission
and audited additive checkpoint continuation. It also supplies optional title
adapters and operation-local verified-input reuse; game enhancements still need
consumer implementation. Shared CPU/device semantics and generation remain upstream; this project
owns game configuration, coverage and verification. The previous qualified
ABI29 package is retained compactly for explicit rollback restoration.

## Audio and checkpoints

Ordinary restore requires exact-build checkpoints and explicit reference capability.
The selected package has a new short cold baseline and restores only its own
checkpoints. Earlier SDK checkpoints remain with their original packages;
the old campaign and B067 Tigre Mine progression are historical evidence.
Future additive extensions may use the supported continuation API under the
same frozen SDK/compiler/machine contract. ABI28 checkpoints are never imported.

Native/repeat/reference checkpoint comparisons cover complete CORE/HOST, with
only the four execution-tier counters normalized for reference. Native/repeat
checkpoint bytes match. All discovery tests stay hidden and muted; separate
paced checks verify actual process-muted SDL delivery. Numerical PCM and bounded
device delivery do not establish listening or hardware equivalence.

The selected `nec-invalid` CD policy returns an invalid-command response with
sense for unknown commands. It does not implement those operations. Historical
`gear-good` qualifications keep their original compatibility labels; that response
profile is not selected. Default synthesized Q remains in use for this disc.

## Build without game inputs

Requires Python 3.11+, CMake 3.20+, a C++20 compiler, Ninja and Git.

```sh
git clone -c core.autocrlf=false https://github.com/rages4calm/pcenginerecomp .deps/pcenginerecomp-current70
git -C .deps/pcenginerecomp-current70 checkout --detach 31a69682345face7495862c90ce9387833027231
cmake -S . -B build -G Ninja -DCMAKE_BUILD_TYPE=Release -DCMAKE_CXX_COMPILER=clang++
cmake --build build --parallel 4
ctest --test-dir build --output-on-failure
```

The default empty-module host uses interpreted execution. Public tests use
authored synthetic fixtures, without game inputs.
See [status](docs/STATUS.md), [development](docs/DEVELOPMENT.md) and
[toolchain.json](toolchain.json) for measured scopes and historical milestones.

Owner inputs remain read-only. **Clean Old Build Files.cmd** removes unbound
compiler intermediates with visible progress and a private receipt; use
`--no-pause --preview` to review without deleting. This command handles compiler
files; it does not retire historical test runs. The current qualified build stays
ready to use; at most one prior package is retained compactly. Selected closed
verification records and replay inputs are compressed with per-file hashes and
an index. Temporary restored inputs are released after use. Obsolete raw test
runs are retired while preserving summaries; they are no longer full raw proofs.
Obsolete build copies are deleted rather than moved elsewhere on the drive.
GitHub contains authored source and cannot restore excluded private artifacts.

Authored code is MIT licensed; that grants no rights to game, firmware or
game-derived output.
