"""The people who work in the shop: python tools/people.py out_dir   (needs numpy, scikit-image)
Sculpts a man and a woman from smooth shapes, gives every point a part number, a shade and a skeleton, and writes img/room/man.bin and woman.bin.
Metres. x = their left, y = up, z = the way they face."""
import sys,json,gzip,struct,numpy as np
from skimage.measure import marching_cubes
OUT=sys.argv[1];V=lambda *a:np.array(a,float)
SKIN,HAIR,SHIRT,TROUSER,BOOT,SOLE,EYE,LIP,CAP,BROW,IRIS,APRON,NAIL=range(13)
def bones(f):
    w=.165 if f else .19;h=.1 if f else .092
    J=dict(hips=V(0,.95,0),spine=V(0,1.08,-.005),chest=V(0,1.25,-.015),neck=V(0,1.475,-.022),head=V(0,1.56,-.002))
    for s,n in((1,'L'),(-1,'R')):
        J['arm'+n]=V(s*w,1.415,-.02);J['fore'+n]=V(s*(w+.135),1.155,-.03);J['hand'+n]=V(s*(w+.245),.925,.012)
        d=J['hand'+n]-J['fore'+n];J['grip'+n]=J['hand'+n]+d/np.linalg.norm(d)*.08
        J['leg'+n]=V(s*h,.915,0);J['shin'+n]=V(s*(h+.008),.50,.008);J['foot'+n]=V(s*(h+.012),.085,-.022)
    return J
NAMES=['hips','spine','chest','neck','head','armL','foreL','handL','armR','foreR','handR','legL','shinL','footL','legR','shinR','footR','gripL','gripR']
def smin(a,b,k):
    h=np.clip(.5+.5*(b-a)/k,0,1);return b+(a-b)*h-k*h*(1-h)
def cap(P,a,b,ra,rb,sq=1,ax=2):
    """tapered limb, optionally flattened along one axis"""
    p=P-a;d=b-a
    if sq!=1:p=p.copy();d=d.copy();p[...,ax]/=sq;d[ax]/=sq
    t=np.clip((p@d)/(d@d),0,1);return (np.linalg.norm(p-t[...,None]*d,axis=-1)-(ra+(rb-ra)*t))*(min(1,sq))
def ell(P,c,r):
    q=(P-c)/r;k=np.linalg.norm(q,axis=-1);return (k-1)*min(r)
