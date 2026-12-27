from pathlib import Path
import argparse
import struct
p=argparse.ArgumentParser(description='Rebuild wall connection artwork from an installed game.');p.add_argument('game_folder',type=Path);args=p.parse_args()
out=Path(__file__).resolve().parent;a=(args.game_folder/'Data/RES.001').read_bytes()
arrays=[]
for idx in [182,183,264,265]:
 road=idx>=264;native_count=6 if road else 10;count=native_count+240
 off=struct.unpack_from('<I',a,4+idx*4)[0];end=struct.unpack_from('<I',a,8+idx*4)[0];old=a[off:end];base=struct.unpack_from('<I',old,8)[0];frames=[struct.unpack_from('<I',old,28+f*4)[0] for f in range(native_count)]
 at=base+frames[0 if road else 4];h,w=struct.unpack_from('<HH',old,at+12);ox,oy=struct.unpack_from('<hh',old,at+8);pixels=old[at+16:at+16+w*h];data=old[base:];extra=[];diagonals=[]
 for direction in [1,-1]:
  nh=h+w-1;pix=bytearray(w*nh)
  for x in range(w):
   shift=x if direction==1 else w-1-x
   for y in range(h):pix[(y+shift)*w+x]=pixels[y*w+x]
  diagonals.append((ox,oy-w//2,w,nh,bytes(pix)))

 native=[2,3,2,0,4,1,0,1,5,0,1,0,1,0,1,0] if road else [6,9,6,2,8,4,3,3,7,0,5,0,1,1,1,1]
 for cardinal in range(16):
  for diagonal in range(1,16):
   layers=[]
   for bit,axis,left in [(1,0,True),(2,1,False),(4,0,False),(8,1,True)]:
    if diagonal&bit:
     px,py,pw,ph,pp=diagonals[axis];cut=pw//2
     start,stop=(0,cut+1) if left else (cut,pw)
     part=bytes(pp[y*pw+x] for y in range(ph) for x in range(start,stop))
     layers.append((px+start,py,stop-start,ph,part))
   if cardinal:
    f=base+frames[native[cardinal]];pyh,pxw=struct.unpack_from('<HH',old,f+12);px,py=struct.unpack_from('<hh',old,f+8)
    layers.append((px,py,pxw,pyh,old[f+16:f+16+pxw*pyh]))
   x0=min(z[0] for z in layers);y0=min(z[1] for z in layers);x1=max(z[0]+z[2] for z in layers);y1=max(z[1]+z[3] for z in layers)
   fw,fh=x1-x0,y1-y0;pix=bytearray(fw*fh)
   for px,py,pw,ph,pp in layers:
    for yy in range(ph):
     for xx in range(pw):
      v=pp[yy*pw+xx]
      if v:pix[(py-y0+yy)*fw+px-x0+xx]=v
   frame=struct.pack('<IIhhHH',16+len(pix),2,x0,y0,fh,fw)+pix;extra.append(len(data));data+=frame
 header=bytearray(old[:28]);struct.pack_into('<I',header,8,28+count*4);struct.pack_into('<H',header,24,count);packed=header+struct.pack('<%dI'%count,*(frames+extra))+data
 arrays.append('static const U8 WallArt%d[]={%s};'%(idx,','.join(map(str,packed))))
(out/'WallArtwork-Data.h').write_text('// Native wall artwork plus diagonal connections derived from its horizontal texture.\n'+'\n'.join(arrays)+'\n')
print('Wall/road resources written:',len(arrays))
