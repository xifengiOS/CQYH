from pathlib import Path
import sys,shutil
src=Path(sys.argv[1])
path=src/'Program.cs'
original=path.read_bytes()
line=b'var process=NativeDllInjector.StartWithDllInjection('
if original.count(line)!=1 or b'-SS:DynamicShadows=' in original:
    raise ValueError('Expected unmodified acceptance adapter')
flags='''displayArgs+=" -SS:DynamicShadows=False,MotionBlur=False,DepthOfField=False,AmbientOcclusion=False,MaxMultiSamples=1,SkeletalMeshLODBias=1";
Log("本机同屏流畅验收。使用低阴影、简化后处理和角色模型细节。");'''
path.write_bytes(original.replace(line,flags.encode()+b'\r\n'+line))
