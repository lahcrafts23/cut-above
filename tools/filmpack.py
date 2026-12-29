"""Packs filmed pictures for the app: python3 tools/filmpack.py animal stills_dir frames_dir ids_dir
Stills and pull strips become webp, plus small list pictures, tap maps and the two whole-animal thumbs."""
import sys,glob,os,numpy as np
from concurrent.futures import ThreadPoolExecutor as Pool
from PIL import Image
an,st,fr,ids=sys.argv[1:5];deer=an=='deer';R=os.path.join(os.path.dirname(os.path.abspath(__file__)),'..','img')+('' if deer else '/'+an)
for d in ('','/lift','/th','/ids','/3d'):os.makedirs(R+d,exist_ok=True)
SW,SQ,LW,LQ,N=(1280,80,768,68,12) if deer else (1024,74,560,62,8)
def still(f):
    n=os.path.basename(f)[:-4];m=Image.open(f).convert('RGBA');m=m.resize((SW,SW*3//4),Image.LANCZOS) if m.width!=SW else m
    if n.startswith('loin'):m=m.convert('RGB')
    m.save(f'{R}/{n}.webp',quality=SQ,method=6)
    i=m.convert('RGBA');b=i.getbbox() or (0,0,*m.size);w=max(b[2]-b[0],(b[3]-b[1])*4/3)*1.06;x,y=(b[0]+b[2])/2,(b[1]+b[3])/2;i.crop((int(x-w/2),int(y-w*3/8),int(x+w/2),int(y+w*3/8))).resize((160,120),Image.LANCZOS).save(f'{R}/th/{n}.webp',quality=76)
def seq(n):
    F=[f'{fr}/{n}.{i:02d}.png' for i in range(N)];miss=[f for f in F if not os.path.exists(f)]
    if miss:return print('not ready',n,len(miss))
    h=LW*3//4;o=Image.new('RGBA',(LW,h*N))
    for i,f in enumerate(F):
        m=Image.open(f).convert('RGBA')
        if deer and n=='p_hide1' and i in(4,5,6):m.paste((0,0,0,0),(0,int(m.height*.83),int(m.width*.4),m.height)) # loose feet
        o.paste(m.resize((LW,h),Image.LANCZOS),(0,i*h))
    o.save(f'{R}/lift/{n}.webp',quality=LQ,method=5)
with Pool(3) as p:
    list(p.map(still,[f for f in glob.glob(st+'/*.png') if '/w_' not in f and '.way.' not in f]));list(p.map(seq,sorted({os.path.basename(f)[:-7] for f in glob.glob(fr+'/p_*.png') if '.way.' not in f})))
for n in ['meat','haunch','haunchin','organs','opened','noshoulder','t_low']:
    f=f'{ids}/{n}.id'
    if os.path.exists(f):a=np.fromfile(f,np.uint8).reshape(960,1280)[::2,::2];Image.fromarray((a*8).astype(np.uint8)).save(f'{R}/ids/{n}.png',optimize=True)
    else:print('no tap map',n)
# the whole animal, cropped exactly as js/work.js where() expects
for n,f in (('deer_s','skin'),('deer_m','w_meat')):
    f=f'{st}/{f}.png'
    if os.path.exists(f):m=Image.open(f).convert('RGBA');w,h=m.size;m.crop((int(.14*w),0,int(.88*w),int(.8*h))).resize((276,224),Image.LANCZOS).save(f'{R}/th/{n}.webp',quality=82)
    else:print('no thumb',n)
