"""Lays each finished piece on the board with a few slices cut off the end, so you can see the meat inside.
python tools/slices.py out_dir i_rump.film [...]   (run with bpy's python; SPECIES as for film.py). Writes loin_rump.film etc. for film.py."""
import bpy,sys,os,numpy as np
from mathutils import Vector
from mathutils.geometry import delaunay_2d_cdt as cdt
SP=os.environ.get('SPECIES','deer');rng=np.random.default_rng(5)
RIM={'pig':1.0,'sheep':.5,'cattle':.6}.get(SP,.16)
# thickness in cm, slices, bone radius, seams through the meat, turn (degrees) before slicing, which end is sliced
P={'backstrap':(3,3,0,0,0,1),'tender':(2.4,4,0,0,0,1),'rump':(2.6,3,0,1,0,1),'topside':(2.4,3,0,1,0,1),'silver':(2.2,3,0,1,0,1),'knuckle':(2.4,3,0,2,0,1),
 'hshank':(3.4,3,1.15,3,0,1),'fshank':(3.2,3,1.0,3,0,1),'neck':(3.6,2,2.1,3,0,1),'flank':(2.0,5,0,0,0,1),'ribs':(3.0,4,0,0,0,1)}
def load(fn):
    r=open(fn,'rb').read();nv,ni=map(int,np.frombuffer(r,np.int32,2));cam=np.frombuffer(r,np.float32,10,8).astype(float);o=48
    F=np.frombuffer(r,np.uint32,ni,o).astype(int).reshape(-1,3);o+=ni*4;q=np.frombuffer(r,np.float32,nv*6,o).reshape(-1,6).astype(float);o+=nv*24;return cam,F,q[:,:3],q[:,3:],np.frombuffer(r,np.uint8,nv*4,o).reshape(-1,4)
def clip(m,s,keep_low):
    """Keeps the part of mesh m=(F,A) with A[:,0] below (or above) s. A = position, rest, colour. Returns mesh and the cut edges."""
    F,A=m;d=(A[:,0]-s)*(1 if keep_low else -1);d=np.where(abs(d)<1e-7,1e-7,d);k=d<0;n=k[F].sum(1);out=[F[n==3]];new=[];key={};E=[]
    def cut(i,j):
        a=(min(i,j),max(i,j))
        if a not in key:t=d[a[0]]/(d[a[0]]-d[a[1]]);key[a]=len(A)+len(new);v=A[a[0]]+(A[a[1]]-A[a[0]])*t;v[0]=s;v[9]=A[a[0]][9];new.append(v)
        return key[a]
    T=[]
    for f in F[(n==1)|(n==2)]:
        kk=k[f];o=int(np.argmax(kk)) if kk.sum()==1 else int(np.argmin(kk));a,b,c=f[o],f[(o+1)%3],f[(o+2)%3];p,q=cut(a,b),cut(a,c)
        T+=[(a,p,q)] if kk.sum()==1 else [(p,b,c),(p,c,q)];E.append((p,q))
    A=np.vstack([A,new]) if new else A;F=np.vstack(out+([np.array(T)] if T else []));return (F,A),np.array(E)
def compact(m):
    F,A=m;u,i=np.unique(F,return_inverse=True);return i.reshape(-1,3),A[u]
def fbm(x,y):
    return np.sin(x*.9+1.7*np.sin(y*.6+.4))+.6*np.sin(y*1.4+1.3*np.sin(x*.8))+.3*np.sin(x*2.3+y*1.9)
