"""Models the eatable organs on a board, before, during and after trimming them, for film.py.
SPECIES=sheep python tools/offal.py out_dir liver1 heart2 ...   (needs numpy scipy scikit-image)   writes loin_<name>.film
Each piece is a distance function plus a colour that knows how deep it is, so anything sliced shows its real inside."""
import sys,os,numpy as np
from skimage.measure import marching_cubes
from scipy.spatial import cKDTree
SP=os.environ.get('SPECIES','deer');PIG,COW,SHEEP,DEER=SP=='pig',SP=='cattle',SP in('sheep','goat'),SP=='deer';VOX=float(os.environ.get('VOX','1'))
rng=np.random.default_rng(4);A=np.array
def ell(p,c,r):q=(p-A(c,float))/A(r,float);k=np.linalg.norm(q,axis=-1);g=np.linalg.norm(q/A(r,float),axis=-1);return k*(k-1)/(g+1e-9)
def smin(a,b,k):h=np.clip(.5+.5*(b-a)/k,0,1);return b*(1-h)+a*h-k*h*(1-h)
def cap(p,a,b,ra,rb):a,b=A(a,float),A(b,float);d=b-a;t=np.clip(((p-a)@d)/(d@d),0,1);return np.linalg.norm(p-a-t[...,None]*d,axis=-1)-(ra+(rb-ra)*t)
_P=rng.random((64,64,64))
def noise(p):
    i=np.floor(p).astype(int);f=p-i;f=f*f*(3-2*f);o=0
    for a in(0,1):
        for b in(0,1):
            for c in(0,1):o=o+_P[(i[...,0]+a)&63,(i[...,1]+b)&63,(i[...,2]+c)&63]*(f[...,0] if a else 1-f[...,0])*(f[...,1] if b else 1-f[...,1])*(f[...,2] if c else 1-f[...,2])
    return o
def fbm(p,n=4):return sum(noise(p*2**k+k*7.3)*.5**(k+1) for k in range(n))/(1-.5**n)
def ss(a,b,x):t=np.clip((x-a)/(b-a),0,1);return t*t*(3-2*t)
def mx(a,b,t):return a+(b-a)*t[...,None]
C=lambda *c:A(c,float)
class Part:
    """f = distance, col = colour(p, depth), box = (lo, hi), h = grid size in cm."""
    def __init__(s,f,col,lo,hi,h,idn):s.f,s.col,s.lo,s.hi,s.h,s.id=f,col,A(lo,float),A(hi,float),h*VOX,idn
    def cut(s,g):f=s.f;return Part2(s,lambda p:np.maximum(f(p),g(p)))
def Part2(s,f2):
    q=Part(f2,s.col,s.lo,s.hi,s.h/VOX,s.id);q.deep=getattr(s,'deep',s.f);return q
def mesh(s,M=None,at=(0,0),sit=True):
    """Turns a part into triangles, moves it by the 3x3 matrix M and sets it down on the board at `at`."""
    n=np.ceil((s.hi-s.lo)/s.h).astype(int)+1;g=[s.lo[k]+np.arange(n[k])*s.h for k in range(3)];X=np.empty(n,np.float32);YZ=np.stack(np.meshgrid(g[1],g[2],indexing='ij'),-1)
    for i,x in enumerate(g[0]):X[i]=s.f(np.concatenate([np.full(YZ.shape[:2]+(1,),x),YZ],-1))
    V,F,_,_=marching_cubes(X,0,spacing=(s.h,)*3);V=V+s.lo;F=F[:,::-1];d=-getattr(s,'deep',s.f)(V);c=np.clip(s.col(V,d),0,1);R=V.copy()
    if M is not None:V=V@A(M,float).T;F=F if np.linalg.det(M)>0 else F[:,::-1]
    V[:,:2]+=A(at,float)-(V[:,:2].max(0)+V[:,:2].min(0))/2
    if sit:V[:,2]-=V[:,2].min()
    ids=s.id(R,d) if callable(s.id) else np.full(len(V),s.id);return V,F,R,c,ids
