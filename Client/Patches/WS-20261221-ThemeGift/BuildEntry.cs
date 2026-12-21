using Wushuang.Launcher.Core;
using System.Text;
using System.Security.Cryptography;
var root=args[0];
var src=root+"/before/00042.pak";
var path=root+"/00042.pak";
const string member=@"MMOContent\08.UI\UI_MsgBall.upk";
using var a=new SwvenPakArchive(src);
var names=Encoding.UTF8.GetString(a.Read("(listfile)")!).Split(new[]{'\r','\n'},StringSplitOptions.RemoveEmptyEntries);
if(!names.Contains(member))throw new InvalidDataException(member);
var old=a.Read(member)!;
if(!SwvenPakArchive.Transform(old,member,false).SequenceEqual(File.ReadAllBytes(root+"/msg/pak/UI_MsgBall.upk.unpacked")))throw new InvalidDataException("wrong source");
var changed=File.ReadAllBytes(root+"/check/pak/UI_MsgBall.upk.unpacked");
var entry=SwvenPakArchive.Transform(changed,member,true);
File.WriteAllBytes(root+"/UI_MsgBall.upk.entry",entry);
File.WriteAllText(root+"/stock.sha256", Convert.ToHexString(SHA256.HashData(old)));
File.Copy(src,path,false);
using(var writer=new SwvenPakArchive(path,true))writer.Put(member,entry);
using var candidate=new SwvenPakArchive(path);
foreach(var name in names){
 var restored=candidate.Read(name)!;
 if(name==member){
  if(!SwvenPakArchive.Transform(restored,name,false).SequenceEqual(changed))throw new Exception(name);
 }else if(!a.Read(name)!.SequenceEqual(restored))throw new Exception(name);
}
Console.WriteLine("PASS "+names.Length+" members, only "+member+" changed");
