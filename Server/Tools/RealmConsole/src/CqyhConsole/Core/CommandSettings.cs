using System.Text;
using System.Text.RegularExpressions;

namespace CqyhConsole.Core;
public sealed record CommandAccess(bool AllowPlayers,string[] Gms);
public static class CommandSettings
{
    public static string PathFor(ConsoleSettings s)=>Path.Combine(s.GlobalConfig,"msconfig.lua");
    public static CommandAccess Read(string path)=>Parse(File.ReadAllText(path,Encoding.UTF8));
    // Mask examples without changing offsets. Read and write the same active settings.
    static string Active(string text)=>Regex.Replace(text,@"--\[\[[\s\S]*?\]\]|--[^\r\n]*|""[^""\r\n]*""",
        m=>m.Value.StartsWith("--",StringComparison.Ordinal)?new string(' ',m.Length):m.Value);
    static Match Unique(string text,string pattern,string name)
    {
        var matches=Regex.Matches(text,pattern);
        if(matches.Count!=1)throw new InvalidDataException($"配置中应有且仅有一个有效的 {name}，请检查当前区服文件。");
        return matches[0];
    }
    const string SwitchPattern=@"\bbGmComandEnable\s*=\s*(true|false)\b";
    const string NamesPattern=@"\bGmRoleName\s*=\s*\{(?<body>[^}]*)\}";
    static CommandAccess Parse(string text)
    {
        var active=Active(text);
        var match=Unique(active,SwitchPattern,"bGmComandEnable");
        var block=Unique(active,NamesPattern,"GmRoleName");
        var names=Regex.Matches(block.Groups["body"].Value,"szRoleName[0-9]+\\s*=\\s*\"([^\"]*)\"").Select(x=>x.Groups[1].Value).Where(x=>x.Length>0).ToArray();
        return new(match.Groups[1].Value=="false",names);
    }
    public static CommandAccess Save(string path,bool allowPlayers,IEnumerable<string> gmNames)
    {
        var names=gmNames.Select(x=>x.Trim()).Where(x=>x.Length>0).Distinct(StringComparer.Ordinal).ToArray();
        if(names.Length>10||names.Any(x=>Encoding.UTF8.GetByteCount(x)>32||x.IndexOfAny(new[]{'"','\\','\r','\n','\0'})>=0))throw new ArgumentException("最多10个GM角色名；名称不能超过32个UTF-8字节或包含引号、反斜线。");
        if(!allowPlayers&&names.Length==0)throw new ArgumentException("关闭普通玩家命令前，请至少保留一个GM角色名。");
        var bytes=File.ReadAllBytes(path);var bom=bytes.AsSpan().StartsWith(new byte[]{239,187,191});var text=Encoding.UTF8.GetString(bytes).TrimStart('\ufeff');
        var before=Parse(text);
        var value=Unique(Active(text),SwitchPattern,"bGmComandEnable").Groups[1];
        text=text[..value.Index]+(allowPlayers?"false":"true")+text[(value.Index+value.Length)..];
        if(!names.SequenceEqual(before.Gms))
        {
            var block=Unique(Active(text),NamesPattern,"GmRoleName");
            var replacement="GmRoleName = {\r\n"+string.Join("\r\n",Enumerable.Range(0,10).Select(i=>$"        szRoleName{i} = \"{(i<names.Length?names[i]:"")}\","))+"\r\n    }";
            text=text[..block.Index]+replacement+text[(block.Index+block.Length)..];
        }
        CommandAccess Verify(CommandAccess actual)
        {
            if(actual.AllowPlayers!=allowPlayers||!actual.Gms.SequenceEqual(names))
                throw new IOException("命令权限或GM名单与预期不一致，请重新读取并检查 "+path);
            return actual;
        }
        Verify(Parse(text));
        EditableTable.SaveBytes(path,(bom?new byte[]{239,187,191}:Array.Empty<byte>()).Concat(Encoding.UTF8.GetBytes(text)).ToArray(),bytes);
        return Verify(Read(path));
    }
}
