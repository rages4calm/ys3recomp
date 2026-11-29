# Ys III: Wanderers from Ys Companion

Generated from Companion Launcher 0.2.0. Shared implementation lives in the packages;
`GameAdapter.cs` supplies this game's behavior. No engine, ROM or game assets are included.

Build with `dotnet build -c Release`, then run the executable in `bin/Release/net8.0-windows`.
Use `--smoke-test <fresh-folder>` to render the declared pages without starting a game.

Set the native executable path under Game and Apply. This starter launches it with no arguments.
Before real integration, implement the engine's native settings translation, data/session arguments,
asset readiness and optional setup. Do not add controls for features the engine does not implement.

The local Companion packages are pinned to 0.2.0 in `nuget.config`; nuget.org supplies
Microsoft framework packs if the installed SDK needs them. Keep `packages.lock.json`
after the first restore; use `dotnet restore --locked-mode` in CI. Distribute that package version
or configure your own feed for another machine; the generated project does not copy the shared source.

New settings go under `CompanionGames/ys3/original/original/unseeded` in local application data.
`COMPANION_DATA_ROOT` can select an isolated test root. Native saves remain the adapter's responsibility.

For achievements, use the sibling CompanionAchievements SDK, define a game-specific catalog,
and emit completed gameplay events. The launcher reads progress; it never awards achievements.