def cap(m,E,s,bone,seam,up,rim):
    """A flat, red cut face over the open edge E, with fat round the outside, seams and bone."""
    F,A=m;ids=np.unique(E);ix={v:i for i,v in enumerate(ids)};B=A[ids][:,1:3];e=[(ix[a],ix[b]) for a,b in E if a!=b];X=B[[a for a,_ in e]];Y=B[[b for _,b in e]]
    lo,hi=B.min(0),B.max(0);g=max((hi-lo).max()/150,.05);gx,gy=np.meshgrid(np.arange(lo[0],hi[0],g),np.arange(lo[1],hi[1],g*.87));gx[1::2]+=g/2;G=np.stack([gx.ravel(),gy.ravel()],1)
    def near(Q):
        o=np.empty(len(Q));D=Y-X;L=(D**2).sum(1)+1e-12
        for i in range(0,len(Q),400):q=Q[i:i+400,None]-X[None];t=np.clip((q*D).sum(2)/L,0,1);o[i:i+400]=np.sqrt(((q-D*t[...,None])**2).sum(2)).min(1)
        return o
    def inside(Q):
        o=np.empty(len(Q),bool)
        for i in range(0,len(Q),400):
            x,y=Q[i:i+400,0:1],Q[i:i+400,1:2];c=(X[:,1]>y)!=(Y[:,1]>y);xx=X[:,0]+(y-X[:,1])/(Y[:,1]-X[:,1]+1e-15)*(Y[:,0]-X[:,0]);o[i:i+400]=((c&(x<xx)).sum(1)%2)==1
        return o
    G=G[inside(G)];G=G[near(G)>g*.45];V=np.vstack([B,G]);r=cdt([Vector(v) for v in V],[(a,b) for a,b in e],[],0,1e-6);V=np.array([v[:] for v in r[0]]);T=np.array(r[2]);T=T[inside(V[T].mean(1))]
    d=near(V);x,y=V[:,0],V[:,1];c=V[inside(V)&(d>d.max()*.55)].mean(0) if len(G) else V.mean(0)
    if bone:c=V[np.argmax(d-.02*np.hypot(*(V-V.mean(0)).T))]
    N=len(V);col=np.tile([.30,.030,.028],(N,1));I=np.full(N,6.);n=fbm(x+3,y);w=.09+.05*np.sin(x*2+y)
    def vein(v,w,k): # a soft-edged streak of connective tissue that fades in and out along its length
        a=np.clip(1.35-abs(v)/(w*np.clip(.35+.75*np.sin(x*.7+y*.9+k*2.1),.02,1)+1e-6),0,1)[:,None]*.8;col[:]=col*(1-a)+np.array([.60,.45,.38])*a
    if seam>=1:vein(fbm(x*.42+1,y*.42)-.25,.055,1)
    if seam>=2:vein(fbm(x*.40+7,y*.46+2)+.35,.05,2)
    if seam>=3:vein(fbm(x*.55+2,y*.55+5)-.1,.09,3)
    vein(fbm(x*1.7+4,y*1.7+9)-.6,.05,4) if SP in('cattle','pig','sheep') else None
    out=np.clip((V@up-(V@up).mean())/(np.ptp(V@up)/2+1e-6)*.8+.45,.12,1);e_=rim*out*np.clip(.9+.5*np.sin(x*1.3+y*1.7)+.3*np.sin(x*2.9-y*2.1),.1,2);a=np.clip((e_-d)/.07+.5,0,1)[:,None];col=col*(1-a)+np.array([.68,.55,.47])*a
    if bone:
        t=np.arctan2(y-c[1],x-c[0]);b=min(bone,d.max()*.62);R=np.hypot(x-c[0],y-c[1])/(b*(1+.10*np.sin(2*t+.6)+.05*np.sin(3*t)))
        col[R<1.22]=(.66,.54,.46);q=R<1;I[q]=13;col[q]=(.62,.52,.40);q=R<.60;col[q]=(.36,.10,.07)
    C=np.zeros((N,10));C[:,0]=s;C[:,1:3]=V;C[:,3:6]=np.stack([x*1.7+A[0,3],y*1.7+A[0,4],np.full(N,s*3+A[0,5])],1);C[:,6:9]=np.clip(col,0,1)**(1/2.2)*255;C[:,9]=I
    return np.vstack([F,T+len(A)]),np.vstack([A,C])