def rot(ax,deg):
    t=np.radians(deg);c,s=np.cos(t),np.sin(t);return {'x':A([[1,0,0],[0,c,-s],[0,s,c]]),'y':A([[c,0,s],[0,1,0],[-s,0,c]]),'z':A([[c,-s,0],[s,c,0],[0,0,1]])}[ax]
# ---- liver: a wide, flat organ with thin edges
def outline(p):
    x,y=p[...,0],p[...,1];e=lambda cx,cy,rx,ry,a=0:(lambda u,v:(np.sqrt((u/rx)**2+(v/ry)**2)-1)*min(rx,ry))((x-cx)*np.cos(a)+(y-cy)*np.sin(a),-(x-cx)*np.sin(a)+(y-cy)*np.cos(a))
    if PIG:o=[e(-9,-1.5,5.2,6.4,.35),e(-3,.6,4.4,7.6,.10),e(3.2,.8,4.2,7.4,-.12),e(9,-1,4.8,6.2,-.4)];d=np.minimum(np.minimum(o[0],o[1]),np.minimum(o[2],o[3]));return smin(d,e(0,4.2,9,2.6),1.2)
    if COW:return smin(smin(e(-3,0,11,8.4,.15),e(8,-1,7,6.2,-.2),4),e(4,6.2,3.6,2.8,.3),1.0)
    return smin(np.minimum(e(-5.4,-.4,7.2,6.8,.2),e(5.6,-.8,6.8,6.0,-.25)),e(0,2.6,6,3.4),.9)
LH=3.4 if COW else 2.4 if PIG else 2.9
def liverf(p):
    w=p+.35*(fbm(p*.35)-.5)[...,None]*A([1,1,0.]);o=-outline(w);h=LH*np.clip(1-np.exp(-np.clip(o,0,None)/1.7),0,1)*(.86+.14*np.cos(p[...,0]*.12))+.12*(fbm(p*.5)-.5)*2;h=np.minimum(h,LH*1.05);f=np.maximum(p[...,2]-h,np.maximum(-p[...,2]+.25*np.clip(1-o,0,1),-o*.9));return f*.75
BILE=not DEER;GB=(3.0,-3.2) if not PIG else (.2,-3.6)
def gall(p):q=p-A([GB[0],GB[1],LH*.95]);return smin(ell(q,(0,-1.0,0),(1.25,2.5,1.05)),cap(q,(0,1,0),(.3,3.2,-.1),.5,.28),.6)
def liverc(p,d):
    b=fbm(p*.9);c=mx(C(.115,.020,.019),C(.175,.036,.030),b) if not PIG else mx(C(.16,.038,.030),C(.235,.066,.048),b)
    if COW:c=c*C(.95,1.05,1.0)
    if PIG:e=np.abs(((p*1.9+noise(p*2.2)[...,None]*1.3)%1)-.5).min(-1);c=mx(c,C(.30,.13,.10),ss(.07,.0,e)*.45) # the fine net pattern on a pig's liver
    # inside: open vessels
    q=p*A([.55,.55,.9]);i=np.floor(q);r=np.linalg.norm(q-i-.5-.25*np.sin(i*4.1),axis=-1);k=ss(.16,.09,r)*(d>.25)*(np.sin(i.sum(-1)*2.3)>.25);ring=ss(.23,.18,r)*(d>.25)*(np.sin(i.sum(-1)*2.3)>.25);c=mx(c,C(.42,.22,.18),ring*.8);c=mx(c,C(.04,.006,.007),k);return c*(1-.25*ss(.2,1.,d))[...,None]
