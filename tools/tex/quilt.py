"""Seamless surfaces from patches of real photos (image quilting)."""
import numpy as np,sys
from PIL import Image,ImageFilter
SRC={'fascia':[('cow',(850,1770,1160,2110),1.7),('cow',(545,1790,770,2090),1.7),('goat',(800,1060,1040,1440),1.5),('goat',(1010,760,1140,1085),1.5),('cow',(1000,520,1260,900),1.5),('goat',(830,690,935,945),1.6)],
 'meat':[('shoulder',(500,965,1090,1125),1.5),('shoulder',(575,690,905,880),1.5),('neck',(385,275,495,485),2.2),('cow',(960,1800,1110,1950),1.7)],
 'hide':[('oi249',(500,265,620,390),2.2),('oi249',(430,330,540,420),2.2)]}
def flat(m,k): # take the light and shadow of the photo out, keep the detail
    a=np.asarray(m,np.float32);l=np.asarray(m.convert('L').filter(ImageFilter.GaussianBlur(45)),np.float32)[...,None];a=a*(l.mean()/np.maximum(l,20))**k;t=np.percentile(a.max(2),97.5);p=a.max(2,keepdims=True);return np.clip(np.where(p>t,a*t/np.maximum(p,1),a),0,255)
def cut(E):
    C=E.copy()
    for i in range(1,len(C)):
        q=np.pad(C[i-1],1,constant_values=1e18);C[i]+=np.minimum(np.minimum(q[:-2],q[1:-1]),q[2:])
    j=int(C[-1].argmin());M=np.zeros_like(E)
    for i in range(len(C)-1,-1,-1):
        M[i,j:]=1
        if i:lo=max(0,j-1);j=lo+int(C[i-1,lo:j+2].argmin())
    return M
def quilt(P,N=1024,B=88,O=26,seed=1):
    r=np.random.default_rng(seed);st=B-O;n=int(np.ceil(N/st));W=n*st+O;out=np.zeros((W,W,3),np.float32)
    w=np.array([max(1,(p.shape[0]-B)*(p.shape[1]-B)) for p in P],float);w=np.sqrt(w);w/=w.sum()
    used=[]
    for y in range(n):
        for x in range(n):
            Y,X=y*st,x*st;best=None;last=(y==n-1,x==n-1)
            for _ in range(300):
                pi=r.choice(len(P),p=w);p=P[pi]
                if min(p.shape[:2])<=B:continue
                a,b=r.integers(p.shape[0]-B),r.integers(p.shape[1]-B);q=p[a:a+B,b:b+B]
                e=sum(900*max(0,1-(abs(a-c)+abs(b-d))/(B*1.1)) for z,c,d in used if z==pi)*.5
                if y:e+=((q[:O]-out[Y:Y+O,X:X+B])**2).mean()
                if x:e+=((q[:,:O]-out[Y:Y+B,X:X+O])**2).mean()
                if last[1]:e+=((q[:,-O:]-out[Y:Y+B,:O])**2).mean()*(1 if y==0 or True else 0)*.5
                if last[0]:e+=((q[-O:]-out[:O,X:X+B])**2).mean()*.5
                if best is None or e<best[0]:best=(e,q,pi,a,b)
            q=best[1];used.append(best[2:]);used=used[-60:];M=np.ones((B,B),np.float32)
            if x:M[:,:O]*=cut(((q[:,:O]-out[Y:Y+B,X:X+O])**2).sum(2))
            if y:M[:O]*=cut(((q[:O]-out[Y:Y+O,X:X+B])**2).sum(2).T).T
            M=np.asarray(Image.fromarray((M*255).astype(np.uint8)).filter(ImageFilter.GaussianBlur(5)),np.float32)[...,None]/255 if x or y else M[...,None]
            out[Y:Y+B,X:X+B]=out[Y:Y+B,X:X+B]*(1-M)+q*M
    # wrap the edges
    k=np.linspace(0,1,O)[:,None,None];t=out[:n*st,:].copy();t[:O]=out[n*st:n*st+O]*(1-k)+out[:O]*k;k=k.transpose(1,0,2);u=t[:,:n*st].copy();u[:,:O]=t[:,n*st:n*st+O]*(1-k)+t[:,:O]*k;return u
for name in sys.argv[1:] or SRC:
    P=[]
    for f,b,k in SRC[name]:
        m=Image.open(f+'.img').convert('RGB').crop(b);m=m.resize((int(m.width*k),int(m.height*k)),Image.LANCZOS);P.append(flat(m,.75))
    if name!='hide':
        mu=np.mean([p.reshape(-1,3).mean(0) for p in P],0);P=[np.clip(p+(mu-p.reshape(-1,3).mean(0))*.7,0,255) for p in P]
    B,O={'fascia':(170,56),'meat':(150,48),'hide':(110,40)}[name]
    P=[p for p in P if min(p.shape[:2])>B];o=quilt(P,B=B,O=O);Image.fromarray(o.astype(np.uint8)).resize((1024,1024),Image.LANCZOS).save(name+'.png');print(name,o.shape,len(P))
