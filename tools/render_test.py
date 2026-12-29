# First test of the realistic look, in Blender (pip install bpy): python3 render_test.py skin|meat out.png [hairs]
# Reads f_skin.mesh / f_meat.mesh from the current folder, made by: ./deer . fine
import bpy,sys,time,math,numpy as np
from mathutils import Vector,Matrix
def load(f,name):
    r=open(f,'rb').read();nv,ni=np.frombuffer(r,np.uint32,2);nv=int(nv);ni=int(ni);o=8;ix=np.frombuffer(r,np.uint32,ni,o).astype(np.int32);o+=ni*4;p=np.frombuffer(r,np.int16,nv*3,o).reshape(-1,3)/100.;o+=nv*6+nv*3;c=np.frombuffer(r,np.uint8,nv*4,o).reshape(-1,4)
    m=bpy.data.meshes.new(name);m.from_pydata(p.tolist(),[],ix.reshape(-1,3).tolist());a=m.color_attributes.new('col','FLOAT_COLOR','POINT');q=np.ones((nv,4),np.float32);q[:,:3]=(c[:,:3]/255.)**2.2;a.data.foreach_set('color',q.ravel());i=m.attributes.new('id','INT','POINT');i.data.foreach_set('value',c[:,3].astype(np.int32));m.shade_smooth();ob=bpy.data.objects.new(name,m);bpy.context.scene.collection.objects.link(ob);return ob,p,c
which,out=sys.argv[1:3];bpy.ops.wm.read_factory_settings(use_empty=True);sc=bpy.context.scene
ob,p,c=load('f_'+which+'.mesh','deer')
mat=bpy.data.materials.new('m');n=mat.node_tree;N=n.nodes;L=n.links.new;B=N['Principled BSDF'];col=N.new('ShaderNodeVertexColor');col.layer_name='col'
geo=N.new('ShaderNodeTexCoord')
def noise(sc3,scale,det=6,ro=.6):
    mp=N.new('ShaderNodeMapping');mp.inputs['Scale'].default_value=sc3;L(geo.outputs['Object'],mp.inputs[0]);t=N.new('ShaderNodeTexNoise');t.inputs['Scale'].default_value=scale;t.inputs['Detail'].default_value=det;t.inputs['Roughness'].default_value=ro;L(mp.outputs[0],t.inputs['Vector']);return t.outputs[0]
if which=='meat':
    L(col.outputs[0],B.inputs['Base Color']);B.inputs['Subsurface Weight'].default_value=.35;B.inputs['Subsurface Radius'].default_value=(1.2,.25,.12);B.inputs['Subsurface Scale'].default_value=.9;B.inputs['Coat Weight'].default_value=.55;B.inputs['Coat Roughness'].default_value=.18
    f=noise((1,1,1),1.6,8,.7);r=N.new('ShaderNodeMapRange');L(f,r.inputs[0]);r.inputs[3].default_value=.22;r.inputs[4].default_value=.62;L(r.outputs[0],B.inputs['Roughness'])
    b=N.new('ShaderNodeBump');b.inputs['Strength'].default_value=.55;b.inputs['Distance'].default_value=.35;L(noise((1,.16,1),3.2,8,.72),b.inputs['Height']);L(b.outputs[0],B.inputs['Normal'])
