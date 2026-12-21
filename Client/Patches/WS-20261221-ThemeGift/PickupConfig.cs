using Wushuang.Launcher.Core;
using System.Text;
var root=args[0];
var src=root+"/before/00000.pak";
using var a=new SwvenPakArchive(src);
var names=Encoding.UTF8.GetString(a.Read("(listfile)")!).Split(new[]{'\r','\n'},StringSplitOptions.RemoveEmptyEntries);
var list=names.Where(n=>System.Text.RegularExpressions.Regex.IsMatch(n,"^(DefaultUI(HD)?[.]ini|item[.]txt|StringMap.*[.]txt|spell[.]txt)$",System.Text.RegularExpressions.RegexOptions.IgnoreCase)).ToArray();File.WriteAllLines(root+"/all.txt",names);
if(args.Length==1){
 foreach(var n in list){
  Console.WriteLine(n);
  if(Path.GetFileName(n)!=n)throw new Exception();
  File.WriteAllBytes(root+"/base/"+n,SwvenPakArchive.Transform(a.Read(n)!,n,false));
 }
 return;
}
var dest=root+"/00000.pak";
File.Copy(src,dest,true);
var edits=Directory.GetFiles(root+"/edit").Select(x=>Path.GetFileName(x)).ToHashSet();
if(!edits.SetEquals(new[]{"DefaultUI.ini","DefaultUIHD.ini","item.txt"}))throw new InvalidDataException("Unexpected edit set");
using(var writer=new SwvenPakArchive(dest,true)){
 foreach(var n in edits){
  if(!list.Contains(n))throw new Exception(n);
  writer.Put(n,SwvenPakArchive.Transform(File.ReadAllBytes(root+"/edit/"+n),n,true));
 }
}
using var candidate=new SwvenPakArchive(dest);
foreach(var n in names){
 var data=candidate.Read(n)!;
 if(edits.Contains(n)){
  if(!SwvenPakArchive.Transform(data,n,false).SequenceEqual(File.ReadAllBytes(root+"/edit/"+n)))throw new Exception(n);
 }else if(!a.Read(n)!.SequenceEqual(data))throw new Exception(n);
}
Console.WriteLine("PASS "+names.Length+" exact except "+string.Join(",",edits));
File.WriteAllText(root+"/scene.sha",Convert.ToHexString(System.Security.Cryptography.SHA256.HashData(candidate.Read("scene.txt")!)));
