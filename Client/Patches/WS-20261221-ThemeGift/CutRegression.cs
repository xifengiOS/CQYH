using System.Buffers.Binary;
using System.Text;
using Wushuang.Launcher;
static byte[] Packet(uint id, string value){
 var text=Encoding.UTF8.GetBytes("切割-"+value);
 var b=new byte[text.Length+22];
 BinaryPrimitives.WriteUInt16LittleEndian(b,541);
 BinaryPrimitives.WriteUInt16LittleEndian(b.AsSpan(2),(ushort)b.Length);
 BinaryPrimitives.WriteUInt32LittleEndian(b.AsSpan(8),id);
 b[12]=1;text.CopyTo(b,20);return b;
}
void Check(bool ok){if(!ok)throw new Exception("failed");}
var h=new ClassicHooks();
int received=0;
h.CutReceived+=hit=>{Check(!hit.Critical && CutNumbers.ValidCut(hit.Target,hit.Amount));received++;};
int expected=0;
for(uint id=0x08000000;id<0x08010000;id++){
 var b=Packet(id,"37");
 Check(h.ObserveMapped(541,b,_=>{}));expected++;
 Check(ClassicHooks.TryCut(b,out var hit)&&hit.Target==id&&hit.Amount==37);
}
foreach(uint id in new uint[]{0x10000001,0x1fffffff,0x08000002}){
 foreach(int amount in new[]{1,37,99,100,115,116,200}){
  var b=Packet(id,amount.ToString());Check(h.ObserveMapped(541,b,_=>{}));expected++;
  Check(CutNumbers.ValidCut(id,amount));
 }
 Check(!CutNumbers.ValidCut(id,201)&&!CutNumbers.ValidCut(id,0));
 foreach(string s in new[]{"0","037","201","999","1x","-2","1234"})Check(!h.ObserveMapped(541,Packet(id,s),_=>{}));
 foreach(int idx in new[]{0,2,4,12,16,20,29}){var b=Packet(id,"37");b[idx]^=1;Check(!h.ObserveMapped(541,b,_=>{}));}
 Check(!h.ObserveMapped(540,Packet(id,"37"),_=>{}));
}
foreach(uint id in new uint[]{0,1,2505,0x07ffffff,0x08010000,0x0fffffff,0x20000000,0xffffffff}){
 Check(!h.ObserveMapped(541,Packet(id,"37"),_=>{}));Check(!CutNumbers.ValidCut(id,37));
}
Check(received==expected);
Console.WriteLine($"PASS {received} cut events; unrelated messages and player IDs excluded.");
sealed class InventoryGate{public void Reset(){}public bool Accept(ushort op,ReadOnlySpan<byte> f)=>throw new NotSupportedException();}