def make(fn,out):
    k=os.path.basename(fn)[2:-5];t,ns,bone,seam,_,_=P[k];rim=min(RIM,.12) if k=='tender' else RIM;cam,F,p,rest,c=load(fn);f,u,C=cam[:3]/np.linalg.norm(cam[:3]),cam[3:6],cam[6:9];ri=np.cross(f,u);ri/=np.linalg.norm(ri);u=np.cross(ri,f);q=p-C;L=np.stack([q@ri,q@u,-(q@f)],1)
    ok=(c[:,3]>=1)&(c[:,3]<=13);F=F[ok[F].all(1)];used=np.unique(F);Z=L[used];D=Z[:,:2]-Z[:,:2].mean(0);w,v=np.linalg.eigh(D.T@D);a=v[:,1];a=a*(1 if a[0]>0 else -1)
    if k in('hshank','fshank','neck'): # slice from the meaty end
        s=D@a;hi,lo=(s>np.quantile(s,.8)),(s<np.quantile(s,.2));sp=lambda m:np.ptp(D[m]@np.array([-a[1],a[0]]));a=a if sp(hi)>sp(lo) else -a
    if k=='flank':a=np.array([a[1],-a[0]])
    R=np.array([[a[0],a[1],0],[-a[1],a[0],0],[0,0,1.]]);L=(L-np.r_[Z[:,:2].mean(0),0])@R.T
    # Slices come off square to the piece. Local axes: 0 along it, 1 across, 2 up off the board.
    A=np.hstack([L,rest,c.astype(float)]);m=compact((F,A));x0,x1=np.quantile(m[1][:,0],[.0005,.9995]);ln=x1-x0;t=min(t,ln/(ns+5));trim=ln*({'hshank':.16,'fshank':.12,'neck':.12,'rump':.22,'topside':.24,'silver':.2,'knuckle':.24,'backstrap':.12}.get(k,.08));e0=x1-trim
    up=np.array([0,1.]);parts=[];b=e0-ns*t;body,E=clip(m,b,True);body=cap(body,E,b,bone,seam,up,rim);body=(body[0],body[1].copy());body[1][:,2]-=body[1][:,2].min();parts.append(body)
    W=0;x=b+ln*.05;row=0;Yh=np.ptp(m[1][:,1])
    S=[]
    for i in range(ns):
        s0,s1=b+i*t,b+(i+1)*t-.05;q,E0=clip(m,s1,True);q,E1=clip(q,s0,False);q=compact(q) if False else q;g=cap(q,E0,s1,bone,seam,up,rim);
        g=cap((g[0],g[1]),E1,s0,bone,seam,up,rim);A=compact(g)[1].copy();FF=compact(g)[0];X=A[:,:3].copy();h=X[:,0]-X[:,0].min();yy=X[:,1]-X[:,1].mean();zz=X[:,2]-X[:,2].mean();n=np.stack([yy,zz],1);w,v=np.linalg.eigh(n.T@n);ax=v[:,1];th=np.arctan2(ax[1],ax[0]);tgt=np.radians([78,62,84,70,80][i%5]);th=tgt-th
        A[:,0]=yy*np.cos(th)-zz*np.sin(th);A[:,1]=yy*np.sin(th)+zz*np.cos(th);A[:,2]=h;S.append([FF,A])
    x=b+max(.9,ln*.03);two=max(np.ptp(s[1][:,1]) for s in S)*2.1<max(Yh*1.5,ln*.5) and ns>2;cw=0
    for i,(FF,A) in enumerate(S):
        w=np.ptp(A[:,0]);hh=np.ptp(A[:,1]);A[:,0]+=x-A[:,0].min();cy=(A[:,1].max()+A[:,1].min())/2;cen=np.median(body[1][:,1])
        if two:A[:,1]+=cen-cy+(hh*.56 if i%2==0 else -hh*.56)+rng.uniform(-.2,.2);cw=max(cw,w);x+=(cw+.8 if i%2 else 0)+(0 if i%2 else 0);cw=0 if i%2 else cw
        else:A[:,1]+=cen-cy+rng.uniform(-.3,.3);x+=w+.9
        parts.append((FF,A))
    F=[];AA=[];o=0
    for a_,b_ in parts:F.append(a_+o);AA.append(b_);o+=len(b_)
    F=np.vstack(F);A=np.vstack(AA);u_,i_=np.unique(F,return_inverse=True);F=i_.reshape(-1,3);A=A[u_]
    # onto the board: y is up, camera leans over it
    f=np.array([0,-.93,.37]);f/=np.linalg.norm(f);up_=np.array([0,1.,0]);ri=np.cross(f,up_);ri/=np.linalg.norm(ri);U=np.cross(np.array([0,1.,0]),ri);Q=np.outer(A[:,0],ri)+np.outer(A[:,1],U)+np.outer(A[:,2]+.02,[0,1.,0])
    us=np.cross(ri,f);sx,sy=Q@ri,Q@us;mx,my=(sx.max()+sx.min())/2,(sy.max()+sy.min())/2;wd=max(np.ptp(sx),np.ptp(sy)*4/3)*1.10;C=ri*mx+us*my
    n=f'{out}/loin_{k}.film';h=open(n,'wb');np.array([len(Q),F.size],np.int32).tofile(h);np.r_[f,us,C,wd].astype(np.float32).tofile(h);F.astype(np.uint32).tofile(h);np.hstack([Q,A[:,3:6]]).astype(np.float32).tofile(h);np.clip(A[:,6:10],0,255).round().astype(np.uint8).tofile(h);h.close();print(k,len(Q),round(wd,1),flush=True)
for fn in sys.argv[2:]:make(fn,sys.argv[1])
