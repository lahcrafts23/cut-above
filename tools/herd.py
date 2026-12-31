"""The animals on the hunt, male and female: python3 tools/herd.py deer_binary work_dir [animal...]
Points closer than 1.4 cm become one, so a whole mob can be drawn on a phone."""
import sys,os,subprocess,numpy as np
from concurrent.futures import ThreadPoolExecutor as Pool
from meshpack import pack,face
B=os.path.abspath(sys.argv[1]);W=sys.argv[2];R=os.path.join(os.path.dirname(os.path.abspath(__file__)),'..','img/hunt');C=1.4
def one(j):
    a,x=j;d=f'{W}/{a}_{x}';os.makedirs(d,exist_ok=True);subprocess.run([B,'.','herd'],cwd=d,check=True,stdout=subprocess.DEVNULL,env={**os.environ,'SPECIES':a,'SEX':x,'OMP_NUM_THREADS':'2'})
    r=open(d+'/herd.mesh','rb').read();nv,ni=np.frombuffer(r,np.uint32,2);o=8;ix=np.frombuffer(r,np.uint32,ni,o);o+=ni*4;p=np.frombuffer(r,np.int16,nv*3,o).reshape(-1,3)/100.;o+=nv*6;n=np.frombuffer(r,np.int8,nv*3,o).reshape(-1,3)/127.;o+=nv*3;c=np.frombuffer(r,np.uint8,nv*4,o).reshape(-1,4)
    # horn, eye, nose and hoof keep more points than the coat
    step=1.0 if a in('fallow','sika') else C;fine=np.isin(c[:,3],(15,16,17,18,25))|((p[:,0]<-34)&(p[:,1]>84)&(a in('mallard','goose','swan','emu')))|((p[:,0]<-30)&(a in('rabbit','hare','possum')))|((p[:,0]<-62)&(p[:,1]>92)&(a in('pig','cattle')));k=np.round(p/np.where(fine,.8,step)[:,None]).astype(np.int64)+500;k=((k[:,0]*4000+k[:,1])*4000+k[:,2])*2+fine;_,f,t,w=np.unique(k,return_index=True,return_inverse=True,return_counts=True);t=t.ravel();m=len(f)
    avg=lambda v:np.stack([np.bincount(t,v[:,i],m)/w for i in range(v.shape[1])],1);P=avg(p);N=avg(n);N/=np.maximum(np.linalg.norm(N,axis=1),1e-6)[:,None];K=np.concatenate([avg(c[:,:3].astype(float)),c[f,3:4]],1)
    F=t[ix.reshape(-1,3)];F=face(F[(F[:,0]!=F[:,1])&(F[:,1]!=F[:,2])&(F[:,0]!=F[:,2])],P,N)
    # number the points in the order they are used, which packs smaller
    u,i0=np.unique(F.ravel(),return_index=True);od=u[np.argsort(i0)];nw=np.zeros(m,int);nw[od]=np.arange(len(od));F=nw[F];P,N,K=P[od],N[od],K[od]
    open(d+'/h.mesh','wb').write(np.array([len(P),F.size],np.uint32).tobytes()+F.astype(np.uint32).tobytes()+np.round(P*100).astype(np.int16).tobytes()+np.round(N*127).astype(np.int8).tobytes()+K.round().astype(np.uint8).tobytes())
    out=f'{R}/{a}_{x}.bin';pack(d+'/h.mesh',out);return f'{a}_{x} foot {P[:,1].min():.1f} box {P.min(0).round()} {P.max(0).round()} {len(P)} points {len(F)} triangles {os.path.getsize(out)//1000} KB'
with Pool(2) as e:
    for r in e.map(one,[(a,x) for a in (sys.argv[3:] or ('deer','sheep','goat','pig','cattle','tahr','chamois')) for x in 'mf']):print(r,flush=True)
