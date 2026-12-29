"""The backstrap on the board: python3 tools/loin.py out_dir   writes loin1, loin1a, loin2 and loin3 .film files for tools/film.py."""
import sys,numpy as np
TH=np.radians(54);W=60.;f=np.array([0,-np.sin(TH),np.cos(TH)]);u=np.array([0,np.cos(TH),np.sin(TH)])
rng=np.random.default_rng(4)
def noise(p,s,seed=0):
    r=np.random.default_rng(seed);o=np.zeros(len(p))
    for k in range(10):d=r.normal(size=3);d/=np.linalg.norm(d);o+=np.sin(p@d*s*r.uniform(.6,1.8)+r.uniform(0,6.3))
    return o/4.5
def half(s):  # half width and height at s cm from the middle (left is the thick rump end)
    t=np.clip(np.abs(s)/23.2,0,1);e=np.sqrt(np.clip(1-t**np.where(s<0,3.2,2.6),0,1));k=1-.10*(s+23)/46;return 5.5*e*k+.05,3.3*e*k+.05
def body(s0,s1,n=620,m=380,cut0=False,cut1=False):
    s=np.linspace(s0,s1,n);a=np.linspace(0,2*np.pi,m,endpoint=False);S,A=np.meshgrid(s,a,indexing='ij');hw,hh=half(S);ca,sa=np.cos(A),np.sin(A)
    z=hw*np.sign(ca)*np.abs(ca)**.86;h=hh*np.sign(sa)*np.abs(sa)**.80;h=np.maximum(h,-hh*.72);z=z+.5*np.sin(S*.21)+.35*np.sin(S*.09+1);P=np.stack([S,h+half(S)[1]*.72,z],-1).reshape(-1,3)
    P[:,1]+=.22*noise(P*[.45,1,1],.9,1)*(P[:,1]>.3);P[:,2]+=.16*noise(P*[.4,1,1],1.1,2);P[:,1]=np.maximum(P[:,1],0)
    i=np.arange(n-1)[:,None]*m;j=np.arange(m)[None];j2=(j+1)%m;q=np.stack([i+j,i+j2,i+m+j2,i+m+j],-1).reshape(-1,4);F=np.concatenate([q[:,[0,1,2]],q[:,[0,2,3]]]);c=np.zeros(len(P),int)
    for on,k in((cut0,0),(cut1,n-1)):
        if on:  # a cut face, its own points so the edge stays crisp
            r=np.linspace(1,0,60);e=P[k*m:(k+1)*m];mid=e.mean(0);R=(mid+(e-mid)[None]*r[:,None,None]).reshape(-1,3);R[:,0]+=.07*noise(R,1.4,5)+.12*(1-np.repeat(r,m)**4)*(1 if k else -1)*.8;b=len(P);i2=np.arange(59)[:,None]*m;q=np.stack([i2+j,i2+j2,i2+m+j2,i2+m+j],-1).reshape(-1,4)+b;q=q[:,::-1] if k==0 else q;F=np.concatenate([F,q[:,[0,1,2]],q[:,[0,2,3]]]);P=np.concatenate([P,R]);c=np.concatenate([c,np.ones(len(R),int)])
    return P,F,c
def write(name,parts,silver):
    X,R,T,C,b=[],[],[],[],0
    for P,F,c,M,off in parts:
        rest=P.copy();n1=noise(rest*[.18,1,1],2.4,7);n2=noise(rest,.5,8);red=np.array([.118,.0135,.0155])[None]*(.92+.22*n1+.14*n2)[:,None]
        if silver:  # pearly sheet, whole or with the far strip gone
            y=(P@u)-2.0;ed=.35*noise(rest*[.5,1,1],.8,9);lo=-1.7+ed;hi=(9 if silver==1 else 2.35+.12*noise(rest*[.3,1,1],1,3));k=np.clip((y-lo)/1.1,0,1)*np.clip((hi-y)/.12,0,1)*np.clip((20.6+.5*n1-np.abs(P[:,0]))/.5,0,1)*(.86+.14*n1);k=np.clip(k,0,1)*(c==0);red=red*(1-k[:,None])+np.array([.62,.52,.52])*k[:,None]
        else:
            k=np.clip(noise(rest*[.25,1,1],1.1,11)-.55,0,1)*.7*(c==0);red=red*(1-k[:,None])+np.array([.40,.24,.23])*k[:,None]
        red[c==1]=np.array([.125,.0125,.0155])*(.95+.16*noise(rest[c==1],3.2,12)+.10*noise(rest[c==1],7,13))[:,None]
        Q=(P-off[0])@M.T+off[1];X.append(np.stack([-Q[:,0],Q[:,1],Q[:,2]],1));R.append(rest*[-1,1,1]+[0,40,0]);T.append(F[:,::-1]+b);C.append(np.concatenate([255*np.clip(red,0,1)**(1/2.2),np.full((len(P),1),5)],1));b+=len(P)
    X,R,T,C=map(np.concatenate,(X,R,T,C));c0=np.array([0,0,0])+(-2.25+2.0)*u
    with open(f'{sys.argv[1]}/{name}.film','wb') as o:
        o.write(np.array([len(X),T.size],np.int32).tobytes()+np.concatenate([f,u,c0,[W]]).astype(np.float32).tobytes()+T.astype(np.uint32).tobytes()+np.concatenate([X,R],1).astype(np.float32).tobytes()+C.astype(np.uint8).tobytes())
I=np.eye(3);Z=(np.zeros(3),np.zeros(3));w=body(-23,23)
write('loin1',[(*w,I,Z)],1);write('loin1a',[(*w,I,Z)],2);write('loin2',[(*w,I,Z)],0)
P=[(*body(-23,8.4,cut1=True),I,Z)]
def flat(tilt,turn):  # a slice lying on its cut face
    a,b=np.radians(tilt),np.radians(turn);A=np.array([[np.cos(a),-np.sin(a),0],[np.sin(a),np.cos(a),0],[0,0,1]]);B=np.array([[np.cos(b),0,np.sin(b)],[0,1,0],[-np.sin(b),0,np.cos(b)]]);return B@A
for s0,(x,z),turn in((8.4,(15.2,2.0),20),(11.5,(20.6,-4.6),-35),(14.6,(24.3,4.6),70)):
    b=body(s0,s0+3,n=60,cut0=True,cut1=True);mid=np.array([s0+3,2.2,b[0][:,2].mean()]);M=flat(90,turn);y=((b[0]-mid)@M.T)[:,1].min();P.append((*b,M,(mid,np.array([x,-y,z]))))
write('loin3',P,0)
