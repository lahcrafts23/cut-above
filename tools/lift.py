"""Packs the stills and pull frames from tools/deer.c: python3 tools/lift.py stills_dir frames_dir"""
import sys,glob,os,numpy as np
from concurrent.futures import ThreadPoolExecutor as T
from PIL import Image
st,sq=sys.argv[1:3];R=os.path.join(os.path.dirname(os.path.abspath(__file__)),'..','img');os.makedirs(R+'/lift',exist_ok=True);os.makedirs(R+'/th',exist_ok=True)
SKIP={'a_low'};NAME={'p_loin1.01':'b_up','p_topside.01':'h_roll'}
def still(f):
    n=os.path.basename(f)[:-5]
    if n in SKIP or (n.startswith('p_') and n not in NAME):return
    Image.fromarray(np.fromfile(f,np.uint8).reshape(960,1280,4)).save(f'{R}/{NAME.get(n,n)}.webp',quality=80,method=5)
def seq(n):
    F=sorted(glob.glob(f'{sq}/{n}.*.rgba'))
    if len(F)<12:return print('not ready',n)
    o=Image.new('RGBA',(768,576*12))
    for i,f in enumerate(F):o.paste(Image.fromarray(np.fromfile(f,np.uint8).reshape(576,768,4)),(0,i*576))
    o.save(f'{R}/lift/{n}.webp',quality=70,method=5)
with T(4) as p:list(p.map(still,glob.glob(st+'/*.rgba')));list(p.map(seq,sorted({os.path.basename(f)[:-8] for f in glob.glob(sq+'/*.rgba')})))
for f in glob.glob(R+'/*.webp'):
    i=Image.open(f).convert('RGBA');b=i.getbbox() or (0,0,1280,960);w=max(b[2]-b[0],(b[3]-b[1])*4/3)*1.06;x,y=(b[0]+b[2])/2,(b[1]+b[3])/2;i.crop((int(x-w/2),int(y-w*3/8),int(x+w/2),int(y+w*3/8))).resize((160,120),Image.LANCZOS).save(f'{R}/th/{os.path.basename(f)}',quality=76)