def body(P,J,f,trunk=False):
    """distance and part for clothes, arms, hands and boots"""
    x,y,z=P[...,0],P[...,1],P[...,2];L=[]
    # torso
    b=.9 if f else 1
    t=ell(P,V(0,1.29,-.012),V(.158*b+.004,.20,.112*b));t=smin(t,ell(P,V(0,1.40,-.03),V(.165*b,.075,.082)),.07)
    t=smin(t,ell(P,V(0,1.10,.002),V(.142 if f else .15,.16,.105)),.08);t=smin(t,ell(P,V(0,.965,-.006),V(.172 if f else .16,.125,.118)),.07)
    if f:
        for s in(1,-1):t=smin(t,ell(P,V(s*.073,1.265,.068),V(.066,.064,.058)),.05)
    else:t=smin(t,ell(P,V(0,1.08,.045),V(.12,.12,.082)),.08)
    for n,s in(('L',1),('R',-1)):
        t=smin(t,cap(P,J['chest']+V(s*.05,.185,-.012),J['arm'+n]+V(0,0,0),.05,.056*b),.05)
    # collar
    # fold ripples in the shirt
    rip=.0022*np.sin(y*62+3*np.sin(x*19)+z*20)*np.clip((1.24-y)/.1,0,1)*np.clip((y-.99)/.05,0,1)
    if trunk:
        t=smin(t,ell(P,V(0,.95,-.006),V(.176 if f else .164,.115,.122)),.03)
        for n,s in(('L',1),('R',-1)):t=smin(t,cap(P,J['leg'+n]+V(0,.02,0),J['shin'+n],.096 if f else .093,.07),.03)
        return t
    t=smin(t,np.sqrt((np.hypot(x/.96,z+.022-.25*(y-1.47))-(.062 if not f else .054))**2+(y-1.478+.35*np.clip(z,-.1,.1))**2)-.0085,.006)
    t=t+rip;L.append((t,SHIRT))
    for n,s in(('L',1),('R',-1)):
        a,e,h=J['arm'+n],J['fore'+n],J['hand'+n];d=(e-a)/np.linalg.norm(e-a);u=((P-a)@d)
        sl=cap(P,a,a+(e-a)*.80,.058*b,.053*b);sl=sl+.0022*np.sin(u*85+x*30+2*np.sin(z*40));sl=np.maximum(sl,u-.232);L.append((sl,SHIRT))
        cuff=np.maximum(np.maximum(cap(P,a,a+(e-a)*.80,.0585*b,.057*b),u-.236),.212-u);L.append((cuff,SHIRT))
        m=smin(cap(P,a,e,.047*b,.038*b),cap(P,e,e+(h-e)*.35,.038*b,.041*b),.03);m=smin(m,cap(P,e+(h-e)*.3,h,.041*b,.026*b,.86),.03)
        # hand: palm, four fingers a little curled, thumb
        dn=(h-e)/np.linalg.norm(h-e);fw=V(0,0,1);fw=fw-dn*(fw@dn);fw/=np.linalg.norm(fw);out=np.cross(dn,fw)*s;k=.92 if f else 1
        pal=cap(P,h+dn*.012,h+dn*.07*k,.02,.026*k);
        for i in(-1,0,1):pal=smin(pal,cap(P,h+dn*.015+fw*i*.012,h+dn*.078*k+fw*i*.023*k,.0155,.0135*k),.012)
        for i,l in enumerate((.063,.074,.07,.054)):
            q=h+dn*.082*k+fw*(.031-.0205*i)*k;cu=out*(-.022);p1=q+dn*l*.5*k+cu*.25;p2=q+dn*l*.93*k+cu
            fg=smin(cap(P,q,p1,.0098*k,.0088*k),cap(P,p1,p2,.0088*k,.0072*k),.004);pal=smin(pal,fg,.007)
        th=h+dn*.028+fw*.021;p1=th+dn*.037*k+fw*.026*k-out*.006;p2=p1+dn*.034*k+fw*.008-out*.006
        pal=smin(pal,smin(cap(P,th,p1,.014*k,.0112*k),cap(P,p1,p2,.0108*k,.0085*k),.005),.012);m=smin(m,pal,.016);L.append((m,SKIN))
    # trousers and boots
    tr=None
    for n,s in(('L',1),('R',-1)):
        a,k_,q=J['leg'+n],J['shin'+n],J['foot'+n]
        l=smin(cap(P,a+V(0,.02,0),k_,.093 if f else .09,.062),cap(P,k_,q+V(0,.25,0),.062,.062),.03);l=smin(l,ell(P,a+V(s*-.01,.02,-.045),V(.088,.09,.075)),.05)
        l=l+.0028*np.sin(y*48+x*25*s+2*np.sin(z*30))*np.exp(-((y-.5)/.13)**2);l=np.maximum(l,.30-y);tr=l if tr is None else smin(tr,l,.012)
        bt=cap(P,k_-V(0,.125,-.004),q+V(0,.04,0),.071,.056);bt=np.maximum(bt,y-.375);bt=smin(bt,cap(P,q+V(0,-.02,-.018),q+V(s*.008,-.034,.135),.05,.044),.035);bt=np.maximum(bt,.004-y)
        rim=np.maximum(cap(P,k_-V(0,.125,-.004),q+V(0,.04,0),.0775,.06),np.abs(y-.368)-.008);bt=smin(bt,rim,.004)
        so=np.maximum(np.minimum(cap(P,q+V(0,-.05,-.022),q+V(s*.008,-.05,.14),.0535,.0495)*1.0,9),np.maximum(y-.028,.0-y));L+=[(bt,BOOT),(so,SOLE)]
    tr=smin(tr,np.maximum(ell(P,V(0,.95,-.006),V(.176 if f else .164,.115,.122)),y-1.0),.03);L.append((tr,TROUSER))
    return pick(L)
