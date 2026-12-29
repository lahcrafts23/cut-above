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
    T=__import__('os').path.dirname(__import__('os').path.abspath(__file__))+'/tex/'
    w=np.clip((c[:,1]/255.)**2.2/np.maximum((c[:,0]/255.)**2.2,.02),0,1.2);q=np.ones((len(c),4),np.float32);q[:,0]=np.clip((w-.12)/.55,0,1);warm=np.clip(((c[:,1]/255.)**2.2-(c[:,2]/255.)**2.2)/.10,0,1);q[:,1]=warm*(w>.6);q[:,2]=np.clip((c[:,0]/255.)**2.2/.35,0,1.5)
    a=ob.data.color_attributes.new('mk','FLOAT_COLOR','POINT');a.data.foreach_set('color',q.ravel());mk=N.new('ShaderNodeVertexColor');mk.layer_name='mk';sp=N.new('ShaderNodeSeparateColor');L(mk.outputs[0],sp.inputs[0])
    # warp the lookup a little so no straight edge or repeat shows
    wn=N.new('ShaderNodeTexNoise');wn.inputs['Scale'].default_value=.07;wn.inputs['Detail'].default_value=3;L(geo.outputs['Object'],wn.inputs['Vector']);vm=N.new('ShaderNodeVectorMath');vm.operation='MULTIPLY_ADD';vm.inputs[1].default_value=(14,14,14);L(wn.outputs['Color'],vm.inputs[0]);L(geo.outputs['Object'],vm.inputs[2])
    def tex(f,size,rot=(0,0,0),off=(0,0,0)):
        mp=N.new('ShaderNodeMapping');mp.inputs['Scale'].default_value=(1/size,)*3;mp.inputs['Rotation'].default_value=rot;mp.inputs['Location'].default_value=off;L(vm.outputs[0],mp.inputs[0]);t=N.new('ShaderNodeTexImage');t.image=bpy.data.images.load(T+f+'.jpg',check_existing=True);t.projection='BOX';t.projection_blend=.35;L(mp.outputs[0],t.inputs[0]);return t
    def mixc(fa,A,Bc,mode='MIX'):
        m=N.new('ShaderNodeMix');m.data_type='RGBA';m.blend_type=mode;
        if hasattr(fa,'links'):L(fa,m.inputs[0])
        else:m.inputs[0].default_value=fa
        for i,x in ((6,A),(7,Bc)):
            if hasattr(x,'links'):L(x,m.inputs[i])
            else:m.inputs[i].default_value=x
        return m.outputs[2]
    def math_(op,a,b,cc=None):
        m=N.new('ShaderNodeMath');m.operation=op
        for i,x in enumerate((a,b,cc)):
            if x is None:continue
            if hasattr(x,'links'):L(x,m.inputs[i])
            else:m.inputs[i].default_value=x
        return m.outputs[0]
    F1=tex('fascia',62);F2=tex('fascia',47,(.4,.3,1.9),(.31,.17,.6));M1=tex('meat',44);M2=tex('meat',58,(.2,.5,.9),(.4,.2,.1))
    big=noise((1,1,1),.05,3,.6);pick=N.new('ShaderNodeMapRange');L(big,pick.inputs[0]);pick.inputs[1].default_value=.44;pick.inputs[2].default_value=.56
    Fa=mixc(pick.outputs[0],F1.outputs[0],F2.outputs[0]);Me=mixc(pick.outputs[0],M1.outputs[0],M2.outputs[0])
    Me=mixc(1.0,Me,(.29,.13,.13,1),'MULTIPLY');Fa=mixc(1.0,Fa,(.66,.47,.44,1),'MULTIPLY')
    bw=N.new('ShaderNodeRGBToBW');L(Fa,bw.inputs[0]);bm=N.new('ShaderNodeRGBToBW');L(Me,bm.inputs[0])
    k=math_('ADD',sp.outputs[0],math_('MULTIPLY',math_('SUBTRACT',bw.outputs[0],.42),1.1));mr=N.new('ShaderNodeMapRange');L(k,mr.inputs[0]);mr.inputs[1].default_value=.24;mr.inputs[2].default_value=1.02
    surf=mixc(mr.outputs[0],Me,Fa);surf=mixc(math_('MULTIPLY',sp.outputs[1],.75),surf,mixc(.55,Fa,(.60,.44,.27,1)))
    # blood, thin and patchy
    bl=noise((1,.35,1),.16,8,.68);br=N.new('ShaderNodeMapRange');L(bl,br.inputs[0]);br.inputs[1].default_value=.60;br.inputs[2].default_value=.68;br.inputs[4].default_value=.75;surf=mixc(br.outputs[0],surf,(.17,.008,.010,1))
    sh=N.new('ShaderNodeMapRange');L(sp.outputs[2],sh.inputs[0]);sh.inputs[1].default_value=0;sh.inputs[2].default_value=.45;sh.inputs[3].default_value=.45;cs=N.new('ShaderNodeCombineColor');[L(sh.outputs[0],cs.inputs[i]) for i in range(3)];surf=mixc(1.0,surf,cs.outputs[0],'MULTIPLY');L(surf,B.inputs['Base Color'])
    B.inputs['Subsurface Weight'].default_value=.18;B.inputs['Subsurface Radius'].default_value=(1.0,.25,.14);B.inputs['Subsurface Scale'].default_value=.5
    B.inputs['Specular IOR Level'].default_value=.55;B.inputs['Coat Weight'].default_value=.0
    r1=noise((1,1,1),.5,10,.75);rr=N.new('ShaderNodeMapRange');L(r1,rr.inputs[0]);rr.inputs[1].default_value=.35;rr.inputs[2].default_value=.65;rr.inputs[3].default_value=.10;rr.inputs[4].default_value=.48;L(rr.outputs[0],B.inputs['Roughness'])
    hgt=mixc(mr.outputs[0],bm.outputs[0],bw.outputs[0]);b1=N.new('ShaderNodeBump');b1.inputs['Strength'].default_value=.42;b1.inputs['Distance'].default_value=.7;L(hgt,b1.inputs['Height'])
    b2=N.new('ShaderNodeBump');b2.inputs['Strength'].default_value=.30;b2.inputs['Distance'].default_value=.8;L(noise((1,.3,1),.45,9,.62),b2.inputs['Height']);L(b1.outputs[0],b2.inputs['Normal']);L(b2.outputs[0],B.inputs['Normal'])
