"""Combs a filmed short coat along the way the hair lies, so render grain reads as hair (used by film.py for cattle)."""
import numpy as np
from PIL import Image
from scipy.ndimage import map_coordinates,gaussian_filter,median_filter
def comb(a,mask,ang,n=9,step=1.0,keep=.30):
    """a: HxWx4 float 0..255, mask 0..1 where the coat is. Smears each hair along the way it lies, then puts back fine, longer strands."""
    H,W=a.shape[:2];al=a[...,3:]/255;pm=a[...,:3]*al;m=mask[...,None]
    yy,xx=np.mgrid[0:H,0:W].astype(float);w0=m*al
    wob=gaussian_filter(np.random.default_rng(1).normal(0,1,(H,W)),14);wob=wob/wob.std()*.22;c,s=np.cos(ang+wob),np.sin(ang+wob)
    med=np.stack([median_filter(pm[...,i],3) for i in range(3)],-1);src=med*.7+pm*.3
    num=np.zeros_like(pm);den=np.zeros((H,W,1))
    for k in range(-n,n+1):
        g=np.exp(-(k/(n*.55))**2);co=[yy+s*k*step,xx+c*k*step];q=map_coordinates(w0[...,0],co,order=1)[...,None]*g;den+=q
        for i in range(3):num[...,i]+=map_coordinates(src[...,i]*w0[...,0],co,order=1)*g
    sm=num/np.maximum(den,1e-3)
    r=np.random.default_rng(2).normal(0,1,(H,W));st=np.zeros((H,W))
    for k in range(-n,n+1):st+=map_coordinates(r,[yy+s*k,xx+c*k],order=1,mode='wrap')*np.exp(-(k/(n*.5))**2)
    st/=st.std();sm=sm*(1+.055*st[...,None])
    out=pm*(1-m)+(sm*(1-keep*.35)+pm*keep*.35)*m
    r=a.copy();r[...,:3]=np.where(al>.01,out/np.maximum(al,.01),a[...,:3]).clip(0,255);return r
def brush(pic,way):
    """way: a second render of the hair alone. Red and green hold its direction, alpha is where it is."""
    a=np.array(Image.open(pic).convert('RGBA')).astype(float);H,W=a.shape[:2];w=np.array(Image.open(way).convert('RGBA').resize((W,H),Image.BILINEAR)).astype(float)/255
    m=np.clip((w[...,3]-.25)/.5,0,1);k=w[...,3];g=lambda x:gaussian_filter(x*k,W/170)/np.maximum(gaussian_filter(k,W/170),1e-3);dx,dy=g(w[...,0]-.5),g(w[...,1]-.5)
    return Image.fromarray(comb(a,m,np.arctan2(-dy,dx),n=max(4,round(W/128))).astype('uint8'))
