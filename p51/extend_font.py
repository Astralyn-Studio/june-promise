"""Append missing UI glyphs without changing the illustrated glyph atlas."""
from pathlib import Path
import struct
import subprocess
from PIL import Image, ImageDraw, ImageFont

atlas = Path('windbell/atlas.bin')
sources = ['wind.hpp', 'input.hpp', 'weather_panel.inc', 'app.cpp']
letters = set(''.join((Path('src')/p).read_text() for p in sources))
data = subprocess.check_output(['zstd', '-dc', atlas])
offset = 0
result = bytearray()
for i in range(3):
    width, height, channels = struct.unpack_from('<III', data, offset)
    offset += 12
    end = offset + width * height * channels
    count, = struct.unpack_from('<I', data, end)
    metrics = list(struct.iter_unpack('<II', data[end+4:end+4+count*8]))
    pixels = data[offset:end]
    offset = end+4+count*8
    if i != 1:
        missing = sorted({ord(c) for c in letters if ord(c)>127}-{code for code, _ in metrics})
        print('Additional glyphs', ''.join(map(chr,missing)))
        font_name = 'NotoSansCJK-Regular' if i==0 else 'NotoSerifCJK-Bold'
        font = ImageFont.truetype('/usr/share/fonts/opentype/noto/'+font_name+'.ttc',64,index=2)
        height = ((count+len(missing)+15)//16)*80
        image = Image.new('L',(width,height))
        image.paste(Image.frombytes('L',(width,len(pixels)//width),pixels))
        draw = ImageDraw.Draw(image)
        for code in missing:
            x,y = len(metrics)%16*80+40,len(metrics)//16*80+63
            draw.text((x,y),chr(code),font=font,anchor='ms',fill=255)
            metrics.append((code,round(font.getlength(chr(code))*100)))
        pixels = image.tobytes()
    result.extend(struct.pack('<III',width,height,channels)+pixels+struct.pack('<I',len(metrics)))
    for pair in metrics:
        result.extend(struct.pack('<II',*pair))
result.extend(data[offset:])
if result != data:
    atlas.write_bytes(subprocess.check_output(['zstd','-12','-c','--stream-size='+str(len(result))],input=result))
