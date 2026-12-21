using System.Text;

namespace CqyhConsole.Core;

public sealed record LiveSwitches(int Node = 7, bool Talent = true, bool Supreme = true, bool Refine = true)
{
    public static string FilePath(string runtime) => Path.Combine(runtime, "bin", "ws-live-switches.txt");

    public static LiveSwitches Read(string runtime)
    {
        var path = FilePath(runtime);
        if (!File.Exists(path)) return new();
        var text = File.ReadAllText(path, Encoding.ASCII).TrimEnd('\r', '\n');
        var parts = text.Split(' ');
        if (parts.Length != 5 || parts[0] != "WS_SWITCH_V1" ||
            parts[1].Length != 1 || parts[1][0] is < '0' or > '7' ||
            parts.Skip(2).Any(x => x is not ("0" or "1")))
            throw new InvalidDataException("本区实时开关文件格式异常");
        return new(parts[1][0] - '0', parts[2] == "1", parts[3] == "1", parts[4] == "1");
    }

    public void Save(string runtime)
    {
        if (Node is < 0 or > 7) throw new ArgumentOutOfRangeException(nameof(Node));
        var path = FilePath(runtime);
        var temp = path + "." + Guid.NewGuid().ToString("N") + ".tmp";
        var line = $"WS_SWITCH_V1 {Node} {(Talent ? 1 : 0)} {(Supreme ? 1 : 0)} {(Refine ? 1 : 0)}";
        try
        {
            File.WriteAllText(temp, line + "\n", Encoding.ASCII);
            for (var attempt = 0; ; attempt++)
            {
                try { File.Move(temp, path, true); break; }
                catch (IOException) when (attempt < 4) { Thread.Sleep(10); }
            }
        }
        finally { if (File.Exists(temp)) File.Delete(temp); }
    }
}
