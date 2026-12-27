"""Build the shared-vision payload. Players need no assembler or extra install.
Usage: python Build-SharedVision.py --clang <i686-w64-mingw32-clang>
Then rebuild the launcher with Build-LandRoutes.py --clang ... --csc ... .
"""
import argparse,base64,pathlib,struct,subprocess,tempfile
p=argparse.ArgumentParser();p.add_argument('--clang',required=True);a=p.parse_args();root=pathlib.Path(__file__).resolve().parent
with tempfile.TemporaryDirectory(dir=root.parent,prefix='.shared-vision-') as t:
 obj=pathlib.Path(t)/'shared.o';subprocess.run([a.clang,'-c',str(root/'SharedVision-Source.s'),'-o',str(obj)],check=True);b=obj.read_bytes();count=struct.unpack_from('<H',b,2)[0];opt=struct.unpack_from('<H',b,16)[0]
 sections=[struct.unpack_from('<8sIIIIIIHHI',b,20+opt+40*i) for i in range(count)];s=next(s for s in sections if s[0].rstrip(b'\0')==b'.text');assert s[7]==0,'Payload must not contain unresolved relocations';code=b[s[4]:s[4]+s[3]];assert len(code)<4096
 body='// Generated from SharedVision-Source.s by Build-SharedVision.py.\nusing System;\ninternal static class SharedVisionImage {\n internal static readonly byte[] Code=Convert.FromBase64String("'+base64.b64encode(code).decode()+'");\n}\n';(root/'SharedVision-Payload.cs').write_text(body,encoding='utf-8');print('Shared vision:',len(code),'bytes, no relocations')
