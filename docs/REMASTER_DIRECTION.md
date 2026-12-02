# Ys III remaster direction

The target is a polished native PC remaster that preserves Ys III's character,
art and gameplay while making the complete experience comfortable on modern
displays and controllers. Full native coverage and game progression continue
alongside presentation work.

## Presentation

- Render additional world content for true widescreen. Adapt camera bounds,
  room edges, sprites and HUD placement together. Preserve an original-view
  option and handle menus, dialogue, transitions and cutscenes deliberately.
- Offer crisp integer scaling, fractional square pixels and clear aspect
  choices. Label stretched output accurately.
- Make Sharp, CRT, Smooth and LCD shaders optional choices with consistent
  previews and readable text. Keep presentation settings separate from guest
  simulation and original digital audio.
- Give options, prompts and overlays a coherent visual style that suits the
  game's art. Check small windows, fullscreen and high-DPI displays.

## Controls and everyday use

- Provide controller-friendly options, readable button prompts and consistent
  navigation, with keyboard support and configurable bindings.
- Implement dependable process-independent saves with a defined local format,
  recovery behavior and tests. Current guest BRAM is volatile. Owner inputs and
  existing saves remain protected.
- Keep startup, settings and returning to play straightforward. Packaging and
  first-run setup must explain the required owner-supplied media clearly.

## Planned launcher and game options

Integrate CompanionLauncher for a consistent startup/settings flow.

The only gameplay options are the EXP and gold gain boosts: each starts at 1x
(off) with 2x, 4x, 8x and 16x choices. They are implemented in the Ys III title
adapter by scaling the reward amount on entry to the game's own add routines,
saturating as the original does, so totals are never frozen or rewritten.

There will be no infinite HP, god mode or invulnerability option of any kind,
including a longer post-hit invulnerability window. Changing damage rules could
break scripted story fights and events, so it is out of scope.

The selected toolkit provides the supported
[title-adapter and launch-settings API](https://github.com/rages4calm/pcenginerecomp/blob/2143123c0b9fa9fec064c55dad14973dfc6eca5b/docs/TITLE_ADAPTERS.md),
completing [toolkit issue 47](https://github.com/rages4calm/pcenginerecomp/issues/47).
Keep the vanilla native-coverage package adapter-free;
qualify enhancements separately because adapter-bearing packages cannot use
cross-package continuation in this API version. Initial settings and enhanced
checkpoint state are bound together; pristine behavior remains the default.
The in-game options menu uses the toolkit's menu support
([toolkit issue 172](https://github.com/rages4calm/pcenginerecomp/issues/172)). The
toolkit owns opening, pausing, navigation, applying and saving. Ys III declares its
items and draws the menu in the HD frame's own art and colours. recomp-ui's runtime
overlay was not adopted because its renderer backend targets SDL2 and the host uses
SDL3. Presentation callbacks are not gameplay mutation hooks; do not fork the
shared runtime to expose unfinished options.

## Implementation and acceptance

Use the shared toolkit's desktop presentation, renderer callbacks, controller
support and development APIs. Ys III owns the game-specific world renderer,
camera and HUD adaptation. Shared defects belong upstream after local diagnosis;
do not maintain a private runtime fork.

For presentation-only changes, compare the same owning-build checkpoint and
bounded inputs across modes. Guest CPU, RAM, source identities, clocks and PCM
must agree; inspect both the original guest image and the final presented image.
Test real scene boundaries and controller flows before calling a feature ready.
Reuse completed route checks when their exact contracts remain unchanged.

The selected ABI29 toolkit contains presentation/widescreen callbacks, immutable
scene-layer composition, tilemap sampling and completed-frame effect helpers.
Optional softness and persistence default to zero and remain disabled here.
The burst-border correction and typed checkpoint reports are available; they
do not constitute a Ys III options UI.

Implemented in the Ys III port renderer: a 16:9 widescreen world view drawn from
the game's own room data (the original view stays available), a 4x HD frame and
status bar whose numbers are read from the game's own tiles, smooth scrolling at
the game's own camera position, and display-paced in-between frames down to a
quarter pixel with per-layer parallax. Each falls back to the original image
whenever the frame cannot be reproduced exactly. Saves persist between
sessions through the launcher, and an in-game options menu pauses the game to
change settings. Player-side setup and packaging are future work. Bounded native route qualification does not establish
full-game or campaign completion. Publication to a storefront is a separate task.
