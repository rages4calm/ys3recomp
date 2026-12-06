using System.Text.Json;
using Companion.Launcher.Core;
using Companion.Launcher.Updates;

// Ys III adapter. Every option here maps to something the native host already implements;
// unimplemented features (rebindable hotkeys, fast-forward, cheats) are not offered yet.
public sealed class GameAdapter : JsonGameAdapterBase, IUpdatableGame
{
    // Releases are published on this project's GitHub page; each zip carries a SHA-256 the updater verifies.
    public UpdateSource UpdateSource { get; } = new("rages4calm", "ys3recomp",
        new Dictionary<string, string> { ["windows-x64"] = "ys3-companion-{version}-windows-x64.zip" }, "ys3.Companion.exe");

    public string UpdateDataDirectory => Path.Combine(DataRoot, Definition.Id);

    private static ChoiceItem C(string value, string label) => new(value, label);

    // Guest actions Ys III uses, in toolkit action names, with the original keyboard defaults.
    internal static readonly (string Action, string Label, string Keys, string Pad)[] Actions =
    {
        ("i", "Jump (button I)", "Z", "south"),
        ("ii", "Attack (button II)", "X", "east"),
        ("select", "Command menu (Select)", "Left Shift, Right Shift", "back"),
        ("run", "Run / confirm", "Return", "start"),
        ("up", "Up", "Up, Keypad 8", "dpup"),
        ("right", "Right", "Right, Keypad 6", "dpright"),
        ("down", "Down", "Down, Keypad 2", "dpdown"),
        ("left", "Left", "Left, Keypad 4", "dpleft"),
    };

    internal static readonly string[] PadButtons =
        { "south", "east", "west", "north", "back", "start", "leftshoulder", "rightshoulder", "dpup", "dpright", "dpdown", "dpleft" };

    internal static readonly Dictionary<string, string> PadLabels = new()
    {
        ["south"] = "A / Cross (bottom)", ["east"] = "B / Circle (right)", ["west"] = "X / Square (left)", ["north"] = "Y / Triangle (top)",
        ["back"] = "Back / Select / Share", ["start"] = "Start / Options", ["leftshoulder"] = "Left bumper (LB / L1)",
        ["rightshoulder"] = "Right bumper (RB / R1)", ["dpup"] = "D-pad up", ["dpright"] = "D-pad right", ["dpdown"] = "D-pad down", ["dpleft"] = "D-pad left",
    };

    // Kept short on purpose, like the other Companion launchers: the in-game options menu (Esc) holds the finer
    // display choices (HD frame, smooth motion, dedither, refresh). Defaults are the full modern presentation.
    private static IEnumerable<OptionDefinition> Options()
    {
        yield return new("game.saves", "Game", "Keep saves between sessions", OptionKind.Boolean, OptionValue.From(true),
            "Your saves are kept after you quit, and the last 10 are backed up.");
        var boosts = new[] { C("1", "Off"), C("2", "2x"), C("4", "4x"), C("8", "8x"), C("16", "16x") };
        yield return new("game.exp_boost", "Game", "EXP boost", OptionKind.Choice, OptionValue.From("1"),
            "Multiplies EXP from enemies. Off plays the original game.", Choices: boosts);
        yield return new("game.gold_boost", "Game", "Gold boost", OptionKind.Choice, OptionValue.From("1"),
            "Multiplies gold from enemies and chests. Shop prices are unchanged.", Choices: boosts);

        // No widescreen: the game creates characters only inside its own picture, so wider views showed scenery without
        // them (B129 playtest). "auto" (the old default) keeps its key, so saved settings carry over.
        yield return new("display.view", "Display", "Picture", OptionKind.Choice, OptionValue.From("auto"),
            "Enhanced adds the HD frame and smooth scrolling to the original 4:3 picture.",
            Choices: new[] { C("auto", "Enhanced"), C("guest", "Original") });
        yield return new("display.shader", "Display", "Shader", OptionKind.Choice, OptionValue.From("sharp"),
            "The look of the picture. Sharp is clean and modern; CRT and LCD imitate old screens.",
            Choices: new[] { C("sharp", "Sharp"), C("smooth", "Smooth"), C("crt", "CRT"), C("crt-mask", "CRT with aperture mask"), C("lcd", "LCD"), C("mono", "Monochrome"), C("off", "Off") });
        yield return new("display.fullscreen", "Display", "Fullscreen", OptionKind.Boolean, OptionValue.From(true), "F11 also switches in game.");
        // "display.window", not the old numeric "display.scale": settings saved by earlier launchers keep that number.
        yield return new("display.window", "Display", "Window size", OptionKind.Choice, OptionValue.From("4"),
            "Size of the window when not fullscreen.",
            Choices: new[] { C("2", "Small"), C("3", "Medium"), C("4", "Large"), C("5", "Extra large") });

        foreach (var (action, label, keys, _) in Actions)
            yield return new($"key.{action}", "Keyboard", label, OptionKind.Text, OptionValue.From(keys),
                "Key names separated by commas, such as Z or Left Shift.");

        var buttons = PadButtons.Select(b => C(b, PadLabels[b])).ToArray();
        foreach (var (action, label, _, pad) in Actions)
            yield return new($"pad.{action}", "Controller", label, OptionKind.Choice, OptionValue.From(pad), "Controller button for this action.", Choices: buttons);
    }

