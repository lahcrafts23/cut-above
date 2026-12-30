"""Surfaces for the shop: python tools/surf.py img/room   Each is a seamless square picture; the last channel pictures (_n) are the bumps."""
import numpy as np,sys,os
from PIL import Image
from scipy.ndimage import gaussian_filter,gaussian_filter1d
O=sys.argv[1];os.makedirs(O,exist_ok=True);N=512;R=np.random.default_rng(5);yy,xx=np.mgrid[0:N,0:N]/N
def fb(sx,sy=None,o=5):
    """seamless cloudy noise, sx/sy = blob size in pixels"""
    sy=sy or sx;t=0
    for k in range(o):n=gaussian_filter(R.normal(0,1,(N,N)),(max(sy/2**k,.4),max(sx/2**k,.4)),mode='wrap');t=t+n/n.std()*.55**k
    return t/t.std()
mix=lambda a,b,t:np.asarray(a,float)*(1-t[...,None])+np.asarray(b,float)*t[...,None];cl=lambda x:np.clip(x,0,1)
def out(n,c,h=None,s=2.):
    Image.fromarray((cl(c)*255).astype('uint8')).save(f'{O}/{n}.webp',quality=82,method=6)
    if h is not None:
        gx=(np.roll(h,-1,1)-np.roll(h,1,1))*s;gy=(np.roll(h,-1,0)-np.roll(h,1,0))*s;v=np.stack([-gx,gy,np.ones_like(h)],-1);v/=np.linalg.norm(v,axis=-1)[...,None];Image.fromarray(((v*.5+.5)*255).astype('uint8')).save(f'{O}/{n}_n.webp',quality=84,method=6)
# concrete with stains, trowel marks and pits
a,b,g=fb(70),fb(12),R.normal(0,1,(N,N));st=cl((fb(90)-.5)*1.1);pit=(gaussian_filter(R.normal(0,1,(N,N)),.9,mode='wrap')>.92)*1.;c=mix((.46,.44,.41),(.60,.58,.54),cl(.5+a*.18+b*.10+g*.03));c=mix(c,(.30,.27,.24),st*.45);out('conc',c*(1-pit*.35)[...,None],b*.10+g*.03-pit*.5,1.2)
c=mix((.56,.57,.56),(.66,.67,.66),cl(.5+a*.12+b*.08+g*.03));out('sealed',c,b*.05+g*.01,.8)
# galvanised iron: pale crystals, dull streaks, a little rust
def cells(n):
    P=R.random((n,2));D=np.full((N,N),9.);I=np.zeros((N,N),int)
    for i,(x,y) in enumerate(P):dx=np.abs(xx-x);dy=np.abs(yy-y);d=np.minimum(dx,1-dx)**2+np.minimum(dy,1-dy)**2;q=d<D;D[q]=d[q];I[q]=i
    return R.random(n)[I]
q=cells(420);s=fb(5,120);ru=cl((fb(9,70)+fb(60)*.7-2.0)*.9);c=mix((.52,.545,.56),(.68,.70,.71),cl(.25+q*.35+s*.14));c=mix(c,(.36,.19,.10),ru*.75);out('tin',c)
def wood(c0,c1,c2,n,gap=0,knots=0,k=1.,w=1.):
    """n boards side by side, grain running along x"""
    H=np.zeros((N,N));C=np.zeros((N,N,3));b=N//n
    for i in range(n):
        r=slice(i*b,(i+1)*b if i<n-1 else N);h=r.stop-r.start;y=np.linspace(0,1,h)[:,None]+R.random()*9;x=np.arange(N)[None]/N;wv=gaussian_filter(R.normal(0,1,(h,N)),(h/4,190),mode='wrap');wv/=wv.std();u=y*4.5*k+wv*.16
        for _ in range(R.integers(0,3) if knots else 0):
            kx,ky=R.random(),R.uniform(.25,.75);dx=np.minimum(abs(x-kx),1-abs(x-kx))*N/h;d=np.sqrt((dx*.55)**2+(np.linspace(0,1,h)[:,None]-ky)**2);u=u+.9*np.exp(-(d/.11)**2)*3
        rg=(u*2)%1;rg=np.where(rg<.75,rg/.75,(1-rg)/.25);f=gaussian_filter(R.normal(0,1,(h,N)),(.5,16),mode='wrap');f/=f.std();t=cl(.16+rg*.52+f*.10+R.normal(0,.12));z=mix(c0,c1,t);z=mix(z,c2,cl(f*.5-.55)*.6*w);C[r]=z;H[r]=f*.10-rg*.12
        if gap:e=np.minimum(np.arange(h),np.arange(h)[::-1])[:,None];m=np.exp(-(e/gap)**2)*np.ones((1,N));C[r]*=(1-.72*m)[...,None];H[r]-=m*2
    return C,H
