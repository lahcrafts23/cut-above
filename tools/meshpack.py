"""Packs a .mesh from tools/deer.c for the phone: python3 tools/meshpack.py in.mesh out.bin (js/view3d.js unpacks it)."""
import sys,gzip,numpy as np
def pack(src,dst):
    b=open(src,'rb').read();nv,ni=np.frombuffer(b,np.uint32,2);o=8;ix=np.frombuffer(b,np.int32,ni,o);o+=ni*4;p=np.frombuffer(b,np.int16,nv*3,o).reshape(-1,3);o+=nv*6;n=np.frombuffer(b,np.int8,nv*3,o).reshape(-1,3);o+=nv*3;c=np.frombuffer(b,np.uint8,nv*4,o).reshape(-1,4)
    pl=lambda a:b''.join(a.view(np.uint8).reshape(-1,a.itemsize)[:,k].tobytes() for k in range(a.itemsize))
    d=np.diff(ix,prepend=0).astype(np.int32);x=[b[:8],pl(((d<<1)^(d>>31)).astype(np.uint32))]
    P=np.diff(p,axis=0,prepend=np.zeros((1,3),np.int16)).astype(np.int16);x+=[pl(P[:,k].copy()) for k in range(3)]
    N=np.clip(np.round(n/4),-31,31).astype(np.int8);x+=[N[:,k].tobytes() for k in range(3)]
    C=np.diff(c&np.array([252,252,252,255],np.uint8),axis=0,prepend=np.zeros((1,4),np.uint8)).astype(np.uint8);x+=[C[:,k].tobytes() for k in range(4)]
    open(dst,'wb').write(gzip.compress(b''.join(x),9,mtime=0))
if __name__=='__main__':pack(sys.argv[1],sys.argv[2])