    // Hotkey action, label, default key, controller button (held with Back).
    internal static readonly (string Action, string Label, string Key, string Pad)[] Hotkeys =
    {
        ("quick_save", "Quick save", "F5", "rightshoulder"), ("quick_load", "Quick load", "F9", "leftshoulder"),
        ("fast_forward", "Fast-forward (hold)", "Tab", "righttrigger"), ("screenshot", "Screenshot", "F12", "north"),
        // In-game options menu (toolkit #172); it pauses the game and offers Quit, so it may take Escape.
        ("menu", "Options menu", "Escape", "start"),
    };

    private static readonly GameDefinition Game = new(
        "ys3", "Ys III: Wanderers from Ys",
        "Native PC port. Each launch verifies the qualified build before it starts.",
        Options().ToArray(),
        Branding: new LauncherTheme("#0E0B10", "#1C1520", "#C9963B", "#F3ECE0", "#A99F92"));

    public GameAdapter(string? dataRoot = null) : base(Game, new[] { new ProfileDescriptor("original", "Original", "original") }, dataRoot ??
        Environment.GetEnvironmentVariable("COMPANION_DATA_ROOT") ?? CompanionDataPaths.DesktopRoot()) { }

    internal static string DefaultCheckout()
    {
        // Installed beside a private package (Games\Ys III Companion\<version>): play from its own folder.
        if (IsPackage(AppContext.BaseDirectory)) return Path.TrimEndingDirectorySeparator(AppContext.BaseDirectory);
        // launcher/bin/<configuration>/net8.0-windows -> repository root.
        var dir = new DirectoryInfo(AppContext.BaseDirectory);
        for (var i = 0; i < 6 && dir != null; i++, dir = dir.Parent)
            if (File.Exists(Path.Combine(dir.FullName, "scripts", "play_local.py"))) return dir.FullName;
        return "";
    }

    internal static bool IsPackage(string folder) =>
        File.Exists(Path.Combine(folder, "runner", "play.py")) && File.Exists(Path.Combine(folder, "runner", "package.json"));

    private static string S(IReadOnlyDictionary<string, JsonElement> v, string id) => v[id].GetString() ?? "";
    private static int I(IReadOnlyDictionary<string, JsonElement> v, string id) => v[id].GetInt32();

    internal static List<string> SplitKeys(string text) =>
        text.Split(',', StringSplitOptions.RemoveEmptyEntries | StringSplitOptions.TrimEntries).ToList();

    public override IReadOnlyList<string> ValidateCustom(ProfileDescriptor profile, IReadOnlyDictionary<string, JsonElement> values)
    {
        var errors = new List<string>();
        var owner = new Dictionary<string, string>(StringComparer.OrdinalIgnoreCase);
        foreach (var (action, label, _, _) in Actions)
        {
            var keys = SplitKeys(S(values, $"key.{action}"));
            if (keys.Count > 4) errors.Add($"{label}: at most four keys.");
            foreach (var key in keys)
            {
                if (key.Length > 32 || key.Any(ch => ch > 127)) errors.Add($"{label}: '{key}' is not an SDL key name.");
                else if (key is "Escape" or "Space" or "F11") errors.Add($"{label}: {key} is reserved by the game window.");
                else if (owner.TryGetValue(key, out var other)) errors.Add($"{key} is used by both {other} and {label}.");
                else owner[key] = label;
            }
        }
        var pads = new Dictionary<string, string>();
        foreach (var (action, label, _, _) in Actions)
        {
            var button = S(values, $"pad.{action}");
            if (pads.TryGetValue(button, out var other)) errors.Add($"Controller button {button} is used by both {other} and {label}.");
            else pads[button] = label;
        }
        return errors;
    }

    public override Readiness CheckReady(ProfileDescriptor profile, IReadOnlyDictionary<string, JsonElement> values)
    {
        var checkout = DefaultCheckout();
        if (!Path.IsPathFullyQualified(ResolvePython()))
            return new(false, "Python 3.11 or newer is needed to check the game before it starts; install it from python.org.");
        // A private package made by scripts/make_package.py plays without the project folder.
        if (Path.IsPathFullyQualified(checkout) && IsPackage(checkout))
            return new(true, "Ready (package). Each launch checks the package's files before it starts.");
        if (!Path.IsPathFullyQualified(checkout) || !File.Exists(Path.Combine(checkout, "scripts", "play_local.py")))
            return new(false, "The game files are missing beside the launcher; reinstall the Ys III Companion.");
        if (!File.Exists(Path.Combine(checkout, ".local", "launcher", "selection.json")))
            return new(false, "No qualified native build is selected in this project folder yet.");
        return new(true, "Ready. The first launch after an update verifies the whole build (about two minutes); later launches start in seconds.");
    }