def bilec(p,d):return mx(C(.020,.036,.007),C(.055,.065,.014),fbm(p*1.1))
def liver():return Part(liverf,liverc,(-16,-10,-.4),(17,10.5,LH+1),.17,21)
# ---- heart, point down along -x
HR=1.45 if COW else 1.05 if PIG else 1.0
def heartf(p):
    p=p/HR;d=smin(ell(p,(1.6,0,0),(4.2,3.9,3.5)),ell(p,(-3.0,.4,0),(4.3,2.5,2.35)),2.4);d=smin(d,ell(p,(4.9,1.9,.7),(2.0,2.2,2.0)),.8);d=smin(d,ell(p,(4.9,-2.1,.5),(1.9,1.9,1.9)),.8)
    gro=np.abs(p[...,1]+.9+.16*p[...,0]+.4*np.sin(p[...,0]*.7));d=d+.16*np.exp(-(gro/.35)**2)*(p[...,2]>0)*(p[...,0]<3.3)+.10*(fbm(p*1.3)-.5)
    for a,b,r in(((4.8,.7,.6),(8.6,1.3,1.2),1.15),((4.6,-.9,1.1),(8.0,-2.3,1.7),.95),((5.2,2.6,.2),(7.6,3.6,.2),.7)):
        d=smin(d,cap(p,a,b,r,r*1.02),.5);d=np.maximum(d,-cap(p,a,A(b)+(A(b)-A(a)),r*.68,r*.68))
    d=np.maximum(d,p[...,0]-8.2+.25*np.sin(p[...,1]*3));return d*HR*.8
def cham(p):p=p/HR;l=ell(p,(.2,.75,-.1),(4.7,1.25,1.15));r=ell(p,(1.3,-2.15,.1),(3.2,.75,1.5));a=ell(p,(4.7,.4,.3),(1.4,2.7,1.2));c=smin(smin(l,a,.7),r,.2)+.22*np.sin(p[...,0]*3.1+p[...,2]*2.5)*np.sin(p[...,1]*4+p[...,0]);return c*HR
def heartc(p,d):
    q=p/HR;b=fbm(p*1.2);fib=noise(p*A([1.2,5.5,5.5]));c=mx(C(.17,.018,.022),C(.27,.045,.044),.55*b+.45*fib);fat=C(.72,.60,.42)
    crown=np.exp(-((q[...,0]-3.6-.25*np.sin(q[...,1]*2))/.75)**2);g=np.exp(-((q[...,1]+.9+.16*q[...,0]+.4*np.sin(q[...,0]*.7))/.34)**2)*(q[...,2]>0)*ss(-5.5,-3.5,q[...,0])
    k=np.clip(1.25*crown+.95*g-.85*(1-fbm(p*1.7+3)),0,1)*ss(.55,.25,d);c=mx(c,fat,ss(.15,.5,k));ves=ss(5.4,6.0,q[...,0]);c=mx(c,C(.62,.47,.40),ves*.9);ins=ss(.35,.05,np.abs(cham(p)))*(d>.45);c=mx(c,mx(C(.40,.14,.12),C(.62,.44,.36),ss(.45,.65,fbm(p*2.4))),ins*.75);return c
def heart():m=HR;return Part(lambda p:np.maximum(heartf(p),-cham(p)),heartc,(-8*m,-5*m,-4.4*m),(8.8*m,5*m,4.8*m),.14*m,23)
def _hd(s):s.deep=heartf;return s
# ---- kidney
KR=1.75 if COW else 1.0
_r=np.random.default_rng(11);_k=np.arange(24)+.5;_z=1-2*_k/24;_a=_k*2.39996;_u=np.stack([_z,np.sqrt(1-_z**2)*np.cos(_a),np.sqrt(1-_z**2)*np.sin(_a)],1)+_r.normal(0,.13,(24,3));_u/=np.linalg.norm(_u,axis=1)[:,None]
LOBE=[(u*A([3.5,1.9,1.5]),z) for u,z in zip(_u,_r.uniform(.85,1.2,24))]
def kf(p):
    q=p/KR;y=q[...,1]+.045*q[...,0]**2;w=np.stack([q[...,0],y,q[...,2]],-1);d=ell(w,(0,0,0),(3.5,1.9,1.5) if not PIG else (4.6,2.1,1.15));d=smin(d,1e3+d,1);d=np.maximum(d,-(np.linalg.norm(w-A([0,-2.35,0]),axis=-1)-.75))
    if COW: # soft lobes of uneven size, packed like cobbles
        m=np.linalg.norm(w/A([3.5,1.9,1.5]),axis=-1);sw=w/np.maximum(m,.2)[...,None];t=np.sort(np.stack([np.linalg.norm(sw-c,axis=-1)*z for c,z in LOBE]),0);d=d-.16+.62*np.exp(-(t[1]-t[0])/.20)*ss(.35,.8,m)+.10*np.minimum(t[0],1.3)**2*ss(.35,.8,m)
    return d*KR*.75
