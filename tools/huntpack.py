"""python tools/huntpack.py folder  (pictures from cards.py and person.py) -> img/hunt"""
import sys,os
from PIL import Image,ImageFilter
import numpy as np
d=sys.argv[1]+'/';get=lambda n:Image.open(d+n+'.png').convert('RGBA')
def bleed(m):
    """colour under the see-through parts, so edges do not go dark"""
    a=np.array(m).astype(float);k=a[...,3:]/255;f=a[...,:3]*k;w=k.copy();
    for r in(2,6,18,60):
        F=[np.array(Image.fromarray(np.clip(f[...,i],0,255).astype('uint8')).filter(ImageFilter.BoxBlur(r))).astype(float) for i in range(3)];W=np.array(Image.fromarray((np.clip(w[...,0],0,1)*255).astype('uint8')).filter(ImageFilter.BoxBlur(r))).astype(float)/255
        h=(w[...,0]<.02)&(W>.004);
        for i in range(3):f[...,i]=np.where(h,F[i]/np.maximum(W,.004),f[...,i])
        w[...,0]=np.where(h,1,w[...,0])
    o=a.copy();s=k[...,0]>.98;o[...,:3]=np.where((k>.02),a[...,:3],np.clip(f,0,255));return Image.fromarray(o.astype('uint8'))
def save(m,n,q=82):m.save(f'img/hunt/{n}.webp',quality=q,method=6,exact=True)
def row(L,size):
    o=Image.new('RGBA',(size[0]*len(L),size[1]))
    for i,n in enumerate(L):o.paste(bleed(get(n).resize(size,Image.LANCZOS)),(i*size[0],0))
    return o
has=lambda n,alt:n if os.path.exists(d+n+'.png') else alt
save(row([has(f'tuft{i}','tuft0') for i in range(4)],(512,410)),'tufts',70);save(row(['shrub0',has('shrub1','shrub0')],(512,410)),'shrubs');save(bleed(get(has('fern0','shrub0')).resize((512,410))),'fern')
save(bleed(get('tree1').resize((768,768))),'tree1');save(bleed(get(has('tree2','tree1')).resize((768,768))),'tree2')
if os.path.exists(d+'ground0.png'):get('ground0').convert('RGB').save('img/hunt/ground.webp',quality=80,method=6)
r=get('rifle0');r=r.crop(r.getbbox());r.thumbnail((700,560));save(r,'rifle',86)
p=get('p');p=p.crop((0,40,300,600));save(p.resize((240,448)),'person')
