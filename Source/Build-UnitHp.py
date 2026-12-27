"""Rebuild the embedded unit health/progress bars payload; players need no extra installation.
Usage: python Build-UnitHp.py --clang <i686-w64-mingw32-clang>
Then rebuild the launcher with Build-Launcher.ps1.
"""
import argparse,base64,pathlib,re,struct,subprocess,tempfile
parser=argparse.ArgumentParser();parser.add_argument('--clang',required=True);args=parser.parse_args();root=pathlib.Path(__file__).resolve().parent
with tempfile.TemporaryDirectory(dir=root.parent,prefix='.unit-hp-') as temp:
 obj=pathlib.Path(temp)/'unit-hp.o';subprocess.run([args.clang,'-c',str(root/'UnitHp-Source.s'),'-o',str(obj)],check=True);b=obj.read_bytes();count=struct.unpack_from('<H',b,2)[0];opt=struct.unpack_from('<H',b,16)[0];sections=[struct.unpack_from('<8sIIIIIIHHI',b,20+opt+40*i)for i in range(count)];s=next(s for s in sections if s[0].rstrip(b'\0')==b'.text');assert s[7]==0,'Unresolved payload relocations';code=b[s[4]:s[4]+s[3]];assert len(code)<0x800
 p=root/'WarWind-Yavaun-Unbound-Source.cs';b=p.read_bytes();b,n=re.subn(rb'(UnitHpCode=Convert.FromBase64String\(")[^"]+',lambda m:m[1]+base64.b64encode(code),b);assert n==1;p.write_bytes(b);print('Unit health/progress bars:',len(code),'bytes, no relocations')
