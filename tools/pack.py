import sys,glob,os,numpy as np
from PIL import Image
src,dst,q=sys.argv[1],sys.argv[2],float(sys.argv[3]) if len(sys.argv)>3 else 1
W,H=int(1280*q),int(960*q)
for f in sorted(glob.glob(src+'/*.rgba')):
    n=os.path.basename(f)[:-5];Image.fromarray(np.fromfile(f,np.uint8).reshape(H,W,4)).save(f'{dst}/{n}.webp',quality=84,method=6)
