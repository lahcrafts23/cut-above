"""Real photos: python tools/real.py <dir>   Reads <dir>/real.json ([{id,src,crop:[l,t,r,b],blur?:[l,t,r,b]}]) and writes img/real/<id>.webp."""
import sys,json,os
from PIL import Image,ImageFilter
os.makedirs('img/real',exist_ok=True);d=sys.argv[1]
box=lambda m,b:tuple(int(v*(m.width if i%2==0 else m.height)) for i,v in enumerate(b))
for r in json.load(open(d+'/real.json')):
    m=Image.open(os.path.join(d,r['src'])).convert('RGB')
    if r.get('blur'):b=box(m,r['blur']);m.paste(m.crop(b).filter(ImageFilter.GaussianBlur(16)),b)
    m=m.crop(box(m,r['crop']));m.thumbnail((900,900));m.save(f"img/real/{r['id']}.webp",quality=80,method=6) # no metadata is copied
    print(r['id'],m.size,os.path.getsize(f"img/real/{r['id']}.webp")//1024,'KB')
