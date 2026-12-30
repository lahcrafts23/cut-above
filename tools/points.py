"""Carries every cut line from the deer pictures to the other animals: python3 tools/points.py path/to/deer_binary
Writes data/points.js. The binary comes from tools/deer.c."""
import sys,os,json,subprocess
R=os.path.join(os.path.dirname(os.path.abspath(__file__)),'..');B=os.path.abspath(sys.argv[1])
J=json.loads(subprocess.check_output(['node','--input-type=module','-e',"import('./data/moves.js').then(m=>console.log(JSON.stringify(m.JOBS)))"],cwd=R));out={}
for sp in ['deer','sheep','goat','pig','cattle','tahr','chamois']:
    q=[];ref=[]
    for j,o in J.items():
        for i,m in enumerate(o['moves']):
            v=m.get('img') or m['lift'];v={'b_up':'p_loin1','h_roll':'p_topside'}.get(v,v)
            if v.startswith(('loin1','loin2','loin3')):continue
            for k,p in enumerate(m['pts']):q.append(f'{v} {p[0]} {p[1]}');ref.append((j,i,k))
            if 'zoom' in m:q.append(f"{v} {m['zoom'][0]} {m['zoom'][1]}");ref.append((j,i,'z'))
    r=subprocess.run([B,'.','map'],input='\n'.join(q)+'\n',text=True,capture_output=True,env={**os.environ,'SPECIES':sp}).stdout.split('\n');D={};big=0
    for (j,i,k),l,a in zip(ref,r,q):
        x,y=[round(float(t),3) for t in l.split()];m=J[j]['moves'][i];e=D.setdefault(j,{}).setdefault(i,{});ax,ay=map(float,a.split()[1:]);big=max(big,abs(x-ax),abs(y-ay))
        if k=='z':e['zoom']=[x,y,m['zoom'][2]]
        else:e.setdefault('pts',[]).append([x,y])
    out[sp]=D;print(sp,len(q),'points, furthest move',round(big,3))
open(R+'/data/points.js','w').write('// Written by tools/points.py: cut lines carried from the deer to each animal.\nexport const PTS='+json.dumps(out,separators=(',',':'))+';\n')