    internal static Dictionary<string, object> InputProfile(IReadOnlyDictionary<string, JsonElement> values)
    {
        var keyboard = new Dictionary<string, List<string>>();
        var buttons = new Dictionary<string, string>();
        foreach (var (action, _, _, _) in Actions)
        {
            keyboard[action] = SplitKeys(S(values, $"key.{action}"));
            buttons[action] = S(values, $"pad.{action}");
        }
        var slot = new Dictionary<string, object>
        {
            ["port"] = 0, ["keyboard"] = keyboard,
            ["gamepad"] = new Dictionary<string, object> { ["index"] = 0, ["deadzone"] = 16000, ["buttons"] = buttons },
        };
        var hotKeyboard = new Dictionary<string, List<string>>();
        var hotPad = new Dictionary<string, object> { ["index"] = 0, ["modifier"] = "back" };
        foreach (var (action, _, key, pad) in Hotkeys)
        {
            hotKeyboard[action] = new List<string> { key };
            hotPad[action] = pad;
        }
        var hotkeys = new Dictionary<string, object> { ["keyboard"] = hotKeyboard };
        hotkeys["gamepad"] = hotPad;
        return new() { ["format"] = "pce-desktop-input-1", ["schema"] = 1, ["slots"] = new[] { slot }, ["hotkeys"] = hotkeys };
    }

    internal static Dictionary<string, object> Presentation(IReadOnlyDictionary<string, JsonElement> values, string inputProfile)
    {
        var p = new Dictionary<string, object>
        {
            // "square" fills the screen at the picture's own shape. "integer" stopped at a whole multiple (4x =
            // 1704x960 on a 1080p screen) and left black borders on every side (owner playtest, B125).
            ["mode"] = "square", ["filter"] = "nearest",
            ["fullscreen"] = values["display.fullscreen"].GetBoolean(), ["scale"] = int.Parse(S(values, "display.window")),
            ["input_profile"] = inputProfile,
        };
        p["exp_boost"] = int.Parse(S(values, "game.exp_boost"));
        p["gold_boost"] = int.Parse(S(values, "game.gold_boost"));
        var view = S(values, "display.view");
        if (view != "guest") view = "auto";   // settings saved with a widescreen choice
        if (view != "guest") p["port_view"] = view;
        // HD frame, smooth motion and display-rate presents are on; the in-game menu can change them.
        if (view != "guest") { p["hd"] = true; p["smooth"] = true; p["present_rate"] = "display"; }
        else p["vsync"] = true;
        var shader = S(values, "display.shader");
        const int dedither = 100;   // full; the in-game menu can change it
        // Dedither runs inside the GPU shader, so with Shader off it uses Sharp (crisp scaling, the same picture otherwise).
        if (shader == "off" && dedither > 0) shader = "sharp";
        if (shader != "off")
        {
            // Each shader uses the host's own tuned strengths; only the dedither amount is chosen here.
            p["shader"] = shader;
            p["dedither"] = dedither;
        }
        return p;
    }

    // In-game options menu (toolkit #172): the game saves choices made in its menu to launch/menu-settings.json.
    // When that file is newer than the launcher's own settings, adopt it so this screen shows what the game uses;
    // an older one (the launcher was changed since) is dropped. scripts/play_local.py applies the same file per key
    // for launches made before the launcher reads it.
    public override SettingsSnapshot ReadSettings(ProfileDescriptor profile)
    {
        var snapshot = base.ReadSettings(profile);
        var launch = Path.Combine(ProfileDirectory(profile), "launch");
        var menu = Path.Combine(launch, "menu-settings.json");
        if (!File.Exists(menu)) return snapshot;
        try
        {
            var settings = Path.Combine(ProfileDirectory(profile), "settings.json");
            if (!File.Exists(settings) || File.GetLastWriteTimeUtc(menu) > File.GetLastWriteTimeUtc(settings))
            {
                using var document = JsonDocument.Parse(File.ReadAllText(menu));
                var values = new Dictionary<string, JsonElement>(snapshot.Values, StringComparer.Ordinal);
                foreach (var (id, value) in MenuValues(document.RootElement)) values[id] = JsonSerializer.SerializeToElement(value);
                Store(profile).Write(values, snapshot.Revision);
            }
            File.Delete(menu);
            File.Delete(Path.Combine(launch, "menu-base.json"));
            return base.ReadSettings(profile);
        }
        catch (Exception error) when (error is IOException or JsonException or InvalidDataException or SettingsConflictException or UnauthorizedAccessException)
        {
            return snapshot;
        }
    }