def pick(L):
    D=np.stack([d for d,_ in L]);i=D.argmin(0);R=np.array([r for _,r in L]);return D.min(0),R[i]
def head(P,J,f):
    o=J['head']+V(0,.105,.018);Q=P-o;x,y,z=Q[...,0],Q[...,1],Q[...,2];X=np.abs(x);S=np.stack([X,y,z],-1);g=.955 if f else 1;S=S/g;L=[]
    h=ell(S,V(0,.032,-.018),V(.0755,.094,.096));h=smin(h,ell(S,V(0,-.03,.022),V(.06,.075,.066)),.035)
    jaw=cap(S,V(.045,-.058,-.004),V(.013,-.092 if not f else -.09,.062),.02 if not f else .017,.0165 if not f else .0145);h=smin(h,jaw,.032)
    h=smin(h,ell(S,V(.043,-.012,.05),V(.024,.019,.022)),.026)            # cheekbones
    h=smin(h,ell(S,V(0,.041,.066),V(.052,.02,.0145 if not f else .012)),.022)   # brow
    h=-smin(-h,ell(S,V(.0315,.0145,.0885),V(.0165,.0115,.0135)),.012)    # sockets
    h=smin(h,cap(S,V(0,.026,.078),V(0,-.018,.0975),.0062,.0095),.012);h=smin(h,ell(S,V(.0098,-.0225,.0885),V(.0074,.0065,.0085)),.007);h=smin(h,ell(S,V(0,-.0215,.0965),V(.0088,.0078,.0088)),.006)
    nos=ell(S,V(.0062,-.0305,.0915),V(.0034,.0028,.0045));h=-smin(-h,nos,.003)
    h=smin(h,ell(S,V(0,-.052,.072),V(.026,.019,.0155)),.014)             # mouth mound
    lipU=ell(S,V(.007,-.0475,.0845),V(.0165,.0048,.0062));lipL=ell(S,V(0,-.0575,.0835),V(.0165,.0058,.0068));lip=np.minimum(lipU,lipL)
    h=smin(h,ell(S,V(0,-.0855,.074),V(.0155,.0125,.0125)),.014)          # chin
    # lids and eyes
    lid=np.minimum(ell(S,V(.0315,.0205,.0735),V(.0155,.0052,.0105)),ell(S,V(.0315,.0085,.0735),V(.0145,.0035,.0095)));h=smin(h,lid,.004)
    eye=np.linalg.norm(S-V(.0315,.0145,.0675),axis=-1)-.0128
    # ears
    ear=ell(S,V(.0755,.004,-.012),V(.0075,.028,.0165));ear=smin(ear,ell(S,V(.074,-.022,-.004),V(.006,.0095,.008)),.006);ear=-smin(-ear,ell(S,V(.0815,.006,-.008),V(.005,.0165,.0088)),.004);h=smin(h,ear,.005)
    neck=cap(P,J['neck']-V(0,.03,.006),J['head']+V(0,.045,.0),.057 if not f else .048,.054 if not f else .0445);neck=smin(neck,cap(np.stack([np.abs(P[...,0]),P[...,1],P[...,2]],-1),V(.012,1.45,.03),V(.05,1.60,-.015),.012,.012),.02);h=smin(h,neck,.022)
    L.append((h,SKIN));L.append((eye,EYE));L.append((lip,LIP))
    brow=cap(S,V(.017,.034,.0885),V(.045,.0365,.0705),.0042 if not f else .003,.0026);L.append((brow+.0008,BROW))
    # hair below the cap: short back and sides, or tied in a bun
    strand=.0012*np.sin(np.arctan2(Q[...,0],-z)*95+y*40);line=.022+.05*np.clip(z/.09,0,1)
    if f:
        hr=ell(S,V(0,.03,-.024),V(.083,.1,.0985))+strand;hr=np.maximum(hr,(z/g-.038)-.6*np.clip(y,0,1));hr=np.maximum(hr,-.052-y-.25*np.clip(-z,0,1)*0);side=np.maximum(np.maximum(-(X/g-.03),z/g+.012-.35*(y-.0)),-9);hr=np.maximum(hr,np.where(y<.03,z/g+.026,-9))
        bun=np.linalg.norm((S-V(0,.012,-.137))/V(1,.95,.85),axis=-1)-.034+strand*1.4;hr=smin(hr,bun,.012)
    else:
        hr=ell(S,V(0,.034,-.021),V(.0795,.097,.0985))+strand*.6;hr=np.maximum(hr,np.where(y<.034,z/g+.024+(y-.034)*.25,-9));hr=np.maximum(hr,-.058-y);hr=np.maximum(hr,z/g-.05)
    L.append((hr,HAIR))
    # cap with a peak
    c=ell(S,V(0,.045,-.016),V(.0855,.0905,.1035));c=np.maximum(c,(.052+.10*np.clip(-z,-.01,.06)*-.25)-y);seam=.0012*np.exp(-(np.abs(np.sin(np.arctan2(Q[...,0],z+.016)*3))/.05)**2);c=c-seam
    pk=np.maximum(np.abs(y/g-(.054-.32*X-.22*np.clip(z-.075,0,1)+ -4*0*X**2-1.6*X**2))-.0042,np.sqrt((X/g/.068)**2+(np.clip(z/g-.055,-9,9)/.092)**2)*.07-.07);pk=np.maximum(pk,.05-z);L+= [(c,CAP),(pk,CAP)]
    btn=np.linalg.norm(S-V(0,.136,-.016),axis=-1)-.006;L.append((btn,CAP))
    return pick(L)
