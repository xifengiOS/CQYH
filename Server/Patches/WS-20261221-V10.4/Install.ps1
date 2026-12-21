#Requires -Version 5.1
[CmdletBinding()]
param([Parameter(Mandatory)][string]$Runtime,[switch]$Apply,[string]$Restore)
$ErrorActionPreference='Stop'
$rules=ConvertFrom-Json @'
[
  {
    "path": "bin/gameserver/gameserver64.exe",
    "old": "B15C46F54066873817F995945C546728968C99568B8BCFC7D992E575F5AA4582",
    "new": "17760A969E5FB71DCFF95069A38DD20B928E8B88F35318400BFF5CC45F40FD70"
  },
  {
    "path": "bin/gateserver/gateserver64.exe",
    "old": "9A30CF0683B39D32E23B0EF41895A2293BCB660B4F385ED364448DF8D985EA10",
    "new": "8FBF68536408AE5140810CE69A242010882FC1D3D6D8A532AC5A9E3A18D9846A"
  },
  {
    "path": "bin/commonconfig/setting/item.txt",
    "old": "170C5FBF25C9AAEA13ACBC40BBF0EFA75CBAF2DDF038BD163B3487CC8517465E",
    "new": "02657F2CF2D851B4AD40F2DD804E3B54EC480D53F2254AA871CC45D7507A4E78"
  },
  {
    "path": "bin/commonconfig/setting/item_armor.txt",
    "old": "56B9CA1E50FF0C3DA63466DC4B513808702722E875BF65CCD0735E37991EF19F",
    "new": "BD6C3A1CD7B1EEFA20484D134E1EE35CD6C7DBB32DAB8B814A2A185A953F23CF"
  },
  {
    "path": "bin/commonconfig/setting/ws_auto_loot.txt",
    "old": "7C322F2255F97FA869E4F4AE1D561C4BA7F81A4ABB4E1D712C59BC24CCB66285",
    "new": "962CF33D51A4C5DEB0E5B2163B092D2BAA24EBE7AC64199DB81547319D38FACB"
  },
  {
    "path": "bin/commonconfig/script/newai/6192/main.uh",
    "old": "DECC654DAFD3E3799B0FCCDAF774198EAC3FB7EDF9FF5C0A1A737F76137EED4B",
    "new": "23567AC6D954F8BDB6B6F73CC820ED9DFD0708C41B8E3D91A4469E665BC45A17"
  },
  {
    "path": "bin/commonconfig/script/newai/6192/ws_exchange.lua",
    "old": "EE5EBE173E52CD6E149AB2C253A66A290D3AFBE9F35C1037D9105A53491C41A0",
    "new": "7B3F7863FAD511D6908EF0B0939F173BF8805E9D608E22D22B22200CF946A4DC"
  },
  {
    "path": "bin/commonconfig/script/stringtable/stringtable.lh",
    "old": "A377BA306EA39C380681086908024B4599C57A01204F295EEEC8C9872C523074",
    "new": "628BCF8CB30E4EAD0EB5C928716CF658A4E30C7663648BCFEE67BA9162DC0F26"
  },
  {
    "path": "bin/equipment-template-ids.txt",
    "old": "E7049CADFFCCCCE421B41B5FCAD13D0971E8561E3D47315D1D1234EEE942CBE9",
    "new": "402D6066AC0768B66CD389AA64B7C63DE4C167E711AAA734E575A4DD3D428DD3"
  },
  {
    "path": "bin/commonconfig/setting/npc.txt",
    "old": "68644F3F30028A0E58EABB061DCCFE8D3DFBC0A889903A641B3AA522C5E62C62",
    "new": "6971A095B0E1BB2004C6D2CB261442B8100324701E15144F9DAFDB2D1B5E32AD"
  },
  {
    "path": "bin/commonconfig/setting/scene.txt",
    "old": "995E8615D5285859A0359AFC9F0E6885CF87F8E4B742DD344B51B473D6482403",
    "new": "11848D57DC56743E1F129E6BAC4BC315A47A61CCD9CCA917EB77DDA54E556D44"
  },
  {
    "path": "bin/commonconfig/setting/shop.txt",
    "old": "BD7E55597AD1763064F6370B9CA9D3D31A7445F990C41050D95B9ABA39D877DF",
    "new": "2508C1675C63C222C8762F67EAE75920BF674C2755468E859DFB5EDC8A219172"
  },
  {
    "path": "bin/commonconfig/setting/money.txt",
    "old": "BEF699C6EB6E710898D3E723B2F50E57439D5942F5FC7F3D28C1908D65EA8A92",
    "new": "CA9E8AF3B12108EC2077994A35B5D7C417B7DAE00C1482492B0342F3CD9DE05B"
  },
  {
    "path": "bin/item-bind-types.txt",
    "old": "08106B6E24FAACBF30949BB58E773FDC91C81B202614677F7DD6BC8113230783",
    "new": "C397E51F7401428778F789C24841FA73AF03552CDFEA93C3C21C232E4BE4BE28"
  },
  {
    "path": "bin/ws-live-switches.txt",
    "old": "absent",
    "new": "657DA8EFD48F2F702A873A41012AE8192F5A9A6596E394B02DBEBD03117F0C94"
  }
]
'@
$root=(Get-Item -LiteralPath $Runtime).FullName
if(!(Test-Path -LiteralPath "$root/bin/gameserver/gameserver64.exe")){throw 'Specify the running realm directory containing bin (not the zip root)'}
if($root -eq (Join-Path $PSScriptRoot 'runtime')){throw 'Select the installed realm, not the package.'}
function Measure-FileDigest($p){
 if(![IO.File]::Exists($p)){return 'absent'}
 return (Get-FileHash -LiteralPath $p -Algorithm SHA256).Hash
}
function Confirm-RealmStopped {
 foreach($proc in (Get-CimInstance -ClassName Win32_Process -Filter "Name='gameserver64.exe' OR Name='gateserver64.exe' OR Name='guardserver64_d.exe' OR Name='guardserver64.exe'")){
  if(!$proc.ExecutablePath -or $proc.ExecutablePath.StartsWith($root.TrimEnd('\')+'\',[StringComparison]::OrdinalIgnoreCase)){throw "Save and stop the realm and Guard before applying. PID $($proc.ProcessId)"}
 }
}
if($Restore){
 $Restore=(Get-Item -LiteralPath $Restore).FullName
 $manifest=Get-Content -LiteralPath "$Restore/backup.json" -Raw -Encoding UTF8|ConvertFrom-Json
 if($manifest.root -ne $root -or $manifest.release -ne 'V10.4'){throw 'Wrong realm or release'}
}
$jobs=@(foreach($r in $rules){
 $rel=$r.path
 $dest=Join-Path $root $rel
 $from=Join-Path "$PSScriptRoot/runtime" $rel
 $was=Measure-FileDigest $dest
 if((Measure-FileDigest $from) -ne $r.new){throw "Bad package file $rel"}
 $want=$r.new
 if($Restore){
  $entry=@($manifest.files|Where-Object {$_.path -eq $rel})
  if($entry.Count -ne 1){throw "Incomplete manifest $rel"}
  $want=$entry[0].before
  $from=Join-Path $Restore $rel
  if(($want -notin @($r.old,$r.new)) -and $rel -ne 'bin/ws-live-switches.txt'){throw "Unknown backup $rel"}
  if((Measure-FileDigest $from) -ne $want){throw "Bad backup $rel"}
  if($was -notin @($entry[0].after,$want)){throw "Target changed since backup $rel"}
 }elseif($rel -eq 'bin/ws-live-switches.txt' -and $was -ne 'absent'){
  if([IO.File]::ReadAllText($dest).Trim() -notmatch '^WS_SWITCH_V1\s+[0-7]\s+[01]\s+[01]\s+[01]$'){throw "Check existing switch file $rel"}
  $want=$was
  Write-Host 'Existing realm switches preserved.'
 }elseif($was -notin @($r.old,$r.new)){
  throw "Unknown version or custom data. Merge first. $rel SHA256=$was"
 }
 Write-Host "$rel $was -> $want"
 [pscustomobject]@{path=$rel;dst=$dest;src=$from;before=$was;after=$want}
})
$changes=@($jobs|Where-Object {$_.before -ne $_.after})
if(!$changes.Count){Write-Host 'Already identical. No changes.';return}
if(!$Apply){Write-Host 'Preflight OK. No changes.';return}
Confirm-RealmStopped
$backup=Join-Path $root ('backup\V10.4-'+(Get-Date -Format 'yyyyMMdd-HHmmss-fff')+'-'+[guid]::NewGuid().ToString('N').Substring(0,6))
[IO.Directory]::CreateDirectory($backup)|Out-Null
foreach($j in $jobs){
 if($j.before -eq 'absent'){continue}
 $bak=Join-Path $backup $j.path
 [IO.Directory]::CreateDirectory([IO.Path]::GetDirectoryName($bak))|Out-Null
 [IO.File]::Copy($j.dst,$bak,$false)
 if((Measure-FileDigest $bak) -ne $j.before){throw "Backup error $bak"}
}
@{release='V10.4';root=$root;files=@($jobs|Select-Object path,before,after)}|ConvertTo-Json -Depth 5|Set-Content -LiteralPath "$backup/backup.json" -Encoding UTF8
Write-Host "Backup: $backup"
Confirm-RealmStopped
$changed=@()
try {
 foreach($name in 'item.txt','item_armor.txt','money.txt','npc.txt','scene.txt','shop.txt','ws_auto_loot.txt'){
  $cache=Join-Path $root "bin/cache/commonconfig/setting/$name"
  if([IO.File]::Exists($cache)){
   [IO.Directory]::CreateDirectory("$backup/cache")|Out-Null
   [IO.File]::Move($cache,"$backup/cache/$name")
  }
 }
 foreach($j in $changes){
  if((Measure-FileDigest $j.dst) -ne $j.before){throw "Target changed $($j.path)"}
  if($j.after -eq 'absent'){
   if($j.path -ne 'bin/ws-live-switches.txt'){throw 'Invalid absent target'}
   [IO.File]::Move($j.dst,"$backup/switches-removed.txt")
  }else{
   $tmp=$j.dst+'.'+[guid]::NewGuid().ToString('N')+'.tmp'
   [IO.File]::Copy($j.src,$tmp,$false)
   if((Measure-FileDigest $tmp) -ne $j.after){throw 'Staging verification failed'}
   if($j.before -eq 'absent'){[IO.File]::Move($tmp,$j.dst)}
   else{[IO.File]::Replace($tmp,$j.dst,((Join-Path $backup $j.path)+'.previous'))}
  }
  $changed+=$j
  if((Measure-FileDigest $j.dst) -ne $j.after){throw "Post-check failed $($j.path)"}
 }
 Write-Host 'All files verified. Start the realm to regenerate caches.'
}catch{
 $why=$_.Exception.Message
 foreach($j in $changed){
  try{
   if($j.before -eq 'absent'){[IO.File]::Move($j.dst,"$backup/switches-reverted.txt")}
   else{[IO.File]::Copy((Join-Path $backup $j.path),$j.dst,$true)}
   if((Measure-FileDigest $j.dst) -ne $j.before){throw 'Rollback check failed'}
  }catch{Write-Warning "Manual restore required $($j.path)"}
 }
 throw "Installation failed. Check $backup. $why"
}
