using CqyhConsole.Core;

namespace CqyhConsole.Tests;

public sealed class LiveSwitchTests
{
    [Fact]
    public void DefaultsAndPerRealmRoundtrip()
    {
        var root = Directory.CreateTempSubdirectory("cqyh-live-");
        try
        {
            var a = root.CreateSubdirectory("a").FullName;
            var b = root.CreateSubdirectory("b").FullName;
            Directory.CreateDirectory(Path.Combine(a,"bin"));
            Assert.Equal(new LiveSwitches(7,true,true,true), LiveSwitches.Read(a));
            for (int i=0;i<8;i++)
            {
                var data = new LiveSwitches(i,(i&1)!=0,(i&2)!=0,(i&4)!=0);
                data.Save(a);
                Assert.Equal(data,LiveSwitches.Read(a));
                Assert.Equal(new LiveSwitches(),LiveSwitches.Read(b));
            }
            Assert.Throws<ArgumentOutOfRangeException>(() => new LiveSwitches(8).Save(a));
            File.WriteAllText(LiveSwitches.FilePath(a),"WS_SWITCH_V1 7 1 0");
            Assert.Throws<InvalidDataException>(() => LiveSwitches.Read(a));
        }
        finally { root.Delete(true); }
    }
}