def mesh(fn,lo,hi,s):
    n=[int(np.ceil((b-a)/s))+1 for a,b in zip(lo,hi)];ax=[lo[i]+s*np.arange(n[i]) for i in range(3)];D=np.empty(n,np.float32)
    for i in range(0,n[0],24):
        P=np.stack(np.meshgrid(ax[0][i:i+24],ax[1],ax[2],indexing='ij'),-1);D[i:i+24]=fn(P)[0]
    v,t,_,_=marching_cubes(D,0,spacing=(s,)*3);v=v+np.array(lo)
    # settle each point on the true surface, then take the true slope as its normal
    def grad(v,e=.0012):
        g=np.stack([fn(v+e*k)[0]-fn(v-e*k)[0] for k in np.eye(3)],-1);return g/(np.linalg.norm(g,axis=-1,keepdims=True)+1e-9)
    v=v-(np.clip(fn(v)[0],-.4*s,.4*s)[:,None])*grad(v,.3*s)*.8
    E=np.concatenate([t[:,[0,1]],t[:,[1,2]],t[:,[2,0]]]);k=np.bincount(E[:,0],minlength=len(v))+1e-9
    for w in(.45,-.3):v=v+w*(np.stack([np.bincount(E[:,0],v[E[:,1],i],len(v)) for i in range(3)],-1)/k[:,None]-v)
    n_=grad(v,.32*s);r=fn(v-n_*.0004)[1];fl=np.einsum('ij,ij->i',np.cross(v[t[:,1]]-v[t[:,0]],v[t[:,2]]-v[t[:,0]]),n_[t].mean(1));
    if np.median(fl)<0:t=t[:,::-1]
    # how shut in each point is
    a=np.zeros(len(v))
    for d,w in((.006,.35),(.018,.35),(.045,.3)):a+=w*np.clip(fn(v+n_*d)[0]/d,0,1)
    return v,t,n_,r,a