def kc(p,d):
    q=p/KR;b=fbm(p*1.3);ou=mx(C(.15,.028,.024),C(.215,.05,.038),b);x,y=q[...,0],q[...,1]+.045*q[...,0]**2;L=4.6 if PIG else 3.5;r=np.sqrt((x/L)**2+(y/2)**2+(q[...,2]/1.6)**2);a=np.arctan2(y+.6,x*.55);pyr=.5+.5*np.cos(a*(9 if not COW else 7));med=mx(C(.17,.028,.03),C(.36,.12,.10),pyr)*(.85+.3*noise(np.stack([a*16,r*2,p[...,2]*0],-1)))[...,None]
    inn=d>.10;c=mx(ou,mx(C(.30,.065,.05),med,ss(.80,.68,r+.05*pyr)),inn*1.);core=ss(.42,.32,np.sqrt((x/(L*.95))**2+((y+.35)/1.9)**2)+.05*np.cos(a*9)+.10*(b-.5));c=mx(c,mx(C(.80,.70,.56),C(.62,.40,.33),ss(.55,.7,fbm(p*2.2))),core*inn);hil=ss(.9,.3,np.linalg.norm(np.stack([x,y+2.0,q[...,2]],-1),axis=-1));return mx(c,C(.75,.63,.47),hil)
def core(p):q=p/KR;x,y=q[...,0],q[...,1]+.045*q[...,0]**2;L=4.6 if PIG else 3.5;a=np.arctan2(y+.6,x*.55);return (np.sqrt((x/(L*.95))**2+((y+.35)/1.9)**2)+.05*np.cos(a*9)-.40)*1.6*KR
def kidney():m=KR;return Part(kf,kc,(-5*m,-2.7*m,-1.8*m),(5*m,2.4*m,1.8*m),.085*m,24)
# ---- tongue
TR=1.5 if COW else 1.0 if PIG else .85
def tonf(p,off=0):
    q=p/TR;x=q[...,0];w=np.interp(x,[-9,-8,-5,0,4,7,9],[2.0,2.0,2.05,2.3,2.7,2.9,2.4]);h=np.interp(x,[-9,-8,-5,0,4,7,9],[.3,.6,.95,1.5,2.2,2.5,2.1]);e=np.sqrt(np.clip(1-(np.clip(-x-5.6,0,None)/3.4)**2,.02,1));w=1.25*w*e+.02;h=h*(.45+.55*e);z=q[...,2]-h*.8;d=(np.sqrt((q[...,1]/w)**2+(z/h)**2)-1)*np.minimum(w,h);d=np.maximum(d,np.maximum(-x-9,x-8.2-.6*np.sin(q[...,1]*1.6)-.3*np.sin(q[...,2]*3)))+.10*np.exp(-(q[...,1]/.25)**2)*(z>0)-.05*(noise(q*5)-.5)*2*(z>0);return (d+off)*TR*.8
