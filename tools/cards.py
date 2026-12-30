"""Plants, ground and rifle for the walk-around hunt: python tools/cards.py kind seed out.png    kind = tuft fern shrub tree ground rifle"""
import sys,math,numpy as np,bpy
from mathutils import Vector
kind,seed,out=sys.argv[1],int(sys.argv[2]),sys.argv[3];R=np.random.default_rng(seed);bpy.ops.wm.read_factory_settings(use_empty=True);sc=bpy.context.scene
def mesh(V,F,C,m):
    d=bpy.data.meshes.new('m');n=F.shape[1];d.vertices.add(len(V));d.vertices.foreach_set('co',V.astype(np.float32).ravel());d.loops.add(F.size);d.loops.foreach_set('vertex_index',F.astype(np.int32).ravel());d.polygons.add(len(F));d.polygons.foreach_set('loop_start',np.arange(0,F.size,n,dtype=np.int32));d.polygons.foreach_set('loop_total',np.full(len(F),n,np.int32));d.update(calc_edges=True)
    a=d.color_attributes.new('c','FLOAT_COLOR','POINT');a.data.foreach_set('color',np.c_[np.clip(C,0,1),np.ones(len(C))].astype(np.float32).ravel());o=bpy.data.objects.new('m',d);sc.collection.objects.link(o);d.materials.append(m)
    if kind in('rifle','shotgun'):d.shade_smooth()
    return o
def mat(rough=.6,trans=.35,spec=.25):
    m=bpy.data.materials.new('m');m.use_nodes=True;t=m.node_tree;p=t.nodes['Principled BSDF'];a=t.nodes.new('ShaderNodeVertexColor');a.layer_name='c';t.links.new(a.outputs[0],p.inputs['Base Color']);p.inputs['Roughness'].default_value=rough;p.inputs['Specular IOR Level'].default_value=spec
    if trans:q=t.nodes.new('ShaderNodeBsdfTranslucent');t.links.new(a.outputs[0],q.inputs[0]);x=t.nodes.new('ShaderNodeMixShader');x.inputs[0].default_value=trans;t.links.new(p.outputs[0],x.inputs[1]);t.links.new(q.outputs[0],x.inputs[2]);t.links.new(x.outputs[0],t.nodes['Material Output'].inputs[0])
    return m
def blades(P,h,nb,wd,col,sp,m,K=5):
    n=len(P);a=R.random((n,nb))*6.283;le=h[:,None]*(.5+.6*R.random((n,nb)));ln=sp*(.1+R.random((n,nb)))**1.2;dx,dy=np.cos(a),np.sin(a);r0=.05*h[:,None]*R.random((n,nb))**.5*1.6;V=[];C=[];tint=(.65+.7*R.random((n,nb,1)))
    c0=col[None,None]*tint
    for i in range(K):
        s=i/(K-1);x=P[:,0,None]+dx*(r0+le*ln*s**1.8);y=P[:,1,None]+dy*(r0+le*ln*s**1.8);z=P[:,2,None]+le*(s-.42*ln*s*s);w=wd*(1-.92*s**1.5);V+=[np.stack([x+dy*w,y-dx*w,z],-1),np.stack([x-dy*w,y+dx*w,z],-1)];k=.45+.65*s;C+=[c0*k,c0*k]
    V=np.stack(V,2).reshape(-1,3);C=np.stack(C,2).reshape(-1,3);b=np.arange(n*nb)[:,None]*2*K;F=np.concatenate([b+np.array([[2*i,2*i+1,2*i+3,2*i+2]]) for i in range(K-1)]);return mesh(V,F,C,m)
def leaves(P,N,sz,col,m,asp=.5):
    n=len(P);e1=R.normal(size=(n,3));nn=N+R.normal(size=(n,3))*.55;nn/=np.linalg.norm(nn,axis=1)[:,None];e1-=nn*(e1*nn).sum(1)[:,None];e1/=np.linalg.norm(e1,axis=1)[:,None];e2=np.cross(nn,e1);s=(sz*(.6+.8*R.random(n)))[:,None];V=np.stack([P-e1*s,P-e2*s*asp+nn*s*.12,P+e1*s,P+e2*s*asp+nn*s*.12],1).reshape(-1,3);C=np.repeat(col,4,0);return mesh(V,np.arange(4*n).reshape(-1,4),C,m)
