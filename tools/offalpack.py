"""python tools/offalpack.py animal folder_of_loin_*.png [which,...]  -> img/[animal/]loin_*.webp and small copies in th/"""
import sys,glob,os
from PIL import Image
a,d=sys.argv[1:3];R='img' if a=='deer' else 'img/'+a;W=sys.argv[3].split(',') if len(sys.argv)>3 else None
for p in sorted(glob.glob(d+'/loin_*.png')):
    n=os.path.basename(p)[:-4]
    if W and n[5:] not in W:continue
    m=Image.open(p).convert('RGB');m.save(f'{R}/{n}.webp',quality=76,method=6);m.resize((160,120),Image.LANCZOS).save(f'{R}/th/{n}.webp',quality=76)
    print(n,end=' ')
