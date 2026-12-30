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
def read(f):
    r=open(f,'rb').read();nv,ni=np.frombuffer(r,np.uint32,2);o=8;ix=np.frombuffer(r,np.uint32,ni,o).reshape(-1,3);o+=ni*4;p=np.frombuffer(r,np.int16,nv*3,o).reshape(-1,3)/100.;o+=nv*6;n=np.frombuffer(r,np.int8,nv*3,o).reshape(-1,3)/127.;o+=nv*3;return ix,p,n,np.frombuffer(r,np.uint8,nv*4,o).reshape(-1,4).astype(float)
def thin(m,C,by=None):
    ix,p,n,c=m;k=np.round(p/C).astype(np.int64)+500;k=((k[:,0]*4000+k[:,1])*4000+k[:,2])*64+(c[:,3].astype(np.int64) if by is None else by);_,f,t,w=np.unique(k,return_index=True,return_inverse=True,return_counts=True);t=t.ravel();m=len(f)
    avg=lambda v:np.stack([np.bincount(t,v[:,i],m)/w for i in range(v.shape[1])],1);P=avg(p);N=avg(n);N/=np.maximum(np.linalg.norm(N,axis=1),1e-6)[:,None];K=np.concatenate([avg(c[:,:3]),c[f,3:4]],1);F=t[ix];F=F[(F[:,0]!=F[:,1])&(F[:,1]!=F[:,2])&(F[:,0]!=F[:,2])];return order((face(F,P,N),P,N,K))
# Turns round any triangle that faces the wrong way after merging. Those show up as dark specks.
def face(F,P,N):
    g=np.cross(P[F[:,1]]-P[F[:,0]],P[F[:,2]]-P[F[:,0]]);s=(g*N[F].sum(1)).sum(1);s=s*(1 if np.median(s)>0 else -1);F=F.copy();b=s<0;F[b]=F[b][:,[0,2,1]];return F
def order(m):
    F,P,N,K=m;u,i0=np.unique(F.ravel(),return_index=True);od=u[np.argsort(i0)];nw=np.zeros(len(P),int);nw[od]=np.arange(len(od));return nw[F],P[od],N[od],K[od]
# Pigs and cattle have finely made heads: cells of size `fine` there and `body` elsewhere, and which side of the line each point is on.
def heads(p,a,body,fine,c=None):
    k=((p[:,0]<-62)&(p[:,1]>92)&(a in('pig','cattle'))).astype(np.int64);C=np.where(k,fine,body)
    if c is not None: # finest of all round the eyes
        for s in(-1,1):
            e=p[(c[:,3]==16)&(p[:,2]*s>0)]
            if len(e):q=((p-e.mean(0))**2).sum(1)<16;C[q]=.2;k[q]=2+(s>0)
    return C[:,None],k
def raw(m,f):
    F,P,N,K=m;open(f,'wb').write(np.array([len(P),F.size],np.uint32).tobytes()+F.astype(np.uint32).tobytes()+np.round(P*100).astype(np.int16).tobytes()+np.round(N*127).astype(np.int8).tobytes()+K.round().astype(np.uint8).tobytes())
if __name__=='__main__':pack(sys.argv[1],sys.argv[2])