    // Launcher option values for a saved menu file (port settings by index, host presentation by name).
    internal static IEnumerable<(string Id, object Value)> MenuValues(JsonElement menu)
    {
        string[] boosts = { "1", "2", "4", "8", "16" };
        if (menu.TryGetProperty("port_settings", out var ports) && ports.ValueKind == JsonValueKind.Object)
            foreach (var p in ports.EnumerateObject())
            {
                if (p.Value.ValueKind != JsonValueKind.Number || !p.Value.TryGetInt32(out var n)) continue;
                switch (p.Name)
                {
                    case "exp_boost" when n is >= 0 and < 5: yield return ("game.exp_boost", boosts[n]); break;
                    case "gold_boost" when n is >= 0 and < 5: yield return ("game.gold_boost", boosts[n]); break;
                }
            }
        if (menu.TryGetProperty("presentation", out var host) && host.ValueKind == JsonValueKind.Object)
            foreach (var p in host.EnumerateObject())
            {
                if (p.Name == "fullscreen" && p.Value.ValueKind is JsonValueKind.True or JsonValueKind.False)
                    yield return ("display.fullscreen", p.Value.GetBoolean());
                else if (p.Name == "port_view" && p.Value.GetString() is { } view && view is "guest" or "auto" or "4:3" or "16:9" or "21:9")
                    yield return ("display.view", view == "guest" ? "guest" : "auto");   // old widescreen views: Enhanced
                else if (p.Name == "shader" && p.Value.GetString() is { } shader && shader is "off" or "sharp" or "crt" or "crt-mask" or "smooth" or "lcd" or "mono")
                    yield return ("display.shader", shader);
            }
    }

    private static void WriteAtomic(string path, object value)
    {
        var temporary = path + ".tmp";
        File.WriteAllText(temporary, JsonSerializer.Serialize(value, new JsonSerializerOptions { WriteIndented = true }));
        File.Move(temporary, path, overwrite: true);
    }

    public override LaunchPlan BuildLaunchPlan(ProfileDescriptor profile, IReadOnlyDictionary<string, JsonElement> values, bool resume)
    {
        var checkout = DefaultCheckout();
        var directory = Path.Combine(ProfileDirectory(profile), "launch");
        Directory.CreateDirectory(directory);
        var input = Path.Combine(directory, "input-profile.json");
        var settings = Path.Combine(directory, "launch-settings.json");
        WriteAtomic(input, InputProfile(values));
        var presentation = Presentation(values, input);
        var states = Path.Combine(ProfileDirectory(profile), "quick-states");
        var shots = Path.Combine(ProfileDirectory(profile), "screenshots");
        Directory.CreateDirectory(states);
        Directory.CreateDirectory(shots);
        presentation["quick_state_dir"] = states;
        presentation["screenshot_dir"] = shots;
        presentation["fast_forward_speed"] = 4;
        WriteAtomic(settings, new Dictionary<string, object> { ["schema"] = 1, ["presentation"] = presentation });
        var script = IsPackage(checkout) ? Path.Combine(checkout, "runner", "play.py") : Path.Combine(checkout, "scripts", "play_local.py");
        var arguments = new List<string> { script, "--settings", settings };
        if (values["game.saves"].GetBoolean())
        {
            var saves = Path.Combine(ProfileDirectory(profile), "saves");
            Directory.CreateDirectory(saves);
            arguments.AddRange(new[] { "--save-dir", saves });
        }
        return new(ResolvePython(), checkout, arguments);
    }

    /// <summary>The launcher library starts only an existing absolute executable: resolve a bare name such as
    /// "python" through PATH (skipping the Microsoft Store's zero-byte "python" aliases).</summary>
    internal static string ResolvePython()
    {
        var python = ResolveExecutable("python");
        return Path.IsPathFullyQualified(python) ? python : ResolveExecutable("py");
    }

    internal static string ResolveExecutable(string name)
    {
        if (string.IsNullOrWhiteSpace(name)) return name;
        if (Path.IsPathFullyQualified(name)) return name;
        var file = Path.HasExtension(name) ? name : name + ".exe";
        foreach (var dir in (Environment.GetEnvironmentVariable("PATH") ?? "").Split(Path.PathSeparator, StringSplitOptions.RemoveEmptyEntries))
        {
            try
            {
                var candidate = Path.Combine(dir.Trim().Trim('"'), file);
                var info = new FileInfo(candidate);
                if (info.Exists && info.Length > 0) return info.FullName;
            }
            catch (ArgumentException) { }
        }
        return name;
    }
}
