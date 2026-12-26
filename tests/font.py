from fontTools.ttLib import TTFont
from fontTools import subset
from pathlib import Path
font=TTFont('/usr/share/fonts/opentype/noto/NotoSansCJK-Regular.ttc',fontNumber=2)
print(font['name'].getDebugName(0))
s=subset.Subsetter()
s.populate(text=Path('src/app.rc').read_text()+Path('src/app.cpp').read_text()+''.join(map(chr,range(32,127))))
s.subset(font)
for i,value in [(1,'June UI'),(2,'Regular'),(3,'June UI 1'),(4,'June UI'),(6,'JuneUI-Regular')]:
 font['name'].setName(value,i,3,1,1033)
cff=font['CFF '].cff
top=cff.topDictIndex[0];top.FamilyName='June UI';top.FullName='June UI';cff.fontNames[0]='JuneUI-Regular'
font.save('src/ui.otf')