def tube(pts,rad,c,m,k=8):
    V=[];n=len(pts)
    for i,p in enumerate(pts):
        d=np.array(pts[min(i+1,n-1)])-np.array(pts[max(i-1,0)]);d=d/np.linalg.norm(d);u=np.cross(d,[.3,.9,.1]);u/=np.linalg.norm(u);w=np.cross(d,u)
        for j in range(k):a=j/k*6.283;V.append(np.array(p)+(u*math.cos(a)+w*math.sin(a))*rad[i]*(1+(0 if kind in('rifle','shotgun') else .15)*R.normal()))
    F=[[i*k+j,i*k+(j+1)%k,(i+1)*k+(j+1)%k,(i+1)*k+j] for i in range(n-1) for j in range(k)];V=np.array(V);return mesh(V,np.array(F),np.array(c)[None]*(np.ones((len(V),1)) if kind in('rifle','shotgun') else (.6+.7*R.random((len(V),1)))),m)
W=H=512;scale=1.6;cz=.7;persp=False;top=False
if kind=='tuft':
    m=mat(.7,.35);n=[5,4,6,3][seed%4];P=np.c_[R.normal(0,.17,n),R.normal(0,.10,n),np.zeros(n)];c=[(.50,.38,.17),(.42,.35,.14),(.46,.33,.13),(.30,.33,.10)][seed%4];blades(P,.62+.4*R.random(n),170,.0036,np.array(c),.75,m);blades(P,.34+.2*R.random(n),110,.004,np.array((.24,.25,.09)),.9,m);scale=1.6;cz=.62;W,H=640,512
elif kind=='fern':
    m=mat(.5,.4);V=0
    for i in range(17):
        a=R.random()*6.283;L=.55+.35*R.random();t=np.linspace(.06,1,46);x=np.cos(a)*L*t;y=np.sin(a)*L*t;z=.75*L*np.sin(t*2.35)*1.05;sd=np.array([-np.sin(a),np.cos(a),0]);w=.17*L*np.sin(np.pi*np.clip(t,.02,1)**.7)+.004
        for s in(-1,1):
            b=np.c_[x,y,z];q=w[:,None]*s;d=np.array([np.cos(a),np.sin(a),0])*.35;VV=np.stack([b,b+(sd*s+d)*q*s*.55+[0,0,-.004],b+(sd*s+d)*np.abs(q)-[0,0,.02],b+(sd*s-d*.2)*np.abs(q)*.5],1).reshape(-1,3);mesh(VV,np.arange(len(VV)).reshape(-1,4),np.repeat(np.array([[.07,.17,.035]])*(.6+.8*R.random((46,1))),4,0),m)
        tube(list(np.c_[x,y,z-.003]),[.005*(1-.8*k) for k in t],(.16,.10,.04),m,4)
    scale=1.8;cz=.42;W,H=640,512
elif kind=='shrub':
    m=mat(.5,.3);K=26;A=[]
    for i in range(K):
        a=R.random()*6.283;r=.55*R.random()**.5;z=.25+1.0*R.random()*(1-r*.7);A.append((np.cos(a)*r*1.15,np.sin(a)*r,z,.17+.15*R.random()))
        tube([(0,0,0),(np.cos(a)*r*.5,np.sin(a)*r*.5,z*.55),(np.cos(a)*r*1.1,np.sin(a)*r,z)],[.018,.012,.005],(.13,.09,.06),m,5)
    for x,y,z,s in A:
        n=1500;d=R.normal(size=(n,3));d/=np.linalg.norm(d,axis=1)[:,None];q=d*(s*(.45+.6*R.random((n,1))**.5));P=q+[x,y,z];sh=np.clip(.35+.55*(P[:,2:3]/1.35)+.25*d[:,2:3],.18,1.1);base=np.array([(.10,.135,.05),(.155,.15,.065)][seed%2]);leaves(P,d,.014 if seed%2 else .019,base*sh*(.6+.8*R.random((n,1))),m,.32)
    scale=2.0;cz=.80;W,H=640,512