def tonc(p,d,peel=None):
    q=p/TR;x,z=q[...,0],q[...,2];h=np.interp(x,[-9,-8,-5,0,4,7,9],[.3,.6,.95,1.5,2.2,2.5,2.1]);top=ss(-.1,.35,(z-h*.8)/h);pap=noise(p*7);dor=mx(C(.50,.31,.27),C(.66,.50,.45),pap)*(.85+.3*fbm(p))[...,None];dor=mx(dor,C(.20,.16,.15),(ss(.5,.62,fbm(p*.45+9))*.6 if not PIG else 0*x))
    und=mx(C(.45,.16,.15),C(.58,.27,.24),fbm(p*1.1));c=mx(und,dor,top);rt=ss(4.6,6.2,x+.8*fbm(p));raw=mx(C(.22,.03,.032),C(.72,.58,.44),ss(.50,.60,fbm(p*.9+2)));c=mx(c,raw,rt*np.maximum(1-top,ss(7.2,7.8,x)));return mx(c,meatin(p,d),ss(.12,.3,d))
def meatin(p,d):f=noise(p*A([1.4,4,4]));return mx(mx(C(.25,.045,.045),C(.36,.10,.09),f),C(.62,.45,.36),ss(.60,.7,fbm(p*1.6))*.7)
def cooked(p,d):f=noise(p*A([1.2,3.5,3.5]));c=mx(C(.20,.105,.078),C(.30,.175,.135),f);c=mx(c,C(.42,.31,.23),ss(.58,.68,fbm(p*1.4))*.6);return c
def tongue(k=0):
    m=TR
    if k==0:return Part(tonf,tonc,(-9.6*m,-3.4*m,-1.4*m),(9.4*m,3.4*m,5.2*m),.115*m,22)
    lim=lambda p:-1.0+.7*np.sin(p[...,1]/m*1.3) # peeled from the thick end down to here
    def f(p):return np.maximum(tonf(p,.0)+.16*m*ss(lim(p)-.15,lim(p)+.1,p[...,0]/m),p[...,0]-4.6*m)
    def c(p,d):r=ss(lim(p)-.12,lim(p)+.12,p[...,0]/m);sk=mx(C(.52,.42,.36),C(.70,.62,.55),noise(p*7));o=mx(sk,cooked(p,d),r);return mx(o,cooked(p,d),ss(.12,.3,d))
    s=Part(f,c,(-9.6*m,-3.4*m,-1.4*m),(4.9*m,3.4*m,5.2*m),.115*m,22);s.deep=tonf;return s
# ---- stomach and tripe
def sacf(p):
    if PIG:d=smin(smin(ell(p,(-3.5,0,3.6),(7.4,5.6,3.7)),ell(p,(4.5,2.6,3),(4.6,3.6,3.0)),2.2),cap(p,(-1.5,4.6,3.2),(-2,8.2,2.4),1.1,.9),.8);d=smin(d,cap(p,(8.4,3.4,2.6),(10.6,1.0,1.8),1.5,1.0),1.2)
    else:d=smin(smin(ell(p,(-4.5,2.6,4.2),(8.6,5.0,4.4)),ell(p,(-3.5,-3.4,3.7),(8.2,4.4,3.9)),.9),ell(p,(6.2,2.4,3.0),(4.4,4.0,3.2)),1.0);d=smin(d,ell(p,(8.0,-3.6,2.4),(5.0,2.6,2.3)),.6)
    return (np.maximum(d+.35*(fbm(p*.45)-.5)+.05*np.sin(noise(p*.8)*25),-p[...,2]))*.8
def sacc(p,d):
    b=fbm(p*.5);c=mx(C(.40,.33,.24),C(.60,.50,.38),b) if not PIG else mx(C(.56,.36,.30),C(.68,.50,.42),b);v=np.abs(fbm(p*.42+5)-.5);c=mx(c,C(.36,.04,.045),ss(.014,.003,v)*.75);v=np.abs(fbm(p*.8+11)-.5);c=mx(c,C(.42,.08,.08),ss(.010,.002,v)*.5);f=ss(.55,.68,fbm(p*.6+20));return mx(c,C(.76,.66,.48),f*.75)