else:
    hv=N.new('ShaderNodeHueSaturation');hv.inputs['Value'].default_value=.62;L(col.outputs[0],hv.inputs['Color']);L(hv.outputs[0],B.inputs['Base Color']);idn=N.new('ShaderNodeAttribute');idn.attribute_name='rgh';L(idn.outputs['Fac'],B.inputs['Roughness']);q=np.full(len(c),.75,np.float32);I=c[:,3];q[I==16]=.05;q[I==18]=.32;q[I==15]=.42;q[I==17]=.5;a=ob.data.attributes.new('rgh','FLOAT','POINT');a.data.foreach_set('value',q);bb=N.new('ShaderNodeBump');bb.inputs['Strength'].default_value=.35;bb.inputs['Distance'].default_value=.15;L(noise((1,1,1),3.5,6,.6),bb.inputs['Height']);eb=N.new('ShaderNodeMath');eb.operation='GREATER_THAN';eb.inputs[1].default_value=.1;L(idn.outputs['Fac'],eb.inputs[0]);sm=N.new('ShaderNodeMath');sm.operation='MULTIPLY';sm.inputs[1].default_value=.35;L(eb.outputs[0],sm.inputs[0]);L(sm.outputs[0],bb.inputs['Strength']);L(bb.outputs[0],B.inputs['Normal'])