elif kind=='tree':
    m=mat(.5,.28);bk=mat(.9,0);HT=9;lean=R.normal(0,.35,2);tr=[(lean[0]*(z/HT)**1.5,lean[1]*(z/HT)**1.5,z) for z in np.linspace(0,HT*.92,12)];tube(tr,[.24*(1-.85*z/11)+.05*(z==0) for z in range(12)],(.16,.145,.125),bk,12)
    for i in range(34):
        f=.28+.70*(i/33);z=HT*f;a=i*2.4+R.random();L=(2.6*(1-f)**.6+.55)*(.75+.5*R.random());b=np.array([lean[0]*f**1.5,lean[1]*f**1.5,z*.96]);e=b+[np.cos(a)*L,np.sin(a)*L,.35*L*R.random()+.1];mid=(b+e)/2+[0,0,.18*L];tube([b,mid,e],[.05*(1.2-f),.03*(1.2-f),.008],(.13,.115,.10),bk,5)
        for j in range(5):
            c=mid+(e-mid)*(j/4)+R.normal(0,.22,3);s=np.array([.95,.95,.26])*(.55+.45*R.random());n=900;d=R.normal(size=(n,3));d/=np.linalg.norm(d,axis=1)[:,None];P=c+d*s*R.random((n,1))**.42;sh=np.clip(.42+.5*d[:,2:3]+.35*(f-.4)+.25*np.linalg.norm((P[:,:2]-b[:2])/3,axis=1)[:,None],.14,1.15);leaves(P,d*.4+[0,0,.8],.050,np.array([.060,.105,.030])*sh*(.6+.9*R.random((n,1))),m,.55)
    scale=10.2;cz=4.85;W=H=1024
elif kind=='ground':
    top=True;m=mat(.85,0,.1);L=3.0;n=2600;P=np.c_[R.random((n,2))*L,np.zeros(n)];
    # the same tufts repeated, so the edges join up
    a=R.random((n,26));l=R.random((n,26));cc=R.random((n,1));V=[];C=[];Fz=[]
    for i in(-1,0,1):
        for j in(-1,0,1):
            x0=P[:,0,None]+i*L;y0=P[:,1,None]+j*L;ln=.05+.12*l;dx,dy=np.cos(a*6.283),np.sin(a*6.283);w=.0022;col=(np.array([.40,.31,.15])*cc+np.array([.17,.19,.065])*(1-cc))[:,None]*(.55+.8*l[...,None]);p0=np.stack([x0+dy*w,y0-dx*w,0*dx+.004],-1);p1=np.stack([x0-dy*w,y0+dx*w,0*dx+.004],-1);p2=np.stack([x0+dx*ln,y0+dy*ln,.02+.05*l],-1);V.append(np.stack([p0,p1,p2],2).reshape(-1,3));C.append(np.stack([col*.6,col*.6,col],2).reshape(-1,3))
    V=np.concatenate(V);mesh(V,np.arange(len(V)).reshape(-1,3),np.concatenate(C),m);g=np.array([[-L,-L,0],[2*L,-L,0],[2*L,2*L,0],[-L,2*L,0]],float);mesh(g,np.array([[0,1,2,3]]),np.tile([[.13,.10,.06]],(4,1)),m);W=H=768