def weights(v,J,f,part):
    P=dict(hips=(J['hips']-V(0,.02,0),J['spine'],.15),spine=(J['spine'],J['chest'],.14),chest=(J['chest'],J['neck']-V(0,.05,0),.15),neck=(J['neck'],J['head'],.05),head=(J['head']+V(0,.03,0),J['head']+V(0,.17,0),.08))
    for n in'LR':
        P['arm'+n]=(J['arm'+n],J['fore'+n],.05);P['fore'+n]=(J['fore'+n],J['hand'+n],.04);P['hand'+n]=(J['hand'+n],J['hand'+n]+(J['hand'+n]-J['fore'+n])*.6,.03);P['leg'+n]=(J['leg'+n],J['shin'+n],.085);P['shin'+n]=(J['shin'+n],J['foot'+n],.06);P['foot'+n]=(J['foot'+n],J['foot'+n]+V(0,-.03,.12),.05)
    W=np.zeros((len(v),19))
    if part=='head':
        t=np.clip((v[:,1]-1.50)/.085,0,1);t=t*t*(3-2*t);W[:,4]=t;b=np.clip((v[:,1]-1.43)/.05,0,1);W[:,3]=(1-t)*b;W[:,2]=(1-t)*(1-b)
    else:
        for i,n in enumerate(NAMES[:17]):
            a,b,r=P[n];d=cap(v,a,b,0,0);W[:,i]=np.exp(-(d/r)**2*2.2)/r**.5
        # limbs belong to one side, and an arm never drags the leg beside it
        x=v[:,0]
        for i,n in enumerate(NAMES[:17]):
            if n[-1]in'LR' and n not in('hips',):
                s=1 if n[-1]=='L' else -1;W[:,i]*=np.clip(.5+x*s/.05,0,1)
        def ramp(u,lo,hi):q=np.clip((u-lo)/(hi-lo),0,1);return q*q*(3-2*q)
        for s,n in((1,'L'),(-1,'R')):
            ia,ifo,ih=[NAMES.index(k+n) for k in('arm','fore','hand')];il,ish,ift=[NAMES.index(k+n) for k in('leg','shin','foot')]
            A,E,H=J['arm'+n],J['fore'+n],J['hand'+n];d1=(E-A)/np.linalg.norm(E-A);d2=(H-E)/np.linalg.norm(H-E)
            onarm=(cap(v,A,E,0,0)<.075)&((v-A)@d1>-.09)|(cap(v,E,H+d2*.2,0,0)<.075);onarm&=(x*s>.1)&((part!='x'))
            q=(v-A)@d1;tors=1-ramp(q,-.05,.075);u=(v-E)@d2;e=ramp((v-E)@((d1+d2)/np.linalg.norm(d1+d2)),-.035,.035);w=ramp((v-H)@d2,-.02,.02)
            sel=onarm&~((v[:,1]<1.05)&(np.abs(x)<A[0]*s+.05));B=np.zeros((sel.sum(),19));tq,eq,wq=tors[sel],e[sel],w[sel];B[:,2]=tq;B[:,ia]=(1-tq)*(1-eq);B[:,ifo]=(1-tq)*eq*(1-wq);fw=V(0,0,1)-d2*d2[2];fw/=np.linalg.norm(fw);gq=(ramp((v-H)@d2,.072,.094)*((v-H)@fw<.0435))[sel];B[:,ih]=(1-tq)*eq*wq*(1-gq);B[:,17+(n=='R')]=(1-tq)*eq*wq*gq;W[sel]=B
            leg=(v[:,1]<.99)&(x*s>=0)&~sel;hy=ramp(-v[:,1],-1.0,-.84);kn=ramp(-v[:,1],-.555,-.445);an=ramp(-v[:,1],-.14,-.075);side=.5+.5*ramp(np.abs(x),0,.035);B=np.zeros((leg.sum(),19));a_,k_,f_,sd=hy[leg],kn[leg],an[leg],side[leg];other=NAMES.index('leg'+('R' if n=='L' else 'L'))
            B[:,0]=1-a_;B[:,il]=a_*(1-k_)*sd;B[:,other]=a_*(1-k_)*(1-sd);B[:,ish]=a_*k_*(1-f_);B[:,ift]=a_*k_*f_;W[leg]=B
            # the trunk keeps to its own bones
        tr=(W[:,5:11].sum(1)<1e-9)|((np.abs(x)<.13)&(v[:,1]>.99));mid=tr&(v[:,1]>=.99);y=v[:,1];s1=ramp(y,1.0,1.12);s2=ramp(y,1.15,1.28);B=np.zeros((mid.sum(),19));B[:,0]=(1-s1)[mid];B[:,1]=(s1*(1-s2))[mid];B[:,2]=(s1*s2)[mid];
        lim=W[mid][:,5:11].sum(1,keepdims=True)>.5;W[mid]=np.where(lim&(np.abs(x[mid])[:,None]>.13),W[mid],B)
    return W/W.sum(1,keepdims=True)
