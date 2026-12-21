// Local FPS acceptance build only. No IDs or message contents are retained.
// Accumulate a maximum of 15 minutes in 100 ms buckets. No I/O on the network path.
internal sealed class VisualLoadCounts
{
    const int Capacity=9000, Columns=6;
    readonly long start=DateTimeOffset.UtcNow.ToUnixTimeMilliseconds();
    readonly long tick=Environment.TickCount64;
    readonly int[] counters=new int[Capacity*Columns];

    public void Record(int op, ReadOnlySpan<byte> msg)
    {
        int column=op switch {
            60=>0,
            64 when msg.Length>=6 && msg[4]==0 && msg[5]==8=>1,
            64=>2, 138=>3, 94=>4, 97=>5, _=>-1
        };
        if(column<0)return;
        var i=(Environment.TickCount64-tick)/100;
        if((ulong)i<Capacity)Interlocked.Increment(ref counters[(int)i*Columns+column]);
    }
    public void Save(string folder)
    {
        try{
            using var file=new StreamWriter(Path.Combine(folder,"visual-counts.csv"));
            file.WriteLine("unixMs,appear,manorLook,otherLook,equip,skill,hit");
            for(int i=0;i<Capacity;++i){
                int j=i*Columns;
                if((counters[j]|counters[j+1]|counters[j+2]|counters[j+3]|counters[j+4]|counters[j+5])==0)continue;
                file.WriteLine($"{start+100L*i},{counters[j]},{counters[j+1]},{counters[j+2]},{counters[j+3]},{counters[j+4]},{counters[j+5]}");
            }
        }catch(IOException){}catch(UnauthorizedAccessException){}
    }
}