else:L(col.outputs[0],B.inputs['Base Color']);B.inputs['Roughness'].default_value=.8
ob.data.materials.append(mat)
if which=='skin':
    # real strands: one curve per hair, lying back along the body
    rng=np.random.default_rng(3);F=np.array([q.vertices[:] for q in ob.data.polygons]);A=p[F];e1=A[:,1]-A[:,0];e2=A[:,2]-A[:,0];nn=np.cross(e1,e2);ar=np.linalg.norm(nn,axis=1)/2;nn/=(ar*2+1e-9)[:,None];ids=c[F[:,0],3];ok=ids==14;print('hair faces',ok.mean(),np.unique(ids))
    K=int(sys.argv[3]) if len(sys.argv)>3 else 900000;pr=ar*ok;fi=rng.choice(len(F),K,p=pr/pr.sum());u,v=rng.random((2,K));fl=u+v>1;u[fl]=1-u[fl];v[fl]=1-v[fl];P0=A[fi,0]+e1[fi]*u[:,None]+e2[fi]*v[:,None];no=nn[fi];
    vn=np.zeros_like(p);[np.add.at(vn,F[:,k],nn*ar[:,None]) for k in range(3)];vn/=np.linalg.norm(vn,axis=1)[:,None]+1e-9;no=vn[F[fi,0]]*(1-u-v)[:,None]+vn[F[fi,1]]*u[:,None]+vn[F[fi,2]]*v[:,None];no/=np.linalg.norm(no,axis=1)[:,None]
    x,y=P0[:,0],P0[:,1];leg=np.clip((58-y)/14,0,1);head=np.clip((-62-x)/8,0,1);d=np.stack([1-leg,-.45-leg,np.zeros(K)],1);d+=rng.normal(0,.16,(K,3))
    cl=np.sin(P0*1.1).sum(1);d[:,1]+=.12*cl;d-=no*(d*no).sum(1)[:,None];d/=np.linalg.norm(d,axis=1)[:,None]+1e-9
    ln=(2.7-1.7*leg-1.8*head)*rng.uniform(.65,1.15,K);ln=np.maximum(ln,.45);S=4;t=np.linspace(0,1,S+1);pts=np.stack([P0+d*(ln*q)[:,None]+no*(ln*(.36*q-.24*q*q))[:,None] for q in t],1).reshape(-1,3)
    cv=bpy.data.hair_curves.new('fur');cv.add_curves([S+1]*K);cv.attributes['position'].data.foreach_set('vector',pts.astype(np.float32).ravel());ra=cv.attributes.new('radius','FLOAT','POINT');ra.data.foreach_set('value',np.tile(np.array([.032,.03,.024,.015,.003],np.float32),K))
    cc=(c[F[fi,0],:3]/255.)**2.2*rng.normal(1,.17,(K,1)).clip(.5,1.6);tip=np.repeat(cc[:,None],S+1,1)*np.array([.45,.7,.95,1.1,1.2])[None,:,None];a=cv.attributes.new('hc','FLOAT_COLOR','POINT');q=np.ones((K*(S+1),4),np.float32);q[:,:3]=tip.reshape(-1,3);a.data.foreach_set('color',q.ravel())
    hm=bpy.data.materials.new('h');hn=hm.node_tree;h=hn.nodes.new('ShaderNodeBsdfHairPrincipled');h.parametrization='COLOR';at=hn.nodes.new('ShaderNodeAttribute');at.attribute_name='hc';hn.links.new(at.outputs['Color'],h.inputs['Color']);h.inputs['Roughness'].default_value=.38;h.inputs['Radial Roughness'].default_value=.55;hn.links.new(h.outputs[0],hn.nodes['Material Output'].inputs[0]) if 'Material Output' in hn.nodes else None
    ho=bpy.data.objects.new('fur',cv);cv.materials.append(hm);sc.collection.objects.link(ho)
VW={'side':((0,0,1),(0,1,0),(-6,80,0),150),'q':((-.75,-.28,.6),(0,1,0),(4,78,0),150),'back':((.72,-.3,.62),(0,1,0),(-6,80,0),150),'full':((0,0,1),(0,1,0),(-14,81.5,0),221),'fq':((.62,-.12,.78),(0,1,0),(-14,81,0),205),'head':((.25,-.05,1),(0,1,0),(-72,122,0),82)}
f,u,C,w=VW[sys.argv[4]];f=Vector(f).normalized();u=Vector(u);C=Vector(C);r=f.cross(u).normalized();u=r.cross(f)
cam=bpy.data.objects.new('c',bpy.data.cameras.new('c'));cam.data.type='ORTHO';cam.data.ortho_scale=w;cam.data.clip_end=2000;cam.matrix_world=Matrix.Translation(C-f*500)@Matrix((r,u,-f)).transposed().to_4x4();sc.collection.objects.link(cam);sc.camera=cam
def area(d,e,z,colr):
    l=bpy.data.objects.new('l',bpy.data.lights.new('l','AREA'));l.data.energy=e;l.data.size=z;l.data.color=colr;l.location=C+r*d[0]+u*d[1]-f*d[2];l.rotation_euler=(C-l.location).to_track_quat('-Z','Y').to_euler();sc.collection.objects.link(l)
area((-170,230,260),2.6e6,150,(1,.95,.88));area((260,40,220),5e5,260,(.8,.88,1));area((60,220,-240),1.6e6,140,(1,.97,.93))
wd=bpy.data.worlds.new('w');sc.world=wd;wd.color=(.035,.028,.028)
sc.render.engine='CYCLES';sc.cycles.samples=24;sc.cycles.use_denoising=True;sc.cycles.max_bounces=8;sc.render.film_transparent=False;sc.render.resolution_x=960;sc.render.resolution_y=720;sc.view_settings.view_transform='AgX';sc.view_settings.look='AgX - Medium High Contrast';sc.render.filepath=out;t0=time.time();bpy.ops.render.render(write_still=True);print('sec',time.time()-t0)