ob.data.materials.append(mat)
if which=='skin':
    # real strands: one curve per hair, lying back along the body
    rng=np.random.default_rng(3);F=np.array([q.vertices[:] for q in ob.data.polygons]);A=p[F];e1=A[:,1]-A[:,0];e2=A[:,2]-A[:,0];nn=np.cross(e1,e2);ar=np.linalg.norm(nn,axis=1)/2;nn/=(ar*2+1e-9)[:,None];ids=c[F[:,0],3];ok=(ids==14)|(ids==26);print('hair faces',ok.mean(),np.unique(ids))
    K=int(sys.argv[3]) if len(sys.argv)>3 else 900000;pr=ar*ok;fi=rng.choice(len(F),K,p=pr/pr.sum());u,v=rng.random((2,K));fl=u+v>1;u[fl]=1-u[fl];v[fl]=1-v[fl];P0=A[fi,0]+e1[fi]*u[:,None]+e2[fi]*v[:,None];no=nn[fi];
    vn=np.zeros_like(p);[np.add.at(vn,F[:,k],nn*ar[:,None]) for k in range(3)];vn/=np.linalg.norm(vn,axis=1)[:,None]+1e-9;no=vn[F[fi,0]]*(1-u-v)[:,None]+vn[F[fi,1]]*u[:,None]+vn[F[fi,2]]*v[:,None];no/=np.linalg.norm(no,axis=1)[:,None]
    x,y=P0[:,0],P0[:,1];leg=np.clip((58-y)/14,0,1);head=np.clip((-62-x)/8,0,1);d=np.stack([1-leg,-.45-leg,np.zeros(K)],1);d+=rng.normal(0,.21,(K,3))
    cl=np.sin(P0[:,0]*.55+np.sin(P0[:,1]*.4)*2.2)+np.sin(P0[:,1]*.8+P0[:,2]*.6+np.sin(P0[:,0]*.23)*3);d[:,1]+=.10*cl;d-=no*(d*no).sum(1)[:,None];d/=np.linalg.norm(d,axis=1)[:,None]+1e-9
    nk=np.clip((-40-x)/12,0,1)*(1-head)*np.clip((118-y)/12,0,1);far=float(sys.argv[5]) if len(sys.argv)>5 else 1.;ln=(1.55*far-(.85*far)*leg-(1.55*far-.6)*head*1.+2.0*nk)*rng.uniform(.6,1.2,K);ln=np.maximum(ln,.32);S=4;t=np.linspace(0,1,S+1);pts=np.stack([P0+d*(ln*q)[:,None]+no*(ln*(.30*q-.20*q*q))[:,None] for q in t],1).reshape(-1,3)
    cv=bpy.data.hair_curves.new('fur');cv.add_curves([S+1]*K);cv.attributes['position'].data.foreach_set('vector',pts.astype(np.float32).ravel());ra=cv.attributes.new('radius','FLOAT','POINT');ra.data.foreach_set('value',np.tile(np.array([.026,.026,.022,.014,.003],np.float32)*(far**1.6),K))
    cc=(c[F[fi,0],:3]/255.)**2.2*rng.normal(1,.30+.18*(far-1)*2,(K,1)).clip(.25,2.3)*np.array([.74,.66,.60]);uu=rng.random(K);cc[uu<.13]=cc[uu<.13]*.30;pal=(uu>.90)&(uu<.975);cc[pal]=cc[pal]*1.5+np.array([.05,.045,.035]);cl2=np.sin(P0[:,0]*.9+np.sin(P0[:,1]*1.3)*2)*np.sin(P0[:,1]*2.1+P0[:,2]);cc*=(1+.05*cl2)[:,None];tip=np.repeat(cc[:,None],S+1,1)*np.array([.35,.55,.85,1.15,1.05])[None,:,None];a=cv.attributes.new('hc','FLOAT_COLOR','POINT');q=np.ones((K*(S+1),4),np.float32);q[:,:3]=tip.reshape(-1,3);a.data.foreach_set('color',q.ravel())
    hm=bpy.data.materials.new('h');hn=hm.node_tree;h=hn.nodes.new('ShaderNodeBsdfHairPrincipled');h.parametrization='COLOR';at=hn.nodes.new('ShaderNodeAttribute');at.attribute_name='hc';hn.links.new(at.outputs['Color'],h.inputs['Color']);h.inputs['Roughness'].default_value=.38;h.inputs['Radial Roughness'].default_value=.55;hn.links.new(h.outputs[0],hn.nodes['Material Output'].inputs[0]) if 'Material Output' in hn.nodes else None
    ho=bpy.data.objects.new('fur',cv);cv.materials.append(hm);sc.collection.objects.link(ho)
VW={'neck':((.8,-.35,.45),(0,1,0),(-60,106,2),48),'hock':((-.1,-.05,1),(0,1,0),(46,50,8),46),'close':((-.25,-.12,.95),(0,1,0),(30,74,6),74),'side':((0,0,1),(0,1,0),(-6,80,0),150),'q':((-.75,-.28,.6),(0,1,0),(4,78,0),150),'back':((.72,-.3,.62),(0,1,0),(-6,80,0),150),'full':((0,0,1),(0,1,0),(-14,80,0),232),'fq':((.62,-.12,.78),(0,1,0),(-14,79,0),225),'head':((.3,-.06,1),(0,1,0),(-70,126,0),92)}
f,u,C,w=VW[sys.argv[4]];f=Vector(f).normalized();u=Vector(u);C=Vector(C);r=f.cross(u).normalized();u=r.cross(f)
cam=bpy.data.objects.new('c',bpy.data.cameras.new('c'));cam.data.type='PERSP';cam.data.lens=75;cam.data.sensor_width=36;D=w*75/36;cam.data.dof.use_dof=True;cam.data.dof.focus_distance=D-12;cam.data.dof.aperture_fstop=.09 if which!='skin' else .4;cam.data.clip_end=2000;cam.matrix_world=Matrix.Translation(C-f*D)@Matrix((r,u,-f)).transposed().to_4x4();sc.collection.objects.link(cam);sc.camera=cam
def area(d,e,z,colr):
    l=bpy.data.objects.new('l',bpy.data.lights.new('l','AREA'));l.data.energy=e;l.data.size=z;l.data.color=colr;l.location=C+r*d[0]+u*d[1]-f*d[2];l.rotation_euler=(C-l.location).to_track_quat('-Z','Y').to_euler();sc.collection.objects.link(l)