def apron(J,f):
    """a striped bib apron: a sheet laid over the front, hung straight below the waist"""
    fn=lambda P:body(P,J,f,True);rows=np.concatenate([np.linspace(1.375,1.13,12),np.linspace(1.10,.47,20)]);nu=31;Vv=[];uv=[]
    for y in rows:
        half=np.interp(y,[.47,1.10,1.16,1.24,1.375],[1.95,2.0,1.25,.75,.62])
        for u in np.linspace(-1,1,nu):
            a=u*half;yy=max(y,.985) if y<1.0 else y;d=V(np.sin(a),0,np.cos(a));c=V(0,yy,-.005);r=np.arange(.3,.04,-.004);p=c+d*r[:,None];q=np.nonzero(fn(p)<.011)[0];R=r[q[0]] if len(q) else .1;p=c+d*(R+.002)
            if y<1.0:t=(1.0-y)/.53;p=p+d*(.035*t+.009*t*np.sin(a*7+1.0));p[1]=y
            Vv.append(p);uv.append((u*half*.17,y))
    v=np.array(Vv);g=v.reshape(len(rows),nu,3)
    for _ in range(3):
        m=g.copy();m[1:-1,1:-1]=.5*g[1:-1,1:-1]+.125*(g[:-2,1:-1]+g[2:,1:-1]+g[1:-1,:-2]+g[1:-1,2:]);m[...,1]=g[...,1];g=m
    t=[]
    for i in range(len(rows)-1):
        for j in range(nu-1):k=i*nu+j;t+=[[k,k+nu,k+1],[k+1,k+nu,k+nu+1]]
    t=np.array(t);v=g.reshape(-1,3);g0=g
    # the strap round the neck
    both=lambda P:np.minimum(body(P,J,f)[0],head(P,J,f)[0]);m=64;S_=[]
    for q in np.linspace(0,1,m):
        k=np.sin(np.pi*q);p=V(.09*np.cos(np.pi*q),1.372+.128*k**.75,.085-.185*k**.9)[None]
        for _ in range(8):
            e=np.eye(3)*.002;g_=np.concatenate([both(p+a)-both(p-a) for a in e]);g_/=np.linalg.norm(g_)+1e-9;p=p-g_*(both(p)-.002)*.8
        S_.append(p[0])
    S_=np.array(S_)
    for _ in range(4):S_[1:-1]=.5*S_[1:-1]+.25*(S_[:-2]+S_[2:])
    n=np.cross(np.gradient(g,axis=1),np.gradient(g,axis=0)).reshape(-1,3);n/=np.linalg.norm(n,axis=1,keepdims=True);n*=np.sign((n*(v-V(0,0,-.05))*V(1,0,1)).sum(1))[:,None]
    if (np.cross(v[t[:,1]]-v[t[:,0]],v[t[:,2]]-v[t[:,0]])*n[t[:,0]]).sum(1).mean()<0:t=t[:,::-1]
    k0=len(v);rib=[];rt=[];rn=[]
    for i,p in enumerate(S_):
        o_=p-V(0,p[1],-.02);o_/=np.linalg.norm(o_);w_=V(0,1,0)*.8-o_*.6*np.sin(np.pi*i/63);w_/=np.linalg.norm(w_);rib+=[p-w_*.011+o_*.003,p+w_*.011+o_*.003];rn+=[o_,o_]
        if i:j=k0+2*i;rt+=[[j-2,j,j-1],[j-1,j,j+1]]
    v=np.vstack([v,rib]);n=np.vstack([n,rn]);t=np.vstack([t,rt]);uv+=[(.0,.0)]*len(rib)
    W=np.zeros((len(v),19));y=v[:,1];r=lambda lo,hi:(lambda q:q*q*(3-2*q))(np.clip((y-lo)/(hi-lo),0,1));s1=r(1.0,1.12);s2=r(1.15,1.28);lo=(1-r(.70,1.0))*.62;side=np.clip(.5+v[:,0]/.3,0,1)
    W[:,0]=(1-s1)*(1-lo);W[:,11]=(1-s1)*lo*side;W[:,14]=(1-s1)*lo*(1-side);W[:,1]=s1*(1-s2);W[:,2]=s1*s2
    return v,t,n,np.full(len(v),APRON),np.clip(.72+.28*np.cos(np.array(uv)[:,0]*41+1),.6,1),W,np.array(uv)
