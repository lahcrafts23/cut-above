"""3D pieces and camera angles for js/find.js: python3 tools/parts.py dir [animal]   (dir holds the output of `deer . mesh`, the output of `deer . parts` and `deer . views > views.txt`)"""
import sys,json,re,os,subprocess,numpy as np
from meshpack import pack,read,thin,heads,raw
d=sys.argv[1];AN=sys.argv[2] if len(sys.argv)>2 else 'deer';R=os.path.join(os.path.dirname(os.path.abspath(__file__)),'..');I=[];P=[];N=[];C=[];b=0
def load(f):
    r=open(f,'rb').read();nv,ni=np.frombuffer(r,np.uint32,2);o=8;ix=np.frombuffer(r,np.uint32,ni,o);o+=ni*4;p=np.frombuffer(r,np.uint8,nv*6,o);o+=nv*6;n=np.frombuffer(r,np.uint8,nv*3,o);o+=nv*3;return nv,ix,p,n,np.frombuffer(r,np.uint8,nv*4,o).reshape(-1,4).copy()
# id + 40 = the same piece on the near side only
for i in [*range(1,14),28,29,30,31]+[40+x for x in (2,3,6,8,9,10,11,29,30)]:
    nv,ix,p,n,c=load(f'{d}/n{i-40:02d}.mesh' if i>40 else f'{d}/q{i:02d}.mesh');c[:,3]=i;I.append(ix+b);P.append(p);N.append(n);C.append(c);b+=nv
ix=np.concatenate(I).astype(np.uint32);D=R+'/img/'+('' if AN=='deer' else AN+'/')+'3d';os.makedirs(D,exist_ok=True)
open(f'{d}/parts.mesh','wb').write(np.array([b,len(ix)],np.uint32).tobytes()+ix.tobytes()+b''.join(x.tobytes() for x in P+N+C))
for n in ['parts','open','lay','skin','meat','bones','organs']:
    f=f'{d}/{n}.mesh'
    if AN in('pig','cattle') and n in('open','lay','skin'):m=read(f);f=f'{d}/{n}.t';raw(thin(m,*heads(m[1],AN,1.1 if n=='skin' else 1.45,.6,m[3])),f)
    pack(f,f'{D}/{n}.bin')
print(AN,round(sum(os.path.getsize(f'{D}/{n}.bin') for n in ['parts','open','lay','skin','meat','bones','organs'])/1e6,2),'MB')
if AN!='deer':sys.exit()
NOBONE= int(eval(re.search(r'\bNOBONE=([\w<]+)',open(R+'/tools/deer.c').read()).group(1)))
used=set(re.findall(r"(?:img|lift):'(\w+)'",open(R+'/data/moves.js').read()));used|={'meat','skin'};alias={'p_loin1':'b_up','p_topside2':'h_roll'};out={}
for l in open(d+'/views.txt'):
    v=json.loads(l);n=v.pop('n');bench=v['limb']&12
    parts=[i for i in range(1,13) if v['meat'] and not v['off']>>i&1]
    bones=[] if not v['meat'] or v['limb']&NOBONE else [29] if v['limb']&8 else [30] if v['limb']&4 else [13]+([] if v['limb']&2 else [29])+([28,31] if 1 in parts else [])+([30] if 2 in parts else [])
    ids=[i+40 if v['near'] and i in (2,3,6,8,9,10,11,29,30) else i for i in parts+bones]
    e={'d':v['d'],'u':v['u'],'c':v['c'],'w':v['w'],'ids':ids,'skin':'open' if v['open'] else v['skin'] and 1 or 0,'org':v['org'],'sx':v['sx'],'near':v['near']}
    for k in (n,alias.get(n)):
        if k in used:out[k]=e
open(R+'/data/views.js','w').write('// Written by tools/parts.py. For every picture: the way you look (d), which way is up (u), the middle (c) and width (w) in cm, and which pieces are still there.\nexport const VIEWS={\n'+',\n'.join(f'{k}:{json.dumps(v,separators=(",",":"))}' for k,v in out.items())+'};\n')
print(b,len(ix)//3,'views',len(out),'no view:',used-set(out))
