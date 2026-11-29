using System.Text.Json;
using Companion.Launcher.Windows;

internal static class Program
{
    [STAThread]
    private static int Main(string[] args)
    {
        // Test hook: write the launch files for the saved (or default) settings and print the plan.
        if (args.Length == 2 && args[0] == "--write-launch-plan")
        {
            var adapter = new GameAdapter(args[1]);
            var profile = adapter.Profiles[0];
            var values = new Dictionary<string, JsonElement>(adapter.ReadSettings(profile).Values);
            foreach (var option in adapter.Definition.Options) values.TryAdd(option.Id, option.DefaultValue);
            Console.WriteLine(JsonSerializer.Serialize(adapter.BuildLaunchPlan(profile, values, false)));
            return 0;
        }
        return CompanionApplication.Run(new GameAdapter(), args);
    }
}