def person(f):
    J=bones(f);A=[];off=0
    B=mesh(lambda P:body(P,J,f),(-.5,0,-.2),(.5,1.52,.25),.0125);A.append((*B,weights(B[0],J,f,'body'),None))
    H=mesh(lambda P:head(P,J,f),(-.12,1.43,-.2),(.12,1.83,.19),.0052);v,t,n,r,a=H
    # iris and pupil are painted on the eyeball
    e=r==EYE;o=J['head']+V(0,.105,.018);g=.955 if f else 1;c=V(.0315*g,.0140*g,.0675*g+.0128*g);d=np.linalg.norm(np.stack([np.abs(v[:,0]-o[0]),v[:,1]-o[1],v[:,2]-o[2]],-1)-c,axis=1);r=np.where(e&(d<.0058),IRIS,r);A.append((v,t,n,r,a,weights(v,J,f,'head'),None))
    A.append(apron(J,f))
    vs,ts,ns,rs,sh,ws,uv=[],[],[],[],[],[],[]
    for v,t,n,r,a,W,u in A:vs.append(v);ts.append(t+off);ns.append(n);rs.append(r);sh.append(a);ws.append(W);uv.append(u if u is not None else np.zeros((len(v),2)));off+=len(v)
    v,t,n,r,a,W,u=map(np.concatenate,(vs,ts,ns,rs,sh,ws,uv))
    I=np.argsort(-W,1)[:,:4];w=np.take_along_axis(W,I,1);w=np.round(w/w.sum(1,keepdims=True)*255);w[:,0]+=255-w.sum(1);na=len(A[2][1])*3
    head_=json.dumps(dict(v=len(v),i=t.size,apron=[t.size-na,na],names=NAMES,joints={k:[round(float(c),4) for c in p] for k,p in J.items()})).encode();head_+=b' '*((-len(head_)-4)%4)
    D=[struct.pack('<I',len(head_)),head_,t.astype('<u4').tobytes(),np.round(v*10000).astype('<i2').tobytes(),np.round(u*1000).astype('<i2').tobytes(),np.round(n*127).astype('i1').tobytes(),r.astype('u1').tobytes(),np.round(a*255).astype('u1').tobytes(),I.astype('u1').tobytes(),w.astype('u1').tobytes()]
    p=f"{OUT}/{'woman' if f else 'man'}.bin";open(p,'wb').write(gzip.compress(b''.join(D),9));print(p,len(v),t.size//3,len(gzip.compress(b''.join(D),9)))
person(len(sys.argv)>2 and sys.argv[2]=='f')