def hexd(x,y,s):
    x,y=x/s,y/s;r=A([1,1.7320508]);P=np.stack([x,y],-1);a=(P%r)-r/2;b=((P-r/2)%r)-r/2;g=np.where((np.sum(a*a,-1)<np.sum(b*b,-1))[...,None],a,b);g=np.abs(g);return (.5-np.maximum(g[...,0]*.5+g[...,1]*.8660254,g[...,0]))*s
def sheetz(p):x,y=p[...,0],p[...,1];return .75+.55*np.sin(x*.42+.7*np.sin(y*.31))+.42*np.sin(y*.55+.9+.5*np.sin(x*.3))+.25*np.sin(x*.9-y*.7)
def tripef(p):
    x,y=p[...,0],p[...,1];z=p[...,2]-sheetz(p)-.15;w=p*A([1,1,0.]);r=(np.sqrt((x/10.6)**2+(y/7.4)**2)-1)*7.4+1.5*(fbm(w*.28)-.5)
    if PIG:t=.30+.22*np.abs(np.sin((y+1.6*np.sin(x*.35)+2*fbm(w*.4))*1.5))
    else:
        u=x+.7*np.sin(y*.45);hx=hexd(x+.5*noise(w*.7),y+.5*noise(w*.7+9),1.25);ho=.20+.62*ss(.17,.02,hx);to=.26+.22*noise(w*A([6.5,6.5,1]));k=ss(-1.0,.4,u-1.0+1.4*(noise(w*.5)-.5));t=ho*k+to*(1-k)
    return np.maximum(np.maximum(z-t,-z-.12),r)*.55
def tripec(p,d):
    z=p[...,2]-sheetz(p)-.15;b=fbm(p*.6);c=mx(C(.60,.50,.37),C(.76,.68,.55),b);c=c*(.62+.38*ss(.1,.6,z))[...,None]
    return mx(c,C(.70,.44,.37),.55+0*b) if PIG else c
def tripe():return Part(tripef,tripec,(-12.2,-9,-1),(12.2,9,3.4),.125,19)
# ---- gut
def path(n,seed,R,turns,wob):
    t=np.linspace(0,1,n);r=np.random.default_rng(seed);a=t*turns*2*np.pi;rad=R*(.38+.62*np.abs(np.sin(t*turns*1.9+.4)));x=rad*np.cos(a)*1.45+wob*np.sin(a*2.7+1);y=rad*np.sin(a)+wob*np.cos(a*2.1);z=np.zeros(n);return np.stack([x,y,z],1)
