"""Run after any change: writes the offline file lists, sw.js and update.json.  python3 tools/build.py [icons]"""
import sys,os,json,hashlib,glob,shutil,re
from PIL import Image
os.chdir(os.path.join(os.path.dirname(os.path.abspath(__file__)),'..'))
if len(sys.argv)>1:
    os.makedirs('icons',exist_ok=True);s=Image.open('img/skin.webp').convert('RGBA');b=s.crop((760,0,1130,370))
    for name,size,pad in [('192',192,.06),('512',512,.06),('mask',512,.17)]:
        i=Image.new('RGBA',(size,size),(74,16,21,255));k=int(size*(1-2*pad));t=b.resize((k,k),Image.LANCZOS);i.alpha_composite(t,(int(size*pad),int(size*pad)));i.convert('RGB').save(f'icons/{name}.png',optimize=True)
# Animals still hidden in data/animal.js (READY) are left out of every download.
os.system('node tools/kinds.mjs')
ready=re.search(r"READY=\[(.*?)\]",open('data/animal.js').read()).group(1)
hidden=tuple(f'img/{a}/' for a in ('sheep','goat','pig','cattle','tahr','chamois') if a not in ready)
core=['./','manifest.webmanifest','css/app.css','pack-deer.json']+sorted(glob.glob('js/*.js')+glob.glob('data/*.js')+glob.glob('icons/*.png')+glob.glob('vendor/*.woff2'))+['img/skin.webp','img/meat.webp','img/haunch.webp']
core.remove('js/view3d.js');core.remove('js/world.js');core.remove('js/room3d.js');core.remove('js/paddock.js');core.remove('js/people.js')
pack=['js/view3d.js','js/world.js','js/room3d.js','js/paddock.js','js/people.js','vendor/three.module.min.js','vendor/OrbitControls.js']+sorted(set([f for f in glob.glob('img/**/*.*',recursive=True) if not f.startswith(hidden or ('-',))])-set(core))
json.dump({'files':pack,'mb':round(sum(os.path.getsize(f) for f in pack)/1e6,1)},open('pack-deer.json','w'))
h=hashlib.sha256()
for f in ['index.html']+core[1:]+pack: h.update(open(f,'rb').read())
src=open('sw.src.js').read();h.update(src.encode())
open('sw.js','w').write(src.replace('__V__',h.hexdigest()[:10]).replace('__FILES__',json.dumps(core)))
# update.json: what the Android app compares and downloads. The build number rises only when a file changes.
v=json.load(open('version.json'));www=['index.html','pack-deer.json']+[f for d in ('css','js','data','img','vendor','icons') for f in glob.glob(d+'/**/*',recursive=True) if os.path.isfile(f) and not f.startswith(hidden or ('-',))]
files={f:hashlib.sha256(open(f,'rb').read()).hexdigest() for f in sorted(www)}
old=json.load(open('update.json')) if os.path.exists('update.json') else {'build':0,'files':{}}
json.dump({**v,'build':old['build']+(files!=old['files']),'files':files},open('update.json','w'),indent=0)
print(len(core),'core files,',len(pack),'pack files',json.load(open('pack-deer.json'))['mb'],'MB')
