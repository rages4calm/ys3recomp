# Ys III native-port project

An incremental PC Engine CD native port of *Ys III: Wanderers from Ys* (USA),
built with [pcenginerecomp](https://github.com/rages4calm/pcenginerecomp).
**Development has reached the next boss beyond the Plate Mail cavern in Tigre Mine.**
The opening fight, fire and blue projectiles are captured; Adol is alive with
**82/100 HP** at frame **224,324**. The boss has not been defeated.
Power Ring, Crystal, Tablet and Plate Mail remain held; Plate Mail and Power Ring
are equipped.

Play uses the qualified **141,907-identity** build (batch 129) on toolkit
[`7e59e51`](https://github.com/rages4calm/pcenginerecomp/commit/7e59e51). The ending and staff roll
run fully native (see [STATUS](docs/STATUS.md)). The batch-78 build introduced 227 operand-live
sites, so runtime-patched operands compile natively even in variants never recorded.
A first attempt that also dropped the recorded variants fell back 9,334 times in one
room (toolkit #102) and was not published.
**105,271** of its native instructions are now declared from a numbers-only map of
the player's own disc (which instruction, which disc file and address; no game
bytes). Only 32,355 still come from recorded runs, from 239 captures instead of 576:
14,653 runtime-patched operand variants at 245 code sites, 17,483 System Card ROM
instructions, 117 work-RAM instructions and 102 others. Nothing was lost from the
previous build. Toolkit issue #99 (operand-live sites) and the BIOS routine
replacement will retire most of that remainder.

A fresh 22,570-frame opening from reset passes native, repeat and reference
(652,222,842 native / zero interpreted / zero guards), paced audio passes, and a
136-selector room sweep on 9 parallel guests runs 6,236,141,094 native and zero
interpreted instructions with zero guard misses. Code reached only through later
story states, bosses or cutscenes can still fall back to the (correct but slower)
interpreter. Whole-game completion, listening and hardware parity remain unqualified.

Typed checkpoint diagnostics and upstream rendering helpers are available.
Softness and persistence remain at zero. The Ys III port renderer adds a 4x HD
frame and status bar, smooth scrolling and in-between frames to the original 4:3
picture (no widescreen: the game creates characters only inside its own view). The launcher provides settings and persistent saves.
SAVE/LOAD menu exercise does not establish usable saves or cross-process
persistence. Unseen source variants retain fallback.

See [STATUS](docs/STATUS.md) for measured scopes and historical evidence.
Generated source, builds, game inputs and raw proof remain private.
The [remaster direction](docs/REMASTER_DIRECTION.md) records presentation,
controller and save improvements and their individual readiness.

## Companion launcher

`launcher/` is a [Companion Launcher](https://github.com/rages4calm/companion-launcher)
0.2.0 game adapter. It offers the display options the native host implements
(picture mode, filter, window size, fullscreen, GPU shader presets and their
strengths, softness, phosphor persistence), keyboard bindings for every Ys III
action, and controller number, deadzone and button mapping. Play writes a host
input profile and a settings file, then starts `scripts/play_local.py --settings`.
That script passes every option through the toolkit's own presentation validator,
keeping the verified launch chain. The first launch after a change verifies the
whole build; later launches re-hash every bound file and start in seconds.

```powershell
dotnet build launcher -c Release
```

**Saves persist** when "Keep saves between sessions" is on (the default). Play runs
inside the toolkit's locked BRAM session: a new slot starts from the toolkit's
formatted first-run seed, and the game's backup memory is published atomically only
after a clean, orderly exit. The previous save is copied to `saves/backups/` first,
and the last 10 are kept. A crash or forced kill never replaces a save. The save is
bound to the exact disc/firmware and to the documented vanilla save-layout contract
in `scripts/play_local.py`; a mod that changes save interpretation must change it.

The launcher also offers an Enhanced or Original picture, HD, smooth motion and refresh-rate options, EXP
and gold boosts (Off, 2x, 4x, 8x, 16x) and hotkeys.

**Companion install (local only):** `dotnet publish launcher -c Release -o "%USERPROFILE%\Games\Ys III Companion\v<version>"`,
then `python -B scripts/make_package.py` with the same folder installs the game beside the launcher (the
launcher plays from its own folder; refreshing replaces only the game's files). Icons are hand-drawn SVGs (`launcher/*-icon.svg`); run
`python -B scripts/make_icons.py` before publishing to render the `.ico` files.

**Private package:** `python -B scripts/make_package.py OUT_DIR` copies the selected
build, its DLLs, the owner's disc image and System Card data, the boot state and the HD
art into one folder with a small runner (`runner/play.py`, standard library only). Point
the launcher's project folder at it to play without this checkout, the toolkit or the
build tools; every file is checked against package.json before each launch. It contains
the game: keep it on the owner's own PC.

**Player-side setup:** `scripts/make_setup_profile.py` writes a numbers-and-hashes-only
`pce-port-setup-1` profile for the toolkit's port kit. A kit made from it builds the game
on another owner's PC from their own disc and System Card, with no shipped game code.

**Playtest mode (local only):** create `diagnostics\on.txt` in the private package folder
(or `.local\diagnostics\on.txt` in a checkout). While it exists, each session writes a
crash-safe log of code that ran in the interpreter, and keyboard **B** marks a problem: a
numbered save state, a screenshot and a log line with the area and HP, with "MARKED N" on
screen. Play never pauses. Delete the file to turn it off. The logs feed the next build.

**In-game options:** press Esc, or hold Back and press Start on a controller, to pause
and open the options menu. HD frame, smooth motion, dedither and fullscreen
change at once. Boosts, the refresh choice and the shader are saved for the next launch
(marked `*`). Choices made in game are applied at the next launch; for each setting,
whichever was changed last, in the launcher or in game, wins. Player-side setup is
planned in [the remaster direction](docs/REMASTER_DIRECTION.md).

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
Without `--save-dir` (the launcher passes it), guest saves are volatile.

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

The build [ABI29 toolkit](https://github.com/rages4calm/pcenginerecomp/commit/2caa1030a3c27a150ca1b628744ef25d3d4def7e)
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
git clone -c core.autocrlf=false https://github.com/rages4calm/pcenginerecomp .deps/pcenginerecomp-2caa103
git -C .deps/pcenginerecomp-2caa103 checkout --detach 2caa1030a3c27a150ca1b628744ef25d3d4def7e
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
