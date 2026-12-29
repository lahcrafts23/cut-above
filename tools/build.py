"""Run after any change: writes id maps, icons, the offline file lists and sw.js.
   python3 tools/build.py [render_dir]   (render_dir holds the output of tools/deer.c)"""
import sys,os,json,hashlib,glob,shutil,re
import numpy as np
from PIL import Image
os.chdir(os.path.join(os.path.dirname(os.path.abspath(__file__)),'..'))
if len(sys.argv)>1:
    d=sys.argv[1];os.makedirs('img/ids',exist_ok=True);os.makedirs('img/3d',exist_ok=True)
    for n in ['meat','haunch','haunchin','organs','opened']:
        a=np.fromfile(f'{d}/{n}.id',np.uint8).reshape(960,1280)[::2,::2];Image.fromarray((a*8).astype(np.uint8)).save(f'img/ids/{n}.png',optimize=True)
    for n in ['skin','meat','bones','organs']: shutil.copy(f'{d}/{n}.mesh','img/3d/')
    os.makedirs('icons',exist_ok=True);s=Image.open('img/skin.webp').convert('RGBA');b=s.crop((760,0,1130,370))
    for name,size,pad in [('192',192,.06),('512',512,.06),('mask',512,.17)]:
        i=Image.new('RGBA',(size,size),(74,16,21,255));k=int(size*(1-2*pad));t=b.resize((k,k),Image.LANCZOS);i.alpha_composite(t,(int(size*pad),int(size*pad)));i.convert('RGB').save(f'icons/{name}.png',optimize=True)
core=['./','manifest.webmanifest','css/app.css','pack-deer.json']+sorted(glob.glob('js/*.js')+glob.glob('data/*.js')+glob.glob('icons/*.png')+glob.glob('vendor/*.woff2'))+['img/skin.webp','img/meat.webp','img/haunch.webp']
core.remove('js/view3d.js')
pack=['js/view3d.js','vendor/three.module.min.js','vendor/OrbitControls.js']+sorted(set(glob.glob('img/*.webp')+glob.glob('img/ids/*.png')+glob.glob('img/3d/*.mesh'))-set(core))
json.dump({'files':pack,'mb':round(sum(os.path.getsize(f) for f in pack)/1e6,1)},open('pack-deer.json','w'))
h=hashlib.sha256()
for f in ['index.html']+core[1:]+pack: h.update(open(f,'rb').read())
src=open('sw.src.js').read();h.update(src.encode())
open('sw.js','w').write(src.replace('__V__',h.hexdigest()[:10]).replace('__FILES__',json.dumps(core)))
print(len(core),'core files,',len(pack),'pack files',json.load(open('pack-deer.json'))['mb'],'MB')
