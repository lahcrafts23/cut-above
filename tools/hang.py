"""Animals for the hook in the shop: python3 tools/hang.py deer_binary work_dir animal...
open = belly open with the hide on, meat = skinned, parts = every piece on its own. Points close together become one."""
import sys,os,subprocess,numpy as np
from meshpack import pack
B=os.path.abspath(sys.argv[1]);W=sys.argv[2];R=os.path.join(os.path.dirname(os.path.abspath(__file__)),'..','img/hang');os.makedirs(R,exist_ok=True)
def read(f):
    r=open(f,'rb').read();nv,ni=np.frombuffer(r,np.uint32,2);o=8;ix=np.frombuffer(r,np.uint32,ni,o).reshape(-1,3);o+=ni*4;p=np.frombuffer(r,np.int16,nv*3,o).reshape(-1,3)/100.;o+=nv*6;n=np.frombuffer(r,np.int8,nv*3,o).reshape(-1,3)/127.;o+=nv*3;return ix,p,n,np.frombuffer(r,np.uint8,nv*4,o).reshape(-1,4).astype(float)
def thin(m,C,by=None):
    ix,p,n,c=m;k=np.round(p/C).astype(np.int64)+500;k=((k[:,0]*4000+k[:,1])*4000+k[:,2])*64+(c[:,3].astype(np.int64) if by is None else by);_,f,t,w=np.unique(k,return_index=True,return_inverse=True,return_counts=True);t=t.ravel();m=len(f)
    avg=lambda v:np.stack([np.bincount(t,v[:,i],m)/w for i in range(v.shape[1])],1);P=avg(p);N=avg(n);N/=np.maximum(np.linalg.norm(N,axis=1),1e-6)[:,None];K=np.concatenate([avg(c[:,:3]),c[f,3:4]],1);F=t[ix];F=F[(F[:,0]!=F[:,1])&(F[:,1]!=F[:,2])&(F[:,0]!=F[:,2])];return order((F,P,N,K))
def order(m):
    F,P,N,K=m;u,i0=np.unique(F.ravel(),return_index=True);od=u[np.argsort(i0)];nw=np.zeros(len(P),int);nw[od]=np.arange(len(od));return nw[F],P[od],N[od],K[od]
def save(m,a,n):
    F,P,N,K=m;t=f'{W}/{a}/{n}.t';open(t,'wb').write(np.array([len(P),F.size],np.uint32).tobytes()+F.astype(np.uint32).tobytes()+np.round(P*100).astype(np.int16).tobytes()+np.round(N*127).astype(np.int8).tobytes()+K.round().astype(np.uint8).tobytes());pack(t,f'{R}/{a}_{n}.bin');print(a,n,len(P),os.path.getsize(f'{R}/{a}_{n}.bin')//1000,'KB',flush=True)
for a in sys.argv[3:]:
    d=f'{W}/{a}';os.makedirs(d,exist_ok=True);e={**os.environ,'SPECIES':a}
    if not os.path.exists(d+'/q13.mesh'):
        for m in('mesh','parts'):subprocess.run([B,'.',m],cwd=d,check=True,stdout=subprocess.DEVNULL,env=e)
    # one id for the whole coat, so colour edges stay joined up
    o=read(d+'/open.mesh');save(thin(o,1.4,np.zeros(len(o[1]),np.int64)),a,'open')
    M=read(d+'/meat.mesh');save(thin(M,1.15,np.zeros(len(M[1]),np.int64)),a,'meat')
    P=M[1];neck=P[:,0].min();hind=P[P[:,0]>20,1].min();fore=P[P[:,0]<0,1].min();out=[];b=0
    for i in [*range(1,14),28,29,30]:
        F,p,n,c=read(f'{d}/q{i:02d}.mesh');c[:,3]=i
        # the head (31) and feet came off with the hide
        if i>12:ok=(p[:,0]>neck-.5)&(p[:,1]>np.where(p[:,0]>5,hind,fore)-.5)
        else:ok=np.ones(len(p),bool)
        F=F[ok[F].all(1)]
        if not len(F):continue
        F,p,n,c=thin((F,p,n,c),1.35);out.append((F+b,p,n,c));b+=len(p)
    save(tuple(np.concatenate([x[k] for x in out]) for k in range(4)),a,'parts')
