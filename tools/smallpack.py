"""Pictures for data/small.js: python tools/smallpack.py renders-dir [quick-dir]   (quick-dir fills in anything not rendered yet)"""
import sys,os,numpy as np
from PIL import Image
D,Q=sys.argv[1],sys.argv[2] if len(sys.argv)>2 else None;os.makedirs('img/small/th',exist_ok=True)
L={f'{n}{k}':f'{s}b{k}' for n,s in [('duck','mallard'),('goose','goose'),('emu','emu'),('roo','kangaroo'),('croc','crocodile')] for k in(0,1,3)}
L.update(bird_breast='mallardo0',bird_leg='mallardo1',emu_drum='emuo1',emu_thigh='emuo2',**{f'{n}_{p}':f'{s}o{i}' for n,s,P in[('roo','kangaroo',['tail','loin','leg']),('croc','crocodile',['tail','back','leg'])] for i,p in enumerate(P)})
for n,f in L.items():
    p=f'{D}/{f}.png'
    if os.path.exists(p):m=Image.open(p).convert('RGBA')
    elif Q and os.path.exists(f'{Q}/{f}/dress.rgba'):b=np.fromfile(f'{Q}/{f}/dress.rgba',np.uint8);w=round((len(b)/3)**.5);m=Image.frombytes('RGBA',(w,len(b)//4//w),b.tobytes());print('quick',n)
    else:print('MISSING',n);continue
    if '_' in n:
        x0,y0,x1,y1=m.getbbox();s=max(x1-x0,(y1-y0)*4/3)*1.08;c=Image.new('RGBA',(round(s),round(s*.75)));c.paste(m.crop((x0,y0,x1,y1)),(round((s-x1+x0)/2),round((s*.75-y1+y0)/2)));m=c.resize((640,480),Image.LANCZOS);t=m.resize((160,120),Image.LANCZOS);t.save(f'img/small/th/{n}.webp',quality=82)
    m.save(f'img/small/{n}.webp',quality=86)