def pile(P,r):
    # lay the tube down in order so later loops ride over earlier ones
    P=P.copy();st=max(1,len(P)//900);Q=P[::st];z=np.full(len(Q),r)
    for i in range(1,len(Q)):
        j=max(0,i-int(5*r/ max(np.linalg.norm(Q[i,:2]-Q[i-1,:2]),1e-3)));
        if j>0:
            d=np.linalg.norm(Q[:j,:2]-Q[i,:2],axis=1);k=d<2*r
            if k.any():z[i]=max(z[i],(z[:j][k]+np.sqrt(np.maximum((2*r)**2-d[k]**2,0))*.9).max())
    z=np.convolve(np.pad(z,6,'edge'),np.ones(13)/13,'valid');P[:,2]=np.interp(np.arange(len(P)),np.arange(len(Q))*st,z);return P
def tube(P,rad,colf,h,flat=0):
    T=cKDTree(P);s=np.r_[0,np.cumsum(np.linalg.norm(np.diff(P,axis=0),axis=1))];m=rad*1.8
    def f(p):sh=p.shape[:-1];d,i=T.query(p.reshape(-1,3),distance_upper_bound=m*2);i=np.minimum(i,len(P)-1);d=np.where(np.isfinite(d),d,m*2);u=s[i];r=rad*(1+.13*np.sin(u*1.7/rad)+.10*np.sin(u*.83/rad+1)) if not flat else rad*(1+.10*np.sin(u*.9)+.14*(noise(p.reshape(-1,3)*A([3,3,3]))-.5));return (d-r).reshape(sh)*.8
    return Part(f,colf,P.min(0)-m,P.max(0)+m,h,20)
def gutc(p,d):b=fbm(p*.7);c=mx(C(.50,.28,.235),C(.66,.45,.38),b);v=np.abs(fbm(p*.75+4)-.5);c=mx(c,C(.38,.03,.045),ss(.016,.003,v)*.6);return mx(c,C(.42,.34,.20),ss(.62,.72,fbm(p*.33+8))*.5)
def casec(p,d):b=fbm(p*1.6);return mx(C(.66,.57,.49),C(.82,.76,.69),b)
def shift(P,o):P=P.copy();P[:,0]+=o[0];P[:,1]+=o[1];return P
# ---- what each picture holds
def gather(L):V=[];F=[];R=[];K=[];I=[];o=0;[ (V.append(v),F.append(f+o),R.append(r),K.append(c),I.append(i),(o:=o+len(v))) for v,f,r,c,i in L];return np.vstack(V),np.vstack(F),np.vstack(R),np.vstack(K),np.concatenate(I)
def slab(s,ax,a,b):n=A(ax,float);return s.cut(lambda p:np.maximum(p@n-b,a-p@n))
def halves(s,z=0):up=s.cut(lambda p:p[...,2]-z);dn=s.cut(lambda p:z-p[...,2]);return up,dn # each keeps one side of the flat cut
def make(k):
    if k=='liver1':
        L=[mesh(liver())]
        if BILE:o=L[0][0];b=Part(gall,bilec,(GB[0]-1.6,GB[1]-3.9,LH-.4),(GB[0]+1.6,GB[1]+3.8,LH+2.3),.09,19);v=mesh(b,None,(0,0),False);off=liver();c=(o[:,:2].max(0)+o[:,:2].min(0))/2;v[0][:,:2]=v[2][:,:2]-(L[0][2][:,:2].max(0)+L[0][2][:,:2].min(0))/2;v[0][:,2]=v[2][:,2]-L[0][2][:,2].min();L.append(v)
        return L
    if k=='liver2':return [mesh(liver())]
    if k=='liver3':
        s=liver();x=5.5 if PIG else 4;L=[mesh(slab(s,(1,0,0),-99,x),None,(-6.5,0))];w=1.1
        for i in range(3):L.append(mesh(slab(s,(1,0,0),x+.3+i*(w+.1),x+.3+i*(w+.1)+w),rot('z',[8,-5,12][i])@rot('y',-90)@np.eye(3),(8.2+i*4.6,[.4,-.5,.3][i])))
        return L
    if k=='heart1':return [mesh(_hd(heart()),rot('z',200))]
    if k in('heart2','heart3'):
        s=_hd(heart());m=HR
        if k=='heart2':a,b=halves(s,0);return [mesh(a,rot('z',100),(-5.4*m,0)),mesh(b,rot('z',80)@rot('x',180),(5.4*m,0))]
        # trimmed: the tubes and fat are gone, sliced across
        t=s.cut(lambda p:p[...,0]-3.0*m);L=[mesh(slab(t,(1,0,0),-99,-2.0*m),rot('z',180),(-7.5*m,0))]
        for i in range(4):L.append(mesh(slab(t,(1,0,0),(-1.9+i*1.05)*m,(-1.0+i*1.05)*m),rot('z',[70,110,85,100][i])@rot('y',-90),((-.5+(i%2)*7.8)*m,(3.7 if i<2 else -3.9)*m)))
        return L
    if k=='kid1':s=kidney();m=KR;return [mesh(s,rot('z',18),(-4.6*m,.5)),mesh(s,rot('z',165),(4.8*m,-.6))]
    if k in('kid2','kid3'):
        s=kidney();m=KR;s.deep=kf
        if k=='kid3':s=s.cut(lambda p:-core(p))
        a,b=halves(s,0);return [mesh(a,rot('z',12),(-4.8*m,1.2*m)),mesh(b,rot('z',-10)@rot('x',180),(4.8*m,-1.0*m))]
    if k=='tongue1':return [mesh(tongue(0),rot('z',4))]
    if k=='tongue2':return [mesh(tongue(1),rot('z',4))]
    if k=='tongue3':
        s=tongue(1);m=TR;s.col=lambda p,d:cooked(p,d);t=slab(s,(1,0,0),-99,-.4*m);u=lambda i:slab(s,(1,0,0),(-.2+i*1.05)*m,(.7+i*1.05)*m);return [mesh(t,None,(-6.4*m,0))]+[mesh(u(i),rot('z',[80,100,88,95][i])@rot('y',-90),((1.6+(i%2)*5.4)*m,(2.5 if i<2 else -2.6)*m)) for i in range(4)]
    if k=='tripe1':return [mesh(Part(sacf,sacc,(-14,-8.5,-.3),(14,10,9),.17,19))]
    if k=='tripe2':return [mesh(tripe())]
    if k=='tripe3':
        s=tripe();L=[mesh(slab(s,(1,0,0),2.6,99),None,(-9,0))]
        for i in range(5):L.append(mesh(slab(s,(1,0,0),-6.2+i*1.7,-6.2+i*1.7+1.25),rot('z',[4,-6,7,-3,5][i]),(-1.6+i*2.9,[.3,-.6,.5,-.3,.2][i])))
        return L
    if k=='gut1':r=1.35 if COW else 1.1 if PIG else .85;return [mesh(tube(pile(path(9000,3,7.2,6.3,1.6),r),r,gutc,.13))]
    if k=='gut2':
        r=.34 if not COW else .5;P=pile(path(9000,5,5.6,9.4,.5),r);return [mesh(tube(P,r,casec,.075,1))]
    raise SystemExit(k)
NAMES='liver1 liver2 liver3 heart1 heart2 heart3 kid1 kid2 kid3 tongue1 tongue2 tongue3 tripe1 tripe2 tripe3 gut1 gut2'.split()
if __name__=='__main__':
    out=sys.argv[1];os.makedirs(out,exist_ok=True)
    for k in sys.argv[2:] or NAMES:
        V,F,R,K,I=gather(make(k));f=A([0,-.93,.37]);f/=np.linalg.norm(f);ri=np.cross(f,[0,1.,0]);ri/=np.linalg.norm(ri);U=np.cross([0,1.,0],ri);Q=np.outer(V[:,0],ri)+np.outer(V[:,1],U)+np.outer(V[:,2]+.02,[0,1.,0]);us=np.cross(ri,f);sx,sy=Q@ri,Q@us
        sat=np.clip(1-K[:,1]/np.maximum(K[:,0],1e-3),0,1);dk={'liver':.30,'heart':.50,'kid':.48}.get(k.rstrip('123'),.72);K=K*(1-(1-dk)*ss(.35,.75,sat))[:,None]*({'tongue':.66,'tripe':.72,'gut':.74}.get(k.rstrip('123'),1.)) # lean organs are darker than they look under the lamps
        n=np.cross(Q[F[:,1]]-Q[F[:,0]],Q[F[:,2]]-Q[F[:,0]]);vol=(Q[F[:,0]]*n).sum()
        if vol<0:F=F[:,::-1]
        wd=max(np.ptp(sx),np.ptp(sy)*4/3)*1.14;c=ri*(sx.max()+sx.min())/2+us*(sy.max()+sy.min())/2
        with open(f'{out}/loin_{k}.film','wb') as h:
            np.array([len(Q),F.size],np.int32).tofile(h);np.r_[f,us,c,wd].astype(np.float32).tofile(h);F.astype(np.uint32).tofile(h);np.hstack([Q,R]).astype(np.float32).tofile(h);np.hstack([(K**(1/2.2)*255),I[:,None]]).clip(0,255).round().astype(np.uint8).tofile(h)
        print(SP,k,len(Q),round(wd,1),flush=True)