area((-120,190,230),1.9e6,38,(1,.96,.90));area((250,120,140),4.5e5,120,(.80,.90,1));area((-40,150,-220),7e5,60,(1,.93,.84));area((0,-140,120),6e4,120,(1,.85,.7))
wd=bpy.data.worlds.new('w');sc.world=wd;wd.use_nodes=True;wn_=wd.node_tree;bg=wn_.nodes['Background'];tc=wn_.nodes.new('ShaderNodeTexCoord');nz=wn_.nodes.new('ShaderNodeTexNoise');nz.inputs['Scale'].default_value=2.2;nz.inputs['Detail'].default_value=5;wn_.links.new(tc.outputs['Generated'],nz.inputs['Vector']);ra_=wn_.nodes.new('ShaderNodeValToRGB');ra_.color_ramp.elements[0].position=.38;ra_.color_ramp.elements[0].color=(.02,.022,.024,1);ra_.color_ramp.elements[1].position=.66;ra_.color_ramp.elements[1].color=(.42,.44,.46,1);wn_.links.new(nz.outputs[0],ra_.inputs[0]);wn_.links.new(ra_.outputs[0],bg.inputs[0]);bg.inputs[1].default_value=.55
if which:
    wl=bpy.data.materials.new('wall');W=wl.node_tree;P_=W.nodes['Principled BSDF'];n1=W.nodes.new('ShaderNodeTexNoise');n1.inputs['Scale'].default_value=.012;n1.inputs['Detail'].default_value=9;n1.inputs['Roughness'].default_value=.62;co=W.nodes.new('ShaderNodeNewGeometry');W.links.new(co.outputs['Position'],n1.inputs['Vector']);r2=W.nodes.new('ShaderNodeValToRGB');r2.color_ramp.elements[0].position=.32;r2.color_ramp.elements[0].color=(.05,.052,.05,1);r2.color_ramp.elements[1].position=.70;r2.color_ramp.elements[1].color=(.19,.19,.18,1);W.links.new(n1.outputs[0],r2.inputs[0]);W.links.new(r2.outputs[0],P_.inputs['Base Color']);P_.inputs['Roughness'].default_value=.85
    if which=='skin':
        bpy.ops.mesh.primitive_plane_add(size=1400);fl=bpy.context.object;fl.matrix_world=Matrix.Translation(Vector((0,.2,0)))@Matrix.Rotation(-math.pi/2,4,'X');fm=wl.copy();fm.node_tree.nodes['Principled BSDF'].inputs['Roughness'].default_value=.6;[setattr(e,'color',tuple(v*k for v in e.color[:3])+(1,)) for k in (.8,) for nd in fm.node_tree.nodes if nd.type=='VALTORGB' for e in nd.color_ramp.elements];fl.data.materials.append(fm)
    bpy.ops.mesh.primitive_plane_add(size=1600);pl=bpy.context.object;pl.matrix_world=Matrix.Translation(C+f*170)@Matrix((r,u,-f)).transposed().to_4x4()@Matrix.Scale(1,4);pl.data.materials.append(wl)
sc.render.engine='CYCLES';sc.cycles.samples=(110 if which=='skin' else 24);sc.cycles.use_denoising=which!='skin';sc.cycles.max_bounces=8;sc.render.film_transparent=False;sc.render.resolution_x=960;sc.render.resolution_y=720;sc.view_settings.view_transform='AgX';sc.view_settings.look='AgX - Medium High Contrast';sc.render.filepath=out;t0=time.time();bpy.ops.render.render(write_still=True);print('sec',time.time()-t0)
