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

    private static IEnumerable<OptionDefinition> Options()
    {
        yield return new("game.checkout", "Game", "Ys III project folder", OptionKind.Text,
            OptionValue.From(DefaultCheckout()), "The ys3recomp folder that holds the qualified native build, or a private Ys III package folder.");
        yield return new("game.python", "Game", "Python", OptionKind.Text, OptionValue.From("python"),
            "Python 3.11+ used to verify the build before each launch.");

        yield return new("game.saves", "Game", "Keep saves between sessions", OptionKind.Boolean, OptionValue.From(true),
            "In-game saves are kept after you quit (the last 10 are backed up). A new slot starts with formatted backup memory.");
        var boosts = new[] { C("1", "Off"), C("2", "2x"), C("4", "4x"), C("8", "8x"), C("16", "16x") };
        yield return new("game.exp_boost", "Game", "EXP boost", OptionKind.Choice, OptionValue.From("1"),
            "Multiplies EXP earned from enemies. Off plays the original game exactly.", Choices: boosts);
        yield return new("game.gold_boost", "Game", "Gold boost", OptionKind.Choice, OptionValue.From("1"),
            "Multiplies gold earned from enemies and chests; shop prices are unchanged.", Choices: boosts);

        yield return new("display.mode", "Display", "Picture", OptionKind.Choice, OptionValue.From("integer"),
            "Sharp keeps square pixels at a whole-number size. Fill keeps square pixels and fills the window. 4:3 and 16:9 stretch.",
            Choices: new[] { C("integer", "Sharp (whole-number scale)"), C("square", "Fill, square pixels"), C("4:3", "Stretch 4:3"), C("16:9", "Stretch 16:9") });
        yield return new("display.view", "Display", "Widescreen", OptionKind.Choice, OptionValue.From("auto"),
            "Shows more of each room using the game's own scenery; menus, cutscenes and one-screen rooms keep the original frame.",
            Choices: new[] { C("auto", "Fit the window"), C("16:9", "16:9"), C("21:9", "21:9"), C("4:3", "4:3 (square pixels)"), C("guest", "Off (original picture)") });
        yield return new("display.hd", "Display", "HD frame & HUD", OptionKind.Boolean, OptionValue.From(true),
            "Redraws the gold frame and status bar in high resolution (with Widescreen on). Fades, menus and cutscenes keep the original pixels.");
        yield return new("display.smooth", "Display", "Smooth scrolling", OptionKind.Boolean, OptionValue.From(true),
            "Scrolls the world 2 pixels every frame, as the camera moves, instead of the original 8-pixel steps (with Widescreen on). Off is the original motion.");
        yield return new("display.refresh", "Display", "Match display refresh", OptionKind.Boolean, OptionValue.From(true),
            "Shows a frame on every refresh of your screen (75, 120, 144 Hz...) with the world drawn between game frames, so motion stays even. Needs Widescreen; the game itself still runs at its own 60 Hz.");
        yield return new("display.vsync", "Display", "VSync", OptionKind.Boolean, OptionValue.From(true),
            "Tear-free frames at the game's own rate when Match display refresh is off or Widescreen is off.");
        yield return new("display.filter", "Display", "Scaling filter", OptionKind.Choice, OptionValue.From("nearest"),
            "Nearest keeps every pixel crisp; Linear softens scaled edges.",
            Choices: new[] { C("nearest", "Nearest (crisp)"), C("linear", "Linear (soft)") });
        yield return new("display.fullscreen", "Display", "Fullscreen", OptionKind.Boolean, OptionValue.From(false), "F11 also toggles fullscreen in game.");
        yield return new("display.scale", "Display", "Window size", OptionKind.Integer, OptionValue.From(4), "Window scale, 1 to 6 times the original picture.", 1, 6);
        yield return new("display.shader", "Display", "Shader", OptionKind.Choice, OptionValue.From("off"),
            "GPU finishing shader (needs Direct3D 12 or Vulkan).",
            Choices: new[] { C("off", "Off"), C("sharp", "Sharp"), C("crt", "CRT"), C("crt-mask", "CRT with aperture mask"), C("smooth", "Smooth"), C("lcd", "LCD grid"), C("mono", "Monochrome") });
        yield return new("display.scanline", "Shader", "Scanlines", OptionKind.Integer, OptionValue.From(24), "CRT scanline strength, 0 to 100.", 0, 100);
        yield return new("display.mask", "Shader", "Aperture mask", OptionKind.Integer, OptionValue.From(22), "CRT mask strength, 0 to 100.", 0, 100);
        yield return new("display.grid", "Shader", "LCD grid", OptionKind.Integer, OptionValue.From(26), "LCD grid strength, 0 to 100.", 0, 100);
        yield return new("display.vignette", "Shader", "Vignette", OptionKind.Integer, OptionValue.From(8), "Darkened corners, 0 to 100.", 0, 100);
        yield return new("display.brightness", "Shader", "Brightness", OptionKind.Integer, OptionValue.From(100), "100 is unchanged; 0 to 200.", 0, 200);
        yield return new("display.saturation", "Shader", "Saturation", OptionKind.Integer, OptionValue.From(100), "100 is unchanged; 0 to 200.", 0, 200);
        yield return new("display.dedither", "Shader", "Dedither", OptionKind.Integer, OptionValue.From(100),
            "Blends the art's one-pixel dithering into the shade a CRT showed, keeping outlines sharp. 0 is off; uses the Sharp shader when Shader is Off.", 0, 100);
        yield return new("display.softness", "Shader", "Softness", OptionKind.Integer, OptionValue.From(0), "Horizontal blend like a composite TV; 0 is off.", 0, 100);
        yield return new("display.persistence", "Shader", "Phosphor persistence", OptionKind.Integer, OptionValue.From(0), "Bright trails between frames; 0 is off.", 0, 100);

        foreach (var (action, label, keys, _) in Actions)
            yield return new($"key.{action}", "Keyboard", label, OptionKind.Text, OptionValue.From(keys),
                "Up to four SDL key names separated by commas. Esc, Space and F11 stay reserved for quit, pause and fullscreen.");

        yield return new("pad.index", "Controller", "Controller number", OptionKind.Integer, OptionValue.From(0),
            "0 is the first connected controller.", 0, 15);
        yield return new("pad.deadzone", "Controller", "Stick deadzone", OptionKind.Integer, OptionValue.From(16000),
            "Left stick movement needed before Adol moves (0 to 32767).", 0, 32767);
        var buttons = PadButtons.Select(b => C(b, PadLabels[b])).ToArray();
        foreach (var (action, label, _, pad) in Actions)
            yield return new($"pad.{action}", "Controller", label, OptionKind.Choice, OptionValue.From(pad), "Controller button for this action.", Choices: buttons);

        foreach (var (action, label, key, _) in Hotkeys)
            yield return new($"hotkey.{action}", "Hotkeys", label, OptionKind.Text, OptionValue.From(key),
                "SDL key name (leave empty to disable). A hotkey key cannot also be a game key.");
        yield return new("hotkey.speed", "Hotkeys", "Fast-forward speed", OptionKind.Integer, OptionValue.From(4), "How many times faster while fast-forward is held (2 to 16).", 2, 16);
        yield return new("hotkey.pad", "Hotkeys", "Controller hotkeys", OptionKind.Boolean, OptionValue.From(true),
            "Hold Back and press Start (options menu), RB (quick save), LB (quick load), RT (fast-forward) or Y (screenshot). Back alone is still Select.");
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
        var checkout = S(values, "game.checkout");
        // A private package made by scripts/make_package.py plays without the project folder.
        if (Path.IsPathFullyQualified(checkout) && IsPackage(checkout))
            return new(true, "Ready (package). Each launch checks the package's files before it starts.");
        if (!Path.IsPathFullyQualified(checkout) || !File.Exists(Path.Combine(checkout, "scripts", "play_local.py")))
            return new(false, "Set the Ys III project folder (or a Ys III package folder) under Game, then Apply.");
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
            ["gamepad"] = new Dictionary<string, object> { ["index"] = I(values, "pad.index"), ["deadzone"] = I(values, "pad.deadzone"), ["buttons"] = buttons },
        };
        var hotKeyboard = new Dictionary<string, List<string>>();
        var hotPad = new Dictionary<string, object> { ["index"] = I(values, "pad.index"), ["modifier"] = "back" };
        foreach (var (action, _, _, pad) in Hotkeys)
        {
            var keys = SplitKeys(S(values, $"hotkey.{action}"));
            if (keys.Count > 0) hotKeyboard[action] = keys;
            hotPad[action] = pad;
        }
        var hotkeys = new Dictionary<string, object> { ["keyboard"] = hotKeyboard };
        if (values["hotkey.pad"].GetBoolean()) hotkeys["gamepad"] = hotPad;
        return new() { ["format"] = "pce-desktop-input-1", ["schema"] = 1, ["slots"] = new[] { slot }, ["hotkeys"] = hotkeys };
    }

    internal static Dictionary<string, object> Presentation(IReadOnlyDictionary<string, JsonElement> values, string inputProfile)
    {
        var p = new Dictionary<string, object>
        {
            ["mode"] = S(values, "display.mode"), ["filter"] = S(values, "display.filter"),
            ["fullscreen"] = values["display.fullscreen"].GetBoolean(), ["scale"] = I(values, "display.scale"),
            ["softness"] = I(values, "display.softness"), ["persistence"] = I(values, "display.persistence"),
            ["input_profile"] = inputProfile,
        };
        p["exp_boost"] = int.Parse(S(values, "game.exp_boost"));
        p["gold_boost"] = int.Parse(S(values, "game.gold_boost"));
        var view = S(values, "display.view");
        if (view != "guest") p["port_view"] = view;
        if (view != "guest" && values["display.hd"].GetBoolean()) p["hd"] = true;
        if (view != "guest" && values["display.smooth"].GetBoolean()) p["smooth"] = true;
        if (view != "guest" && values["display.refresh"].GetBoolean()) p["present_rate"] = "display";
        else if (values["display.vsync"].GetBoolean()) p["vsync"] = true;
        var shader = S(values, "display.shader");
        var dedither = I(values, "display.dedither");
        // Dedither runs inside the GPU shader, so with Shader off it uses Sharp (crisp scaling, the same picture otherwise).
        if (shader == "off" && dedither > 0) shader = "sharp";
        if (shader != "off")
        {
            p["shader"] = shader;
            foreach (var k in new[] { "scanline", "mask", "grid", "vignette", "brightness", "saturation", "dedither" }) p[k] = I(values, $"display.{k}");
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
                    case "hd": yield return ("display.hd", n != 0); break;
                    case "smooth": yield return ("display.smooth", n != 0); break;
                    case "dedither": yield return ("display.dedither", Math.Clamp(n, 0, 100)); break;
                    case "present_rate": yield return ("display.refresh", n != 0); break;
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
                    yield return ("display.view", view);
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
        var checkout = S(values, "game.checkout");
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
        presentation["fast_forward_speed"] = I(values, "hotkey.speed");
        WriteAtomic(settings, new Dictionary<string, object> { ["schema"] = 1, ["presentation"] = presentation });
        var script = IsPackage(checkout) ? Path.Combine(checkout, "runner", "play.py") : Path.Combine(checkout, "scripts", "play_local.py");
        var arguments = new List<string> { script, "--settings", settings };
        if (values["game.saves"].GetBoolean())
        {
            var saves = Path.Combine(ProfileDirectory(profile), "saves");
            Directory.CreateDirectory(saves);
            arguments.AddRange(new[] { "--save-dir", saves });
        }
        return new(S(values, "game.python"), checkout, arguments);
    }
}
