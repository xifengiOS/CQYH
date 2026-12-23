#Requires -Version 5.1
[CmdletBinding()]
param([Parameter(Mandatory)][string]$Runtime,[switch]$Apply,[string]$Restore)
$ErrorActionPreference='Stop'
$rules=ConvertFrom-Json @'
[
  {
    "path": "bin/gameserver/gameserver64.exe",
    "old": [
      "0DA8CD806E84D6C28E5613C6D8DC411F21C3E3C69BFE0C98D9FCD0DA1272F2C2",
      "69AB84E96DA59D58D980B8D2C32ABD8AD49D130D6E32AAD028E33A0317AD6D2D"
    ],
    "new": "6CEF70862051AA32E7B309A06AE85C89EBBBF1F88EE4B1AEC81D6523C2DD5165"
  },
  {
    "path": "bin/commonconfig/setting/drop_group.txt",
    "old": [
      "B0DD2FEC1D08D7B11FF687565E52C237B0D2DF336F2266D3D610EE48A88A9C84"
    ],
    "new": "1DB94E7FA270ACA9CCC6E03B5781F9B524E6833C26B944C8B8C1569F457B3BB3"
  },
  {
    "path": "bin/commonconfig/setting/drop_npc_id.txt",
    "old": [
      "85846C26DC2783F4AA30BE7BA19489C27486F37BD4AC23432A408B025D08691C"
    ],
    "new": "44477C2A2F945533EE94BF1FB3DF6B86F06FE248603244D5E6462FCA0F3A12BB"
  },
  {
    "path": "bin/commonconfig/setting/ws_auto_loot.txt",
    "old": [
      "962CF33D51A4C5DEB0E5B2163B092D2BAA24EBE7AC64199DB81547319D38FACB"
    ],
    "new": "1CDD662FC868E5B2B54BE9DEC1F8104970DCE26CA2938A4F15D22D638EC56921"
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
 foreach($proc in (Get-CimInstance -ClassName Win32_Process -Filter "Name='dbserver64.exe' OR Name='gameserver64.exe' OR Name='gateserver64.exe' OR Name='guardserver64_d.exe' OR Name='guardserver64.exe'")){
  if(!$proc.ExecutablePath -or $proc.ExecutablePath.StartsWith($root.TrimEnd('\')+'\',[StringComparison]::OrdinalIgnoreCase)){throw "Save and stop the realm and Guard before applying. PID $($proc.ProcessId)"}
 }
}
if($Restore){
 $Restore=(Get-Item -LiteralPath $Restore).FullName
 $manifest=Get-Content -LiteralPath "$Restore/backup.json" -Raw -Encoding UTF8|ConvertFrom-Json
 if($manifest.root -ne $root -or $manifest.release -ne 'V10.4-20261223-R3'){throw 'Wrong realm or release'}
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
  if($entry.Count -ne 1 -or $entry[0].after -notin (@($r.old)+@($r.new))){throw "Incomplete manifest $rel"}
  $want=$entry[0].before
  $from=Join-Path $Restore $rel
  if($want -notin (@($r.old)+@($r.new))){throw "Unknown backup $rel"}
  if((Measure-FileDigest $from) -ne $want){throw "Bad backup $rel"}
  if($was -notin @($entry[0].after,$want)){throw "Target changed since backup $rel"}
 }elseif($was -notin (@($r.old)+@($r.new))){
  throw "Unknown version or custom data. Merge first. $rel SHA256=$was"
 }
 Write-Host "$rel $was -> $want"
 [pscustomobject]@{path=$rel;dst=$dest;src=$from;before=$was;after=$want}
})
$changes=@($jobs|Where-Object {$_.before -ne $_.after})
if(!$changes.Count){Write-Host 'Already identical. No changes.';return}
if(!$Apply){Write-Host 'Preflight OK. No changes.';return}
Confirm-RealmStopped
$backup=Join-Path $root ('backup\V10.4-20261223-R3-'+(Get-Date -Format 'yyyyMMdd-HHmmss-fff')+'-'+[guid]::NewGuid().ToString('N').Substring(0,6))
[IO.Directory]::CreateDirectory($backup)|Out-Null
foreach($j in $jobs){

 $bak=Join-Path $backup $j.path
 [IO.Directory]::CreateDirectory([IO.Path]::GetDirectoryName($bak))|Out-Null
 [IO.File]::Copy($j.dst,$bak,$false)
 if((Measure-FileDigest $bak) -ne $j.before){throw "Backup error $bak"}
}
@{release='V10.4-20261223-R3';root=$root;files=@($jobs|Select-Object path,before,after)}|ConvertTo-Json -Depth 5|Set-Content -LiteralPath "$backup/backup.json" -Encoding UTF8
Write-Host "Backup: $backup"
Confirm-RealmStopped
$changed=@()
$tmp=$null
try {
 foreach($name in @('drop_group.txt','drop_npc_id.txt')){
  if($changes.path -contains "bin/commonconfig/setting/$name"){
   $cache=Join-Path $root "bin/cache/commonconfig/setting/$name"
   if([IO.File]::Exists($cache)){
    [IO.Directory]::CreateDirectory("$backup/cache")|Out-Null
    [IO.File]::Move($cache,"$backup/cache/$name")
   }
  }
 }
 foreach($j in $changes){
  if((Measure-FileDigest $j.dst) -ne $j.before){throw "Target changed $($j.path)"}
  $tmp=$j.dst+'.'+[guid]::NewGuid().ToString('N')+'.tmp'
  [IO.File]::Copy($j.src,$tmp,$false)
  if((Measure-FileDigest $tmp) -ne $j.after){throw "Staging verification failed"}
  [IO.File]::Replace($tmp,$j.dst,((Join-Path $backup $j.path)+'.previous'))
  $changed+=$j
  if((Measure-FileDigest $j.dst) -ne $j.after){throw "Post-check failed $($j.path)"}
 }
 foreach($j in $jobs){
  if((Measure-FileDigest $j.dst) -ne $j.after){throw "Final verification failed $($j.path)"}
 }
 Write-Host 'All files verified. Start the realm to regenerate caches.'
}catch{
 $why=$_.Exception.Message
 if($tmp -and [IO.File]::Exists($tmp)){
  try{[IO.File]::Move($tmp,"$backup/failed.tmp")}catch{Write-Warning "Staging file retained $tmp"}
 }
 foreach($j in $changed){
  try{
   [IO.File]::Copy((Join-Path $backup $j.path),$j.dst,$true)
   if((Measure-FileDigest $j.dst) -ne $j.before){throw 'Rollback check failed'}
  }catch{Write-Warning "Manual restore required $($j.path)"}
 }
 throw "Installation failed. Check $backup. $why"
}
