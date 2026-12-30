"""Films the game pictures: python film.py out_dir a.film [b.film ...]   (needs pip install bpy). STILL=1 for full-size stills.
.film files come from:  FILM=420 ./deer dir name,name 1      frames:  FILM=300 ./deer dir name 1 12"""
import bpy,sys,os,time,math,numpy as np
from mathutils import Vector,Matrix
T=os.environ.get('TEX') or os.path.dirname(os.path.abspath(__file__))+'/tex/'
STILL=int(os.environ.get('STILL','0'));TH=int(os.environ.get('TH','0'));Q=float(os.environ.get('Q','1'));SP=os.environ.get('SPECIES','deer')
MT={'pig':(.55,.265,.235,1),'sheep':(.31,.125,.12,1),'cattle':(.33,.115,.11,1)}.get(SP,(.29,.13,.13,1));FT={'pig':(.80,.66,.58,1),'sheep':(.80,.68,.56,1),'cattle':(.80,.64,.46,1)}.get(SP,(.66,.47,.44,1))
# coat: length in cm, share of the usual number of hairs, thickness, curl, how much it stands up
COAT={'sheep':(3.4,1.5,1.25,.55,1.5),'goat':(3.2,1,1.05,.08,.35),'cattle':(1.25,1,.95,.03,.28),'pig':(1.9,.022,.8,.03,.35),'tahr':(3.0,1.15,1.1,.07,.32),'chamois':(1.9,1.1,.95,.03,.20)}.get(SP)
def shoot(fn,out):
    bpy.ops.wm.read_factory_settings(use_empty=True);sc=bpy.context.scene;t0=time.time()
    r=open(fn,'rb').read();nv,ni=map(int,np.frombuffer(r,np.int32,2));cam_=np.frombuffer(r,np.float32,10,8);o=48;ix=np.frombuffer(r,np.uint32,ni,o).astype(np.int32);o+=ni*4;pr_=np.frombuffer(r,np.float32,nv*6,o).reshape(-1,6);o+=nv*24;c=np.frombuffer(r,np.uint8,nv*4,o).reshape(-1,4);p=pr_[:,:3].astype(np.float64);rst=pr_[:,3:].astype(np.float64);F=ix.reshape(-1,3)
    f,u,C,w=Vector(cam_[:3]).normalized(),Vector(cam_[3:6]),Vector(cam_[6:9]),float(cam_[9]);ri=f.cross(u).normalized();u=ri.cross(f);f0,u0=f,u
    m=bpy.data.meshes.new('d');m.vertices.add(nv);m.vertices.foreach_set('co',p.astype(np.float32).ravel());m.loops.add(ni);m.loops.foreach_set('vertex_index',ix);m.polygons.add(ni//3);m.polygons.foreach_set('loop_start',np.arange(0,ni,3,dtype=np.int32));m.update(calc_edges=True);m.shade_smooth();ob=bpy.data.objects.new('d',m);sc.collection.objects.link(ob)
    def attr(n_,ty,k,v):m.attributes.new(n_,ty,'POINT').data.foreach_set(k,np.asarray(v,np.float32).ravel())
    lin=(c[:,:3]/255.)**2.2;I=c[:,3];q=np.ones((nv,4),np.float32);q[:,:3]=lin;attr('col','FLOAT_COLOR','color',q);attr('rest','FLOAT_VECTOR','vector',rst)
    meat=(I>=1)&(I<=12);organ=((I>=19)&(I<=25))|(I==27);bone=I==13;hide=(I==14)|(I==26);HASMEAT=meat.any()
    rg=np.full(nv,.75);rg[I==16]=.05;rg[I==18]=.32;rg[I==15]=.42;rg[I==17]=.5;rg[bone]=.42;rg[organ]=.24;rg[I==25]=.30
    if SP=='pig':rg[hide]=.62
    attr('meat','FLOAT','value',meat);attr('wet','FLOAT','value',meat|organ|bone);attr('rgh','FLOAT','value',rg);attr('blood','FLOAT','value',np.where(bone,.55 if HASMEAT else .06,np.where(organ,.30,0)))
    if hide.any():
        q2=q.copy();k=hide|(I==16)*0>0;q2[k,:3]*=1 if SP=='pig' else .85 if COAT else .62;m.attributes['col'].data.foreach_set('color',q2.ravel())
    mat=bpy.data.materials.new('m');n=mat.node_tree;N=n.nodes;L=n.links.new;B=N['Principled BSDF'];col=N.new('ShaderNodeVertexColor');col.layer_name='col';rest=N.new('ShaderNodeAttribute');rest.attribute_name='rest';at2={}
    for k in('meat','wet','rgh','blood'):x=N.new('ShaderNodeAttribute');x.attribute_name=k;at2[k]=x.outputs['Fac']
    def noise(sc3,scale,det=6,ro=.6):
        mp=N.new('ShaderNodeMapping');mp.inputs['Scale'].default_value=sc3;L(rest.outputs['Vector'],mp.inputs[0]);t=N.new('ShaderNodeTexNoise');t.inputs['Scale'].default_value=scale;t.inputs['Detail'].default_value=det;t.inputs['Roughness'].default_value=ro;L(mp.outputs[0],t.inputs['Vector']);return t.outputs[0]
    W_=np.clip(lin[:,1]/np.maximum(lin[:,0],.02),0,1.2);q=np.ones((nv,4),np.float32);q[:,0]=np.clip((W_-.12)/.55,0,1);warm=np.clip((lin[:,1]-lin[:,2])/.10,0,1);q[:,1]=warm*(W_>.6);q[:,2]=np.clip(lin[:,0]/.35,0,1.5);attr('mk','FLOAT_COLOR','color',q);mk=N.new('ShaderNodeVertexColor');mk.layer_name='mk';sp=N.new('ShaderNodeSeparateColor');L(mk.outputs[0],sp.inputs[0])
    # warp the lookup a little so no straight edge or repeat shows
    wn=N.new('ShaderNodeTexNoise');wn.inputs['Scale'].default_value=.07;wn.inputs['Detail'].default_value=3;L(rest.outputs['Vector'],wn.inputs['Vector']);vm=N.new('ShaderNodeVectorMath');vm.operation='MULTIPLY_ADD';vm.inputs[1].default_value=(14,14,14);L(wn.outputs['Color'],vm.inputs[0]);L(rest.outputs['Vector'],vm.inputs[2])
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
    Me=mixc(1.0,Me,MT,'MULTIPLY');Fa=mixc(1.0,Fa,FT,'MULTIPLY')
    bw=N.new('ShaderNodeRGBToBW');L(Fa,bw.inputs[0]);bm=N.new('ShaderNodeRGBToBW');L(Me,bm.inputs[0])
    k=math_('ADD',sp.outputs[0],math_('MULTIPLY',math_('SUBTRACT',bw.outputs[0],.42),1.1));mr=N.new('ShaderNodeMapRange');L(k,mr.inputs[0]);mr.inputs[1].default_value=.24;mr.inputs[2].default_value=1.02
    surf=mixc(mr.outputs[0],Me,Fa);surf=mixc(math_('MULTIPLY',sp.outputs[1],.75),surf,mixc(.55,Fa,(.60,.44,.27,1)))
    # blood, thin and patchy
    bl=noise((1,.35,1),.16,8,.68);br=N.new('ShaderNodeMapRange');L(bl,br.inputs[0]);br.inputs[1].default_value=.60;br.inputs[2].default_value=.68;br.inputs[4].default_value=.75;surf=mixc(br.outputs[0],surf,(.17,.008,.010,1))
    sh=N.new('ShaderNodeMapRange');L(sp.outputs[2],sh.inputs[0]);sh.inputs[1].default_value=0;sh.inputs[2].default_value=.45;sh.inputs[3].default_value=.45;cs=N.new('ShaderNodeCombineColor');[L(sh.outputs[0],cs.inputs[i]) for i in range(3)];surf=mixc(1.0,surf,cs.outputs[0],'MULTIPLY');
    # everything that is not meat keeps its painted colour, broken up a little; meat weight blends the two so the join is soft
    dirt=noise((1,1,1),.35,8,.65);dm=N.new('ShaderNodeMapRange');L(dirt,dm.inputs[0]);dm.inputs[1].default_value=.3;dm.inputs[2].default_value=.7;dm.inputs[3].default_value=.62;dm.inputs[4].default_value=1.12
    dc=N.new('ShaderNodeCombineColor');[L(dm.outputs[0],dc.inputs[i]) for i in range(3)];oth=mixc(1.0,col.outputs[0],dc.outputs[0],'MULTIPLY')
    bs=noise((1,1,1),.22,9,.7);bm2=N.new('ShaderNodeMapRange');L(bs,bm2.inputs[0]);bm2.inputs[1].default_value=.50;bm2.inputs[2].default_value=.70;bm2.inputs[4].default_value=.8;oth=mixc(math_('MULTIPLY',bm2.outputs[0],at2['blood']),oth,(.20,.018,.014,1))
    L(mixc(at2['meat'],oth,surf),B.inputs['Base Color'])

    L(math_('MULTIPLY',at2['wet'],.18),B.inputs['Subsurface Weight']);B.inputs['Subsurface Radius'].default_value=(1.0,.25,.14);B.inputs['Subsurface Scale'].default_value=.5
    B.inputs['Specular IOR Level'].default_value=.55;B.inputs['Coat Weight'].default_value=.0
    r1=noise((1,1,1),.5,10,.75);rr=N.new('ShaderNodeMapRange');L(r1,rr.inputs[0]);rr.inputs[1].default_value=.35;rr.inputs[2].default_value=.65;rr.inputs[3].default_value=.10;rr.inputs[4].default_value=.48;mm=N.new('ShaderNodeMix');L(at2['meat'],mm.inputs[0]);L(math_('ADD',at2['rgh'],math_('MULTIPLY',math_('SUBTRACT',r1,.5),.5)),mm.inputs[2]);L(rr.outputs[0],mm.inputs[3]);L(mm.outputs[0],B.inputs['Roughness'])
    hgt=mixc(mr.outputs[0],bm.outputs[0],bw.outputs[0]);b1=N.new('ShaderNodeBump');L(math_('MULTIPLY',at2['meat'],.42),b1.inputs['Strength']);b1.inputs['Distance'].default_value=.7;L(hgt,b1.inputs['Height'])
    b2=N.new('ShaderNodeBump');L(math_('ADD',math_('MULTIPLY',at2['wet'],.27),.03),b2.inputs['Strength']);b2.inputs['Distance'].default_value=.8;L(noise((1,.3,1),.45,9,.62),b2.inputs['Height']);L(b1.outputs[0],b2.inputs['Normal']);L(b2.outputs[0],B.inputs['Normal'])
    m.materials.append(mat);far=1.6 if w>120 else 1.15;DENS=60 if w>120 else 120
    if hide.any():
        # real strands: one curve per hair, lying back along the body
        rng=np.random.default_rng(3);F=np.array([q.vertices[:] for q in ob.data.polygons]);A=p[F];e1=A[:,1]-A[:,0];e2=A[:,2]-A[:,0];nn=np.cross(e1,e2);ar=np.linalg.norm(nn,axis=1)/2;nn/=(ar*2+1e-9)[:,None];ids=I[F[:,0]];ok=(ids==14)|(ids==26);front=(nn@np.array(f)<.35)
        pr=ar*ok*front;K=int(min(1500000,pr.sum()*DENS*(COAT[1] if COAT else 1)));fi=rng.choice(len(F),K,p=pr/pr.sum());u,v=rng.random((2,K));fl=u+v>1;u[fl]=1-u[fl];v[fl]=1-v[fl];P0=A[fi,0]+e1[fi]*u[:,None]+e2[fi]*v[:,None];no=nn[fi];
        vn=np.zeros_like(p);[np.add.at(vn,F[:,k],nn*ar[:,None]) for k in range(3)];vn/=np.linalg.norm(vn,axis=1)[:,None]+1e-9;no=vn[F[fi,0]]*(1-u-v)[:,None]+vn[F[fi,1]]*u[:,None]+vn[F[fi,2]]*v[:,None];no/=np.linalg.norm(no,axis=1)[:,None]
        R0=rst[F[fi,0]];x,y=R0[:,0],R0[:,1];leg=np.clip((58-y)/14,0,1);head=np.clip((-62-x)/8,0,1);d=np.stack([1-leg,-.45-leg,np.zeros(K)],1);mane=np.clip((-2-x)/24,0,1)*(1-head)*np.clip((y-50)/3,0,1) if SP=='tahr' else 0*x;d[:,0]*=1-.75*mane;d[:,1]-=1.1*mane;d+=rng.normal(0,.21,(K,3))
        cl=np.sin(P0[:,0]*.55+np.sin(P0[:,1]*.4)*2.2)+np.sin(P0[:,1]*.8+P0[:,2]*.6+np.sin(P0[:,0]*.23)*3);d[:,1]+=.10*cl;d-=no*(d*no).sum(1)[:,None];d/=np.linalg.norm(d,axis=1)[:,None]+1e-9
        nk=np.clip((-40-x)/12,0,1)*(1-head)*np.clip((118-y)/12,0,1);ln=(1.55*far-(.85*far)*leg-(1.55*far-.6)*head*1.+3.6*nk*np.clip((112-y)/22+.25,.25,1))*rng.uniform(.6,1.2,K);ln=np.maximum(ln,.32);
        if COAT:wo=(1-leg)*(1-np.clip((-64-x)/6,0,1))*(1-np.clip((abs(R0[:,2])-6.2)/1.4,0,1)*np.clip((y-112)/3,0,1)*np.clip((-57-x)/2.5,0,1)) if SP=='sheep' else 1-.6*leg-.45*head*(1-leg);ln=(COAT[0]*wo+.45+9*mane)*rng.uniform(.6,1.2,K);st=(COAT[4]*wo+.2) if SP=='sheep' else np.full(K,COAT[4]);
        else:st=np.full(K,.30)
        ph=rng.uniform(0,6.28,K);cu=(COAT[3]*(wo if SP=='sheep' else 1)*np.ones(K)) if COAT else np.zeros(K);S=7 if SP=='sheep' else 4;t=np.linspace(0,1,S+1);pts=np.stack([P0+d*(ln*q)[:,None]+no*(ln*(st*q-.66*st*q*q))[:,None]+(np.stack([np.cos(ph+q*9),np.sin(ph+q*9),np.cos(ph*1.7+q*8)],1)*(cu*q)[:,None]) for q in t],1).reshape(-1,3)
        cv=bpy.data.hair_curves.new('fur');cv.add_curves([S+1]*K);cv.attributes['position'].data.foreach_set('vector',pts.astype(np.float32).ravel());ra=cv.attributes.new('radius','FLOAT','POINT');ra.data.foreach_set('value',np.tile((np.interp(t,[0,.25,.5,.75,1],[.026,.026,.022,.014,.003])*(far**1.6)*(COAT[2] if COAT else 1)).astype(np.float32),K))
        cc=(c[F[fi,0],:3]/255.)**2.2*rng.normal(1,(.30+.18*(far-1)*2) if not COAT else .16,(K,1)).clip(.25,2.3)*(np.array([.74,.66,.60]) if not COAT else np.array([1.05,1.0,.95]));uu=rng.random(K);dk=uu<(.13 if not COAT else .05);cc[dk]=cc[dk]*(.30 if not COAT else .55);pal=(uu>.90)&(uu<.975);cc[pal]=cc[pal]*1.5+np.array([.05,.045,.035])*(0 if COAT else 1);
        if SP=='pig':cc=np.tile([.62,.50,.38],(K,1))*rng.normal(1,.15,(K,1)).clip(.5,1.4)
        cc=np.clip(cc,.004,.93);cl2=np.sin(P0[:,0]*.9+np.sin(P0[:,1]*1.3)*2)*np.sin(P0[:,1]*2.1+P0[:,2]);cc*=(1+.05*cl2)[:,None];tip=np.repeat(cc[:,None],S+1,1)*np.interp(t,[0,.25,.5,.75,1],[.35,.55,.85,1.15,1.05] if not COAT else [.68,.78,.92,1.08,1.05])[None,:,None];a=cv.attributes.new('hc','FLOAT_COLOR','POINT');q=np.ones((K*(S+1),4),np.float32);q[:,:3]=tip.reshape(-1,3);a.data.foreach_set('color',q.ravel())
        hm=bpy.data.materials.new('h');hn=hm.node_tree;h=hn.nodes.new('ShaderNodeBsdfHairPrincipled');h.parametrization='COLOR';at=hn.nodes.new('ShaderNodeAttribute');at.attribute_name='hc';hn.links.new(at.outputs['Color'],h.inputs['Color']);h.inputs['Roughness'].default_value=.38;h.inputs['Radial Roughness'].default_value=.55;hn.links.new(h.outputs[0],hn.nodes['Material Output'].inputs[0]) if 'Material Output' in hn.nodes else None
        ho=bpy.data.objects.new('fur',cv);cv.materials.append(hm);sc.collection.objects.link(ho)
    f,u=f0,u0;D=400;cam=bpy.data.objects.new('c',bpy.data.cameras.new('c'));cam.data.type='ORTHO';cam.data.ortho_scale=w;cam.data.clip_end=2000;cam.matrix_world=Matrix.Translation(C-f*D)@Matrix((ri,u,-f)).transposed().to_4x4();sc.collection.objects.link(cam);sc.camera=cam
    def area(d,e,z,colr):
        l=bpy.data.objects.new('l',bpy.data.lights.new('l','AREA'));l.data.energy=e;l.data.size=z;l.data.color=colr;l.location=C+ri*d[0]+u*d[1]-f*d[2];l.rotation_euler=(C-l.location).to_track_quat('-Z','Y').to_euler();sc.collection.objects.link(l)
    area((-120,190,230),1.9e6,38,(1,.96,.90));area((250,120,140),4.5e5,120,(.80,.90,1));area((-40,150,-220),7e5,60,(1,.93,.84));area((0,-140,120),6e4,120,(1,.85,.7))
    if organ.any() and hide.any():area((30,40,330),5e5,60,(1,.96,.92))
    if os.path.basename(fn).startswith('loin'): # a worn timber board
        bpy.ops.mesh.primitive_plane_add(size=300);bd=bpy.context.object;bd.matrix_world=Matrix.Rotation(-math.pi/2,4,'X');wm=bpy.data.materials.new('w');wn2=wm.node_tree;P2=wn2.nodes['Principled BSDF'];g2=wn2.nodes.new('ShaderNodeNewGeometry')
        def wt(sc_,s_,d_,r_):a_=wn2.nodes.new('ShaderNodeMapping');a_.inputs['Scale'].default_value=sc_;wn2.links.new(g2.outputs['Position'],a_.inputs[0]);t_=wn2.nodes.new('ShaderNodeTexNoise');t_.inputs['Scale'].default_value=s_;t_.inputs['Detail'].default_value=d_;t_.inputs['Roughness'].default_value=r_;wn2.links.new(a_.outputs[0],t_.inputs['Vector']);return t_.outputs[0]
        def ramp(i_,a_,b_,c1,c2):r_=wn2.nodes.new('ShaderNodeValToRGB');r_.color_ramp.elements[0].position=a_;r_.color_ramp.elements[1].position=b_;r_.color_ramp.elements[0].color=(*c1,1);r_.color_ramp.elements[1].color=(*c2,1);wn2.links.new(i_,r_.inputs[0]);return r_.outputs[0]
        def mul_(a_,b_):m_=wn2.nodes.new('ShaderNodeMix');m_.data_type='RGBA';m_.blend_type='MULTIPLY';m_.inputs[0].default_value=1;wn2.links.new(a_,m_.inputs[6]);wn2.links.new(b_,m_.inputs[7]);return m_.outputs[2]
        g_=wt((.035,1,.9),1.1,9,.62);fi=wt((.05,1,6),2.2,7,.7);kn=wt((1,1,1),.9,8,.7);cc_=mul_(mul_(ramp(g_,.3,.72,(.10,.047,.019),(.30,.175,.082)),ramp(fi,.3,.62,(.66,.62,.58),(1,1,1))),ramp(kn,.28,.6,(.70,.64,.60),(1,1,1)));wn2.links.new(cc_,P2.inputs['Base Color']);P2.inputs['Roughness'].default_value=.5;bu=wn2.nodes.new('ShaderNodeBump');bu.inputs['Strength'].default_value=.35;bu.inputs['Distance'].default_value=.25;wn2.links.new(fi,bu.inputs['Height']);wn2.links.new(bu.outputs[0],P2.inputs['Normal']);bd.data.materials.append(wm)
    wd=bpy.data.worlds.new('w');sc.world=wd;wd.use_nodes=True;bg=wd.node_tree.nodes['Background'];bg.inputs[0].default_value=(.42,.44,.47,1);bg.inputs[1].default_value=.42
    fur=hide.any();sc.render.engine='CYCLES';sc.cycles.samples=int(((90 if STILL else 40) if fur else (20 if STILL else 12))*Q);sc.cycles.use_denoising=not fur;sc.cycles.max_bounces=6;sc.render.film_transparent=True;sc.render.image_settings.color_mode='RGBA';RX=int(os.environ.get('RX',0)) or (1280 if STILL else 768);sc.render.resolution_x=RX;sc.render.resolution_y=RX*3//4
    if TH:sc.render.threads_mode='FIXED';sc.render.threads=TH
    sc.view_settings.view_transform='AgX';sc.view_settings.look='AgX - Medium High Contrast';sc.view_settings.exposure=.35;sc.render.filepath=out+'.part.png';have=os.path.exists(out)
    if not have:bpy.ops.render.render(write_still=True)
    SLEEK=SP in('deer','goat','cattle','chamois','tahr')
    if (SLEEK or os.environ.get('WAY')) and fur: # short, sleek hair: film which way it lies, then comb the picture that way
        dd=np.stack([d@np.array(ri),d@np.array(u)],1);dd/=np.maximum(np.linalg.norm(dd,axis=1),.25)[:,None];q=np.ones((K*(S+1),4),np.float32);q[:,0:2]=np.repeat(dd*.5+.5,S+1,0);q[:,2]=0;a_=cv.attributes.new('hd','FLOAT_COLOR','POINT');a_.data.foreach_set('color',q.ravel())
        em=hn.nodes.new('ShaderNodeEmission');at_=hn.nodes.new('ShaderNodeAttribute');at_.attribute_name='hd';hn.links.new(at_.outputs['Color'],em.inputs[0]);hn.links.new(em.outputs[0],hn.nodes['Material Output'].inputs[0]);ob.is_holdout=True;sc.cycles.samples=5;sc.cycles.max_bounces=0;sc.render.resolution_percentage=60;sc.view_settings.look='None';sc.view_settings.view_transform='Raw';sc.view_settings.exposure=0;sc.render.filepath=out+'.way.png';bpy.ops.render.render(write_still=True)
        if SLEEK:
         from brush import brush;brush(out if have else out+'.part.png',out+'.way.png').save(out+'.part2.png');os.replace(out+'.part2.png',out+'.part.png')
    if os.path.exists(out+'.part.png'):os.replace(out+'.part.png',out)
    print('filmed',os.path.basename(fn),round(time.time()-t0,1),flush=True)
for fn in sys.argv[2:]:
    o=sys.argv[1]+'/'+os.path.basename(fn)[:-5]+'.png'
    if not os.path.exists(o) or (os.environ.get('COMB') and not os.path.exists(o+'.way.png')):shoot(fn,o)
