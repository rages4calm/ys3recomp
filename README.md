# Ys III native-port project

An incremental PC Engine CD native port of *Ys III: Wanderers from Ys* (USA),
built with [pcenginerecomp](https://github.com/rages4calm/pcenginerecomp).
**Development has reached the next boss beyond the Plate Mail cavern in Tigre Mine.**
The opening fight, fire and blue projectiles are captured; Adol is alive with
**82/100 HP** at frame **224,324**. The boss has not been defeated.
Power Ring, Crystal, Tablet and Plate Mail remain held; Plate Mail and Power Ring
are equipped.

Play now uses the qualified **86,229-identity** build on the frozen ABI29
[`53bbeef`](https://github.com/rages4calm/pcenginerecomp/commit/53bbeefc5a2d99076c30171cd2868404b42e5ce6)
toolkit. A fast five-room sweep closes **390 new native gaps**, promoting all
**66,903 previously interpreted retirements** at their exact original source
identities and counts. The five native windows retire **154,858,048 native /
zero interpreted instructions / zero guards**.

Fresh isolated native, repeat and independent-reference runs agree on complete
RAM, endpoint RGB, digital PCM and CORE/HOST, with only four execution-tier
counters normalized. Native/repeat checkpoint bytes match exactly. Verified
room-loader and living-only HP assists extend two tests to 1,200 frames; two
others reach room transitions, and the fifth exercises death. These are assisted
coverage tests, not complete-room or campaign claims.

The expanded package continues the prior build's checkpoints through audited
same-SDK admission, then creates its own checkpoints with **zero guest
advancement** and exact imported-state equality. Subsequent tests use ordinary
own-package restores. Imported progression stays historical; this batch does
not replay the cold route or the full 136-selector matrix.

Separate 600-frame paced native/reference audio checks pass from the safe
pre-boss checkpoint. Each generates 442,281 fresh PCM frames, and the actual
process-muted SDL device accepts at least **441,415 fresh nonzero frames**.
No active overflow or unexpected clear occurs; planned stop-tail clears remain
explicit. Listening and hardware parity remain unqualified.

The catalogue contains **86,229 emitted / 86,099 observed / 2,619 declared**
identities, including 130 declared-only. This bounded milestone freshly witnesses
**16,829 native identities** in the new binary; 69,400 emitted identities were not
exercised here. The prior build's wider cold-route evidence remains separately
bound and is not counted as fresh execution. Unseen variants retain fallback.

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

The build [ABI29 toolkit](https://github.com/rages4calm/pcenginerecomp/commit/53bbeefc5a2d99076c30171cd2868404b42e5ce6)
provides mixed live-overlay and history preparation, feedback, shared emission
and audited additive checkpoint continuation. It also supplies optional title
adapters and operation-local verified-input reuse; game enhancements still need
consumer implementation. Shared CPU/device semantics and generation remain upstream; this project
owns game configuration, coverage and verification. The previous qualified
ABI29 package is retained compactly for explicit rollback restoration.

## Audio and checkpoints

Ordinary restore requires exact-build checkpoints and explicit reference capability.
The new recovery-built package establishes a fresh cold baseline and restores
only its own checkpoints. The adopted SDK includes the
[issue 60 recovery-reader fix](https://github.com/rages4calm/pcenginerecomp/issues/60).
The new preparation and cold baseline are qualified. Future audited additive
extensions can use the same frozen SDK and supported continuation API; this
milestone uses ordinary owning-package restores. A newer controller alone
cannot admit older 2143123/62c706c packages. Historical cache-producer
continuations keep their original scope. Original ABI28 captures remain source
evidence; their checkpoints are never imported into ABI29.

The new package's 120-frame native/repeat/reference forks execute 3,743,555
instructions per run, with zero native fallback and zero guards. Native/repeat
checkpoint bytes match exactly. Native/reference full CORE/HOST matches with only
four execution-tier counters normalized; guards remain strict. Its 600-frame
paced native/reference checks execute 18,728,072
instructions each and generate 442,281 fresh PCM frames. The real SDL queue
accepts at least 441,856 fresh nonzero frames, with zero observed active drops;
planned pause tails are 388 native / 388 reference frames. These processes stay
hidden and muted. Fresh typed comparisons and the three selected room cases
pass; the prior full matrix remains historical evidence. Numerical PCM
and bounded SDL delivery do not establish listening or
hardware equivalence.

The selected `nec-invalid` CD policy returns an invalid-command response with
sense for unknown commands. It does not implement those operations. Historical
`gear-good` qualifications keep their original compatibility labels; that response
profile is not selected. Default synthesized Q remains in use for this disc.

## Build without game inputs

Requires Python 3.11+, CMake 3.20+, a C++20 compiler, Ninja and Git.

```sh
git clone -c core.autocrlf=false https://github.com/rages4calm/pcenginerecomp .deps/pcenginerecomp-current66
git -C .deps/pcenginerecomp-current66 checkout --detach 53bbeefc5a2d99076c30171cd2868404b42e5ce6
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
