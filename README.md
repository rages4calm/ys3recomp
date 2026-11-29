# Ys III native-port project

An incremental PC Engine CD native port of *Ys III: Wanderers from Ys* (USA),
built with [pcenginerecomp](https://github.com/rages4calm/pcenginerecomp).
**Development has reached the next boss beyond the Plate Mail cavern in Tigre Mine.**
The opening fight, fire and blue projectiles are captured; Adol is alive with
**82/100 HP** at frame **224,324**. The boss has not been defeated.
Power Ring, Crystal, Tablet and Plate Mail remain held; Plate Mail and Power Ring
are equipped.

Play uses the qualified **93,588-identity** build on frozen ABI29
[`31a6968`](https://github.com/rages4calm/pcenginerecomp/commit/31a69682345face7495862c90ce9387833027231).
A broad fast sweep of **136 starting selectors** tested bounded ordinary-input
transitions and combat paths. It found **5,435 original fallback identities**;
the selected 72 assisted phase windows now pass native/repeat/reference
verification through TCP. The catalogue preserves all 88,153 prior identities
and adds 5,435 genuine original keys, all freshly executed natively.
36 windows replay their full original routes; 36 stop at authenticated
original boundaries after the final fallback. Every original fallback
key/count is promoted exactly. The omitted native-only tails are not
replayed or claimed. This omits 20,000 original exercise frames per role; no
host wall-time speedup is inferred.
Unvisited flags and source variants may still expose gaps.

History version 3 preserves all 273 inherited originals and selection stages;
72 new originals bring the ledger to 345, without rewriting raw bytes.
One new **22,570-frame authentic-reset opening** creates owning checkpoints.
The runtime SDK remains unchanged; no earlier-package checkpoint is rebound.
Story progress remains the living Tigre Mine boss opening recorded above.

Cold, loader, selected phases and audio primary windows total **3,817,310,192 fresh
native / zero interpreted instructions / zero guards**. Full source retirement
maps, RAM/RGB, digital PCM and complete CORE/HOST agree with reference,
projecting only four execution-tier counters. Native/repeat checkpoint bytes
match. Fresh captures witness **71,748 identities**; **21,840 emitted identities**
remain unexercised in this milestone. This is not whole-game native completion.

Separate 600-frame paced native/reference audio checks stay hidden and
process-muted. SDL accepts at least **441,523 fresh nonzero PCM frames** per
role with exact queue accounting and no unexpected active loss. Listening and
hardware parity remain unqualified.

The newer tested toolkit [`ea11f01`](https://github.com/rages4calm/pcenginerecomp/commit/ea11f01c44d7c70661eb1f86f9b0e966ee91372c)
was reviewed separately. Its startup-stack analysis applies to HuCard boot
sources, not Ys III's CD overlays; the qualified runtime remains SDK31a6968.
Advisory analysis and toolkit checks do not prove new game execution.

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
