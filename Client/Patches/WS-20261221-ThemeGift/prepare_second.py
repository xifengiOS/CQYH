from pathlib import Path
import sys
dst=Path(sys.argv[1])
def replace(name,a,b):
 path=dst/name
 buf=path.read_bytes()
 assert buf.count(a.encode())==1
 path.write_bytes(buf.replace(a.encode(),b.replace('\n','\r\n' if b'\r\n' in buf else '\n').encode()))
replace('Program.cs','SkeletalMeshLODBias=1";','''SkeletalMeshLODBias=1,MaxAnisotropy=4,Distortion=False,FilteredDistortion=False,LightEnvironmentShadows=False,bAllowLightShafts=False,MaxParticleSpriteCount=8248,MaxParticleSubUVCount=8248";
displayArgs+=" -MAXLOD:Character=512,CharacterNormalMap=512,CharacterSpecular=512,Weapon=512,WeaponNormalMap=512,WeaponSpecular=512,Effects=512";''')
replace('OwnedLoginBridge.cs','readonly RiftPanel riftPanel=new();','readonly RiftPanel riftPanel=new();\n internal readonly VisualLoadCounts Visuals=new();')
replace('OwnedLoginBridge.cs','history.LastMappedWrite=target;','history.LastMappedWrite=target;\n     Visuals.Record(opcode,decoded);')
replace('Program.cs','await Task.WhenAny(windowMonitor,Task.Delay(1200));','await Task.WhenAny(windowMonitor,Task.Delay(1200));\n    bridge.Visuals.Save(output);')

import shutil
shutil.copyfile(Path(__file__).with_name('VisualLoadCounts.cs'),dst/'VisualLoadCounts.cs')
