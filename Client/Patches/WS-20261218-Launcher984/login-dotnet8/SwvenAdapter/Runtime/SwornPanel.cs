using System.Buffers.Binary;
using System.Text;

// Per login connection. Neither the selected role nor its society is shared
// with another window. Native frames only, never open an NPC dialog here.
sealed class SwornPanel
{
    // 528 opts this connection into the current snapshot and invitation protocol.
    // 527 only refreshes data. A detail request must not trigger a new subscription.
    internal static ReadOnlyMemory<byte> Enter { get; } = Query(528);
    internal static ReadOnlyMemory<byte> Refresh { get; } = Query(527);
    static byte[] Query(ushort id) {
        Span<byte> command=stackalloc byte[2];
        BinaryPrimitives.WriteUInt16LittleEndian(command,id);
        return Wrap(command);
    }
    static byte[] Wrap(ReadOnlySpan<byte> nativeWire) {
        byte[] packet=new byte[nativeWire.Length+4];
        BinaryPrimitives.WriteUInt16LittleEndian(packet,906);
        BinaryPrimitives.WriteUInt16LittleEndian(packet.AsSpan(2),checked((ushort)packet.Length));
        nativeWire.CopyTo(packet.AsSpan(4));
        // Both protocols leave the first four bytes clear. The native tail
        // already carries its wire mask and must reach the server unchanged.
        for(int i=4;i<packet.Length&&i<8;i++)packet[i]^=129;
        return packet;
    }
    internal static bool TryAction(ReadOnlySpan<byte> nativeWire,out byte[] packet) {
        packet=[];
        if(nativeWire.Length<2)return false;
        int bytes=U16(nativeWire,0) switch {
            329 or 330 or 331 => 14, // make, repair, upgrade
            332 => 4,               // activate flag
            670 or 673 or 675 => 6, // kick, transfer, invite
            671 or 672 => 2,        // leave, dissolve
            676 => 7,               // invitation decision
            _ => 0
        };
        if(bytes==0)return false;
        Require(bytes==nativeWire.Length);
        packet=Wrap(nativeWire);
        return true;
    }
    static readonly UTF8Encoding Utf8 = new(false,true);
    uint role;
    ulong? society;
    long nextQuery;
    readonly byte[] systems = new byte[128];
    bool menuSent;
    internal void Select(uint selected) {
        role=selected; society=null; menuSent=false;
        Array.Clear(systems); nextQuery=0;
    }
    internal void ObserveWing(uint enabled) { systems[12*4]=checked((byte)enabled); }
    internal void ObserveElite() { systems[11*4]=1; }
    internal bool RefreshDue() {
        long now=Environment.TickCount64;
        if(now<nextQuery)return false;
        nextQuery=now+150; return true;
    }
    static ushort U16(ReadOnlySpan<byte> p,int at)=>BinaryPrimitives.ReadUInt16LittleEndian(p[at..]);
    static uint U32(ReadOnlySpan<byte> p,int at)=>BinaryPrimitives.ReadUInt32LittleEndian(p[at..]);
    internal static bool MembershipChange(ReadOnlySpan<byte> p) {
        if(p.Length!=6 || U16(p,0)!=119)return false;
        uint option=U32(p,2)^0x81810000u;
        return option is >=877000 and <877200;
    }
    static void Require(bool v) { if(!v)throw new InvalidDataException("SwornMain packet boundary"); }
    static void Name(ReadOnlySpan<byte> p) {
        int n=p.IndexOf((byte)0);
        Require(n>0 && p[n..].IndexOfAnyExcept((byte)0)<0);
        _=Utf8.GetCharCount(p[..n]);
    }
    static SwvenAppearanceCodec.Frame Native(ushort op,ReadOnlySpan<byte> body) {
        int h=op==721?4:2;
        byte[] packet=new byte[h+body.Length];
        BinaryPrimitives.WriteUInt16LittleEndian(packet,op);
        if(h==4)BinaryPrimitives.WriteUInt16LittleEndian(packet.AsSpan(2),checked((ushort)packet.Length));
        body.CopyTo(packet.AsSpan(h));
        return new(op,packet,false);
    }
    internal bool Read(ReadOnlySpan<byte> p,out SwvenAppearanceCodec.Frame[] frames) {
        frames=[];
        if(p.Length<6||U16(p,0)!=907)return false;
        ushort op=U16(p,4);
        if(op is not (413 or 414 or 415 or 416 or 721 or 723 or 725))return false;
        Require(role!=0 && U16(p,2)==p.Length);
        var b=p[6..];
        switch(op) {
            case 413:
                Require(b.Length==16 && U32(b,0)==role && U32(b,12)==0);
                ulong id=BinaryPrimitives.ReadUInt64LittleEndian(b[4..]);
                if(society==id)return true;
                society=id;
                break;
            case 721:
                Require(society is >0 && b.Length>=33 && U32(b,25)==0);
                uint count=U32(b,29);
                Require(count is >=1 and <=10 && b.Length==33+48*count);
                Name(b[..25]);
                var roles=new HashSet<uint>();
                for(int i=0;i<count;i++){
                    var member=b.Slice(33+i*48,48);
                    uint uid=U32(member,0);
                    Require(uid is >0 and <0x10000000 && roles.Add(uid) &&
                        U16(member,8)==i+1 && member[14]<=1);
                    Name(member[16..]);
                }
                Require(roles.Contains(role));
                break;
            case 723:
                Require(b.Length==61 && U32(b,0) is >0 and <0x10000000 && U32(b,0)!=role);
                Name(b.Slice(4,32));
                Name(b.Slice(36,25));
                break;
            case 414: Require(b.Length==26 && U16(b,0)<1000 && U16(b,2)<5); break;
            case 415: Require(b.Length==4 && U32(b,0)<=10000000); break;
            case 725: Require(b.Length==8 && U32(b,0)<=1000 && U32(b,4)==1000); break;
            case 416:
                Require(b.Length==24);
                for(int i=0;i<3;i++)
                    Require(U16(b,8*i)==i+1 && U16(b,8*i+2)<=4 && U16(b,8*i+4)<=2 && U16(b,8*i+6)<=32767);
                // The stock panel initializes its selector from all three
                // templates. Advertise menu 61 only once those rows arrived.
                if(!menuSent && society.HasValue){
                    systems[5*4]=1;
                    frames=[Native(416,b),Native(732,systems)];
                    menuSent=true;
                    return true;
                }
                break;
        }
        frames=[Native(op,b)];
        return true;
    }
}
