"""Packs the baked shop pieces for the app: python tools/roompack.py bake_dir   → img/room/<name>.bin (shape) + <name>_l.webp (light)"""
import sys,os,json,gzip,glob,numpy as np
from PIL import Image
from scipy.ndimage import gaussian_filter,median_filter
from scipy.sparse import coo_matrix
from scipy.sparse.csgraph import connected_components
D=sys.argv[1];O=os.path.join(os.path.dirname(os.path.abspath(__file__)),'..','img','room')
SIZE=dict(conc=2.6,sealed=2.4,tin=1.0,plank=.60,stud=.42,board=.9,tile=.80,quarry=.80,steel=.8,maple=.55,white=1.2,wood=.5,ply=1.1,rope=.10,chalk=1.,grass=2.5,brick=.92,check=1.2) # metres one picture covers
LONG={'stud','plank','wood','maple','rope','steel','ply'}
for f in sorted(glob.glob(D+'/*.npz')):
    n=os.path.basename(f)[:-4];z=np.load(f);p,nr,u,tri,mi,mats=z['p'],z['n'],z['u'],z['tri'],z['mi'],[str(m) for m in z['mats']]
    L=np.load(f[:-1].replace('.np','.np')+'y' if 0 else f[:-4]+'.npy').astype(np.float32);cov=L.sum(-1)>0
    q=np.stack([median_filter(L[...,k],3) for k in range(3)],-1);w=gaussian_filter(cov.astype(np.float32),.8);q=np.stack([gaussian_filter(q[...,k]*cov,.8) for k in range(3)],-1)/np.maximum(w,.05)[...,None]
    M=float(max(.2,np.percentile(q[cov],99.6) if cov.any() else 1));e=np.clip(q/M,0,1);e=np.where(e<=.0031308,e*12.92,1.055*np.power(np.maximum(e,1e-6),1/2.4)-.055);Image.fromarray((e*255+.5).astype('uint8')).save(f'{O}/{n}_l.webp',quality=90,method=6)
    # which grain direction: along the longest side of each separate part
    _,inv=np.unique(np.round(p*2000).astype(int),axis=0,return_inverse=True);inv=inv.ravel();t=inv[tri];k=inv.max()+1;lab=connected_components(coo_matrix((np.ones(len(t)*2),(np.r_[t[:,0],t[:,1]],np.r_[t[:,1],t[:,2]])),(k,k)),False)[1][inv]
    uv=np.zeros((len(p),2),np.float32);ml=np.zeros(len(p),int);ml[tri.ravel()]=np.repeat(mi,3);fn=np.cross(p[tri[:,1]]-p[tri[:,0]],p[tri[:,2]]-p[tri[:,0]]);ax=np.zeros(len(p),int);ax[tri.ravel()]=np.repeat(np.abs(fn).argmax(1),3)
    lo=np.full((lab.max()+1,3),9e9);hi=-lo;np.minimum.at(lo,lab,p);np.maximum.at(hi,lab,p);ext=(hi-lo)[lab].argmax(1)
    for i,m in enumerate(mats):
        s=SIZE.get(m,1.);v=ml==i
        for a in range(3):
            r=v&(ax==a);A,B={0:(1,2),1:(0,2),2:(0,1)}[a]
            if m in LONG:
                for g in range(3):
                    x=r&(ext==g)
                    if g==a:g2,o=A,B
                    else:g2,o=g,3-a-g
                    off=(lab[x]*.37)%1;uv[x,0]=p[x,g2]/s+off;uv[x,1]=p[x,o]/s+off*2.3
            else:uv[r,0]=p[r,A]/s;uv[r,1]=p[r,B]/s
    # merge equal corners
    P=np.round(np.stack([p[:,0],p[:,2],-p[:,1]],1)*1000).astype(np.int16);N=np.round(np.stack([nr[:,0],nr[:,2],-nr[:,1]],1)*127).astype(np.int8);U1=np.round(np.stack([u[:,0],1-u[:,1]],1)*65535).clip(0,65535).astype(np.uint16);U0=np.round(uv*512).astype(np.int16)
    K=np.concatenate([P.astype(int),N.astype(int),U1.astype(int),U0.astype(int),ml[:,None]],1);_,first,iv=np.unique(K,axis=0,return_index=True,return_inverse=True);iv=iv.ravel();T=iv[tri];o=np.argsort(mi,kind='stable');T=T[o];groups=[[m,int((mi<i).sum()*3),int((mi==i).sum()*3)] for i,m in enumerate(mats) if (mi==i).any()]
    head=json.dumps(dict(v=len(first),i=T.size,g=groups,m=round(M,4))).encode();head+=b' '*((4-(len(head)+4)%4)%4);nv=len(first)
    b=np.uint32(len(head)).tobytes()+head+T.astype(np.uint32).tobytes()+P[first].tobytes()+U0[first].tobytes()+U1[first].tobytes()+N[first].tobytes()
    open(f'{O}/{n}.bin','wb').write(gzip.compress(b,9));print(n,nv,'points',T.size//3,'triangles, light up to',round(M,2),os.path.getsize(f'{O}/{n}.bin')//1000+os.path.getsize(f'{O}/{n}_l.webp')//1000,'KB')