elif kind in('rifle','shotgun'):
    persp=True;WD=mat(.35,0,.5);ST=mat(.32,0,.6);nd=ST.node_tree.nodes['Principled BSDF'];nd.inputs['Metallic'].default_value=.85
    bl=(.035,.037,.042);[tube([(x,.06,.004),(x,.92,.004)],[.0165,.0135],bl,ST,24) for x in((-.0145,.0145) if kind=='shotgun' else (0,))] if kind=='shotgun' else tube([(0,.15,.0),(0,1.02,.0)],[.0125,.0085],bl,ST,24);(tube([(0,-.17,-.004),(0,-.165,-.003),(0,-.13,0),(0,-.08,.003),(0,.075,.003),(0,.085,.003)],[.002,.010,.021,.0305,.0315,.002],(.10,.10,.105),ST,28) if kind=='shotgun' else tube([(0,-.10,.001),(0,.17,.001)],[.019,.018],bl,ST,24))
    def box(P,s,m,c):
        V=[];n=len(P)
        for (x,y,z),(w,h) in zip(P,s):
            for k in range(20):t=k/20*6.283;V.append((x+w*math.copysign(abs(math.cos(t))**.7,math.cos(t)),y,z+h*math.copysign(abs(math.sin(t))**.7,math.sin(t))))
        F=[[i*20+j,i*20+(j+1)%20,(i+1)*20+(j+1)%20,(i+1)*20+j] for i in range(n-1) for j in range(20)];V=np.array(V);g=.75+.5*np.sin(V[:,1]*90+V[:,0]*140+6*np.sin(V[:,1]*11))[:,None]*.3;mesh(V,np.array(F),np.array(c)[None]*g,m)
    box([(0,-.42,-.075),(0,-.36,-.072),(0,-.22,-.05),(0,-.13,-.032),(0,0,-.022),(0,.3,-.018),(0,.5,-.012)],[(.02,.055),(.021,.05),(.018,.028),(.021,.024),(.024,.02),(.023,.018),(.014,.010)],WD,(.13,.052,.021))
    if kind=='shotgun':tube([(0,.15,.018),(0,.91,.018)],[.004,.0035],bl,ST,10);tube([(0,.90,.022),(0,.912,.022)],[.005,.005],(.75,.6,.25),ST,12);tube([(0,-.118,.022),(0,-.115,.024),(0,-.075,.034),(0,-.071,.034)],[.001,.0075,.0055,.001],bl,ST,14)
    else:tube([(0,-.13,.052),(0,.16,.052)],[.0135,.0135],bl,ST,24);tube([(0,-.17,.052),(0,-.10,.052)],[.021,.020],bl,ST,24);tube([(0,.13,.052),(0,.23,.052)],[.0145,.026],bl,ST,24);tube([(0,-.03,.02),(0,-.03,.05)],[.009,.009],bl,ST,10);tube([(0,.09,.02),(0,.09,.05)],[.009,.009],bl,ST,10);tube([(.012,-.09,.004),(.045,-.10,-.012)],[.0045,.0045],bl,ST,16);tube([(.045,-.10,-.012),(.058,-.103,-.019)],[.009,.008],bl,ST,16)
    LN=mat(.05,0,.9)
    for yy,rr in(() if kind=='shotgun' else ((-.166,.019),(.226,.024))):a=np.arange(28)/28*6.283;mesh(np.c_[rr*np.cos(a),np.full(28,yy),.052+rr*np.sin(a)],np.arange(28)[None],np.tile([[.02,.03,.05]],(28,1)),LN)
    W,H=900,700
c=bpy.data.cameras.new('c');o=bpy.data.objects.new('c',c);sc.collection.objects.link(o);sc.camera=o
if persp:o.location=(-.10,-.50,.150);o.rotation_euler=(Vector((-.13,1.2,.02))-o.location).to_track_quat('-Z','Y').to_euler();c.lens=30;c.clip_start=.02
elif top:o.location=(L/2,L/2,5);c.type='ORTHO';c.ortho_scale=L
else:o.location=(0,-30,cz+2.2);o.rotation_euler=(math.radians(90-4.2),0,0);c.type='ORTHO';c.ortho_scale=scale
s=bpy.data.lights.new('s','SUN');s.energy=3.4;s.angle=.05;s.color=(1,.90,.74);so=bpy.data.objects.new('s',s);sc.collection.objects.link(so);so.rotation_euler=(math.radians(18 if top else 46),0,math.radians(-38))
w=bpy.data.worlds.new('w');sc.world=w;w.use_nodes=True;b=w.node_tree.nodes['Background'];b.inputs[0].default_value=(.60,.70,.85,1);b.inputs[1].default_value=.95
sc.render.engine='CYCLES';sc.cycles.samples=14 if kind=='ground' else 64;sc.cycles.use_denoising=True;sc.cycles.max_bounces=2 if kind=='ground' else 6;sc.render.threads_mode='FIXED';sc.render.threads=3 if kind=='ground' else 2;sc.render.resolution_x=W;sc.render.resolution_y=H;sc.render.film_transparent=not top;sc.view_settings.view_transform='AgX';sc.view_settings.look='AgX - Medium High Contrast';sc.render.filepath=out;bpy.ops.render.render(write_still=True)
