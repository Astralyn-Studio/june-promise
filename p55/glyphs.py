# Optional extension of the existing bitmap atlas. Preserve all prior glyphs.
import subprocess,struct,pathlib,re
from PIL import Image,ImageDraw,ImageFont
path=pathlib.Path('windbell/atlas.bin')
data=subprocess.check_output(['zstd','-dc',path])
letters=set(''.join(s for f in ['src/input.hpp','src/wind.hpp','src/weather_panel.inc'] for s in re.findall('L"([^"]*)"',pathlib.Path(f).read_text())))
out=b''
for slot in range(9):
 w,h,c=struct.unpack_from('<III',data)
 n=w*h*c
 pixels=data[12:12+n]
 count=struct.unpack_from('<I',data,12+n)[0]
 codes=data[16+n:16+n+8*count];data=data[16+n+8*count:]
 if slot in [0,2]:
  missing=sorted(ord(x) for x in letters if ord(x)>127 and ord(x) not in {k for k,v in struct.iter_unpack('<II',codes)})
  print(slot,len(missing))
  assert c==1 and w==1280
  font=ImageFont.truetype('/usr/share/fonts/opentype/noto/'+('NotoSansCJK-Regular.ttc' if not slot else 'NotoSerifCJK-Bold.ttc'),64,index=2)
  image=Image.new('L',(w,80*((count+len(missing)+15)//16)))
  image.paste(Image.frombytes('L',(w,h),pixels))
  for k in missing:
   ImageDraw.Draw(image).text(((count%16)*80+40,count//16*80+63),chr(k),font=font,anchor='ms',fill=255)
   codes+=struct.pack('<II',k,round(100*font.getlength(chr(k))))
   count+=1
  h=image.height;pixels=image.tobytes()
 out+=struct.pack('<III',w,h,c)+pixels+struct.pack('<I',count)+codes
assert not data and len(out)<64000000
path.write_bytes(subprocess.check_output(['zstd','-15','-q','-c',f'--stream-size={len(out)}'],input=out))