c,h=wood((.66,.47,.29),(.48,.30,.16),(.30,.18,.10),3,2.2,1);out('plank',c*(.92+.05*fb(50))[...,None],h,1.6)
c,h=wood((.74,.57,.38),(.60,.42,.25),(.42,.28,.16),1,0,1,1.4);out('stud',c,h,1.2)
c,h=wood((.40,.235,.13),(.24,.125,.065),(.12,.06,.03),1,0,0,1.6);out('wood',c,h,.7)
c,h=wood((.80,.61,.40),(.68,.47,.28),(.52,.34,.19),9,.8,0,.5,.6);out('maple',c*(.95+.03*fb(40))[...,None],h,.6)
c,h=wood((.70,.54,.36),(.60,.44,.28),(.46,.32,.20),1,0,1,.6);out('ply',c,h,.7)
# painted tongue and groove boards, standing up
h=np.zeros((N,N));m=np.zeros((N,N));b=N/4
for i in range(4):d=np.abs(((xx*N-i*b+N/2)%N)-N/2);m+=np.exp(-(d/3.2)**2)
f=fb(1.2,60);c=mix((.80,.765,.68),(.87,.84,.76),cl(.5+fb(80)*.15+f*.05));c*=(1-.42*cl(m))[...,None];c=mix(c,(.50,.42,.32),cl((fb(8)-2.5))*.6);out('board',c,-m*1.6+f*.06,1.6)
# white wall tiles, laid like bricks, and red floor tiles
def tiles(cx,cy,br,c0,c1,gr,gw,v,bump):
    r=np.floor(yy*cy).astype(int);u=xx*cx+(r%2)*.5*br;k=np.floor(u).astype(int)%cx;fx=(u%1)*N/cx;fy=((yy*cy)%1)*N/cy;e=np.minimum(np.minimum(fx,N/cx-fx),np.minimum(fy,N/cy-fy));t=R.random((cy,cx))[r,k];g=1-1/(1+np.exp(-(e-gw)*2.2));c=mix(c0,c1,cl(t*v+.5-v/2+fb(50)*.08+fb(3)*.03));c=mix(c,gr,g);return c,-g*2.2+np.exp(-((e-gw-2)/2.5)**2)*-.4+(R.random((cy,cx))[r,k]-.5)*xx*0+fb(30)*bump
c,h=tiles(4,8,1,(.86,.875,.87),(.95,.955,.95),(.56,.55,.52),1.5,.7,.10);out('tile',c,h,1.4)
c,h=tiles(4,4,0,(.44,.20,.135),(.58,.29,.20),(.33,.30,.27),2.2,.8,.10);out('quarry',c*(1+.05*R.normal(0,1,(N,N)))[...,None],h+R.normal(0,.06,(N,N)),1.2)
# brushed steel, sheet panel, chalkboard, rope
f=fb(46,.8,3);sc=cl(fb(30,.5,2)-2.2);c=mix((.63,.64,.65),(.75,.76,.77),cl(.5+f*.16+fb(90)*.12));out('steel',c+sc[...,None]*.1)
c=mix((.86,.87,.87),(.92,.925,.925),cl(.5+fb(60)*.2));out('white',c,fb(2)*.05,.8)
sm=cl(fb(40,14)*.5);c=mix((.075,.10,.09),(.20,.23,.22),sm*.55);out('chalk',c)
d=((xx*8+yy*8)%1);c=mix((.70,.55,.34),(.46,.33,.18),cl(np.abs(d-.5)*2)**2);out('rope',c*(1+.10*R.normal(0,1,(N,N)))[...,None],-np.abs(d-.5)*4,1.)
g1=fb(3,8);c=mix((.20,.27,.09),(.42,.46,.20),cl(.5+g1*.2+fb(60)*.2));out('grass',c)

# red brick, and a black and cream chequered floor (these come last, so the ones above stay as they are)
c,h=tiles(4,12,1,(.40,.185,.125),(.60,.32,.225),(.56,.52,.46),1.6,2.4,.12);sp=cl(fb(3)*.5-.55);c=mix(c,(.27,.13,.10),sp*.6);out('brick',c*(1+.05*R.normal(0,1,(N,N)))[...,None],h*.8+fb(2)*.10,1.4)
k=(np.floor(xx*4)+np.floor(yy*4))%2;fx=((xx*4)%1)*N/4;fy=((yy*4)%1)*N/4;e=np.minimum(np.minimum(fx,N/4-fx),np.minimum(fy,N/4-fy));v=np.exp(-(fb(60,30)/.10)**2)*.35;c=mix(mix((.80,.77,.70),(.60,.58,.53),v),mix((.085,.085,.09),(.30,.30,.30),v),k);g=1-1/(1+np.exp(-(e-.9)*2.6));out('check',mix(c,(.38,.36,.33),g),-g*1.6,1.1)
