using System.Buffers.Binary;
using System.Text;

static void Expect(bool test){
    if(!test)throw new InvalidOperationException("Sworn panel contract mismatch");
}
static void Reject(Action run){
    try{run();}catch(InvalidDataException){return;}
    throw new InvalidOperationException("Invalid frame accepted");
}
static void Put(byte[] target,int offset,ushort value)=>
    BinaryPrimitives.WriteUInt16LittleEndian(target.AsSpan(offset),value);
static ushort Get(byte[] input,int offset)=>BinaryPrimitives.ReadUInt16LittleEndian(input.AsSpan(offset));
static byte[] Transport(byte[] input){
    var result=input.ToArray();
    for(int i=4;i<result.Length;++i)result[i]^=129;
    return result;
}
foreach(var request in new[]{(SwornPanel.Enter,528),(SwornPanel.Refresh,527)}){
    byte[] wire=Transport(request.Item1.ToArray());
    Expect(wire.Length==6&&Get(wire,0)==906&&Get(wire,2)==6&&Get(wire,4)==request.Item2);
}
var sizes=SwvenGameplayUpstreamProfile.Lengths;
foreach(ushort op in new ushort[]{329,330,331,332,670,671,672,673,675,676}){
    int size=sizes[op];
    byte[] native=Enumerable.Range(0,size).Select(i=>(byte)(i*37)).ToArray();
    Put(native,0,op);
    byte[] wire=Transport(native);
    Expect(SwornPanel.TryAction(wire,out var forwarded));
    var decoded=Transport(forwarded);
    Expect(Get(decoded,0)==906&&Get(decoded,2)==size+4&&decoded.Length==size+4);
    Expect(decoded.AsSpan(4).SequenceEqual(native)&&wire.SequenceEqual(Transport(native)));
    for(int n=2;n<size;++n)Reject(()=>SwornPanel.TryAction(wire.AsSpan(0,n),out _));
    Reject(()=>SwornPanel.TryAction(wire.Append((byte)0).ToArray(),out _));
}
foreach(ushort op in new ushort[]{34,326,333,669,674,677,679,906}){
    var native=new byte[sizes.TryGetValue(op,out var n)?n:2];
    Put(native,0,op);
    Expect(!SwornPanel.TryAction(native,out _));
}
var panel=new SwornPanel();
panel.Select(17);
var invite=new byte[67];
Put(invite,0,907);Put(invite,2,67);Put(invite,4,723);
BinaryPrimitives.WriteUInt32LittleEndian(invite.AsSpan(6),12345);
Encoding.UTF8.GetBytes("结义甲").CopyTo(invite,10);
Encoding.UTF8.GetBytes("山海盟").CopyTo(invite,42);
Expect(panel.Read(invite,out var frames)&&frames.Length==1&&frames[0].Opcode==723);
var raw=Transport(SwvenBridgeFrames.EncodeAppearance(frames[0],new RsaFrameCodec()));
Expect(raw.Length==63&&Get(raw,0)==723&&raw.AsSpan(2).SequenceEqual(invite.AsSpan(6)));
for(int i=6;i<invite.Length;++i){
    byte[] shortened=invite[..i];Put(shortened,2,(ushort)i);
    Reject(()=>panel.Read(shortened,out _));
}
var badName=invite.ToArray();
Array.Fill(badName,(byte)'a',10,32);
Reject(()=>panel.Read(badName,out _));
var second=new SwornPanel();
second.Select(12345);
Reject(()=>second.Read(invite,out _));
Expect(panel.Read(invite,out _));
byte[] chat={17,2,12,0,0,0,0,192,0,46,97,0};
Expect(SwvenChatCodec.TryUpClear(chat,out var sent,out _)&&sent.SequenceEqual(new byte[]{17,2,11,0,0,0,0,192,46,97,0}));
chat[4]=1;Expect(!SwvenChatCodec.TryUpClear(chat,out _,out _));
chat[4]=0;chat[11]=1;Reject(()=>SwvenChatCodec.TryUpClear(chat,out _,out _));
Console.WriteLine("SwornMain requests, ten management actions, invitation and two selected roles passed");

static class SwvenAppearanceCodec{internal sealed record Frame(ushort Opcode,byte[] Payload,bool Sign);}
sealed class RsaFrameCodec{
    public byte[] SignFrame(ushort op,byte[] body)=>throw new InvalidOperationException("Unexpected signed message");
}
