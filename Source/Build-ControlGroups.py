"""Rebuild the embedded control-group keyboard stub."""
import argparse,base64,pathlib,re,struct,subprocess,tempfile
p=argparse.ArgumentParser();p.add_argument('--clang',required=True);a=p.parse_args();root=pathlib.Path(__file__).resolve().parent
with tempfile.TemporaryDirectory(dir=root.parent,prefix='.groups-')as tmp:
 obj=pathlib.Path(tmp)/'groups.o';subprocess.run([a.clang,'-c',str(root/'ControlGroups-Source.s'),'-o',str(obj)],check=True);b=obj.read_bytes();n=struct.unpack_from('<H',b,2)[0];o=struct.unpack_from('<H',b,16)[0];sections=[struct.unpack_from('<8sIIIIIIHHI',b,20+o+40*i)for i in range(n)];s=next(s for s in sections if s[0].rstrip(b'\0')==b'.text');assert s[7]==0;code=b[s[4]:s[4]+s[3]];assert len(code)<0x800
 target=root/'WarWind-Yavaun-Unbound-Source.cs';b=target.read_bytes();b,n=re.subn(rb'(ControlGroupsCode=Convert.FromBase64String\(")[^"]+',lambda m:m[1]+base64.b64encode(code),b);assert n==1;target.write_bytes(b);print('Control groups:',len(code),'bytes; no relocations')
