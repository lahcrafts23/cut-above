"""The butcher shop you walk around: python tools/room.py work_dir name [preview.png]   (needs pip install bpy)
Builds one piece (shell0..2, or any fitting), bakes the light that falls on it and writes work_dir/name.json + name.png (light).
Units are metres. x = left/right (-4.5..4.5), y = depth (0 front wall .. -7 back wall in the app: z = -y), z = up."""
import bpy,sys,os,math,json,random,numpy as np
from mathutils import Vector,Matrix
OUT,NAME=sys.argv[1:3];PRE=sys.argv[3] if len(sys.argv)>3 else None;random.seed(4)
X0,X1,Y0,Y1,H=-4.0,4.0,0.0,6.0,2.9
bpy.ops.wm.read_factory_settings(use_empty=True);sc=bpy.context.scene
# colour, roughness, metal, only for the light that bounces; the app draws the real surface
MATS=dict(tin=((.50,.52,.53),.45,.6),conc=((.42,.40,.37),.85,0),plank=((.42,.29,.17),.8,0),board=((.76,.72,.63),.6,0),tile=((.86,.87,.86),.2,0),quarry=((.36,.15,.10),.5,0),steel=((.62,.63,.64),.3,1),maple=((.62,.42,.24),.55,0),dark=((.05,.05,.055),.6,0),white=((.84,.85,.85),.4,0),blue=((.10,.24,.42),.5,0),rope=((.55,.42,.25),.9,0),red=((.45,.05,.05),.5,0),wood=((.24,.13,.07),.5,0),stud=((.50,.36,.21),.85,0),lamp=((1,.95,.85),.5,0),glass=((.8,.9,.9),.05,0),sky=((.62,.76,.92),1,0),ply=((.55,.42,.27),.75,0),chalk=((.05,.07,.06),.9,0),brass=((.55,.38,.14),.35,1),ice=((.85,.90,.95),.25,0),grass=((.20,.26,.10),1,0),sealed=((.50,.51,.50),.4,0))
M={}
def mat(n):
    if n in M:return M[n]
    c,r,m=MATS[n];a=bpy.data.materials.new(n);a.use_nodes=True;p=a.node_tree.nodes['Principled BSDF'];p.inputs['Base Color'].default_value=(*c,1);p.inputs['Roughness'].default_value=r;p.inputs['Metallic'].default_value=m*.4
    if n in('lamp','sky'):p.inputs['Emission Color'].default_value=(*c,1);p.inputs['Emission Strength'].default_value=6 if n=='lamp' else 2.4
    M[n]=a;return a
G=None # objects of the piece being built
def add(o,m):o.data.materials.clear();o.data.materials.append(mat(m));G.append(o);return o
def box(m,x,y,z,w,d,h,b=.006,r=None,at=None):
    """centre x,y, bottom z"""
    bpy.ops.mesh.primitive_cube_add(size=1);o=bpy.context.object;o.scale=(w,d,h);bpy.ops.object.transform_apply(location=False,rotation=False,scale=True)
    if b:
        q=o.modifiers.new('b','BEVEL');q.width=min(b,w*.3,d*.3,h*.3);q.segments=2;bpy.ops.object.modifier_apply(modifier='b')
    if r:o.rotation_euler=r
    o.location=(x,y,z+h/2);bpy.ops.object.transform_apply(location=True,rotation=True,scale=False);return add(o,m)
def rod(m,a,b,r,n=12):
    a,b=Vector(a),Vector(b);bpy.ops.mesh.primitive_cylinder_add(radius=r,depth=(b-a).length,vertices=n);o=bpy.context.object;o.rotation_euler=(b-a).to_track_quat('Z','Y').to_euler();o.location=(a+b)/2;bpy.ops.object.transform_apply(location=True,rotation=True,scale=False);bpy.ops.object.shade_smooth_by_angle(angle=.7);return add(o,m)
def ring(m,p,R,r,ax=(0,0,0),arc=None):
    bpy.ops.mesh.primitive_torus_add(major_radius=R,minor_radius=r,major_segments=22,minor_segments=8);o=bpy.context.object;o.rotation_euler=ax;o.location=p;bpy.ops.object.transform_apply(location=True,rotation=True,scale=False);bpy.ops.object.shade_smooth();return add(o,m)
def tube(m,P,r,n=8):
    for a,b in zip(P,P[1:]):rod(m,a,b,r,n)
def corr(m,ax,at,lo,hi,z0,z1,face,hole=None,pitch=.076,amp=.009):
    """corrugated iron along x or y. hole=(lo,hi,z0,z1)"""
    for a0,a1,q0,q1 in ([(lo,hi,z0,z1)] if not hole else [(lo,hole[0],z0,z1),(hole[1],hi,z0,z1),(hole[0],hole[1],hole[3],z1),(hole[0],hole[1],z0,hole[2])]):
        if a1-a0<.01 or q1-q0<.01:continue
        n=max(2,int((a1-a0)/pitch*6));V=[];F=[]
        for i in range(n+1):
            t=a0+(a1-a0)*i/n;d=amp*math.sin(t/pitch*2*math.pi)*face
            for z in(q0,q1):V.append((t,at+d,z) if ax=='x' else (at+d,t,z))
        for i in range(n):F.append((i*2,i*2+2,i*2+3,i*2+1) if (ax=='x')==(face>0) else (i*2,i*2+1,i*2+3,i*2+2))
        me=bpy.data.meshes.new('c');me.from_pydata(V,[],F);me.shade_smooth();o=bpy.data.objects.new('c',me);sc.collection.objects.link(o);add(o,m)
def wall(m,ax,at,lo,hi,z0,z1,face,hole=None):
    for a0,a1,q0,q1 in ([(lo,hi,z0,z1)] if not hole else [(lo,hole[0],z0,z1),(hole[1],hi,z0,z1),(hole[0],hole[1],hole[3],z1),(hole[0],hole[1],z0,hole[2])]):
        if a1-a0<.01 or q1-q0<.01:continue
        V=[(a0,at,q0),(a1,at,q0),(a1,at,q1),(a0,at,q1)] if ax=='x' else [(at,a0,q0),(at,a1,q0),(at,a1,q1),(at,a0,q1)]
        me=bpy.data.meshes.new('w');me.from_pydata(V,[],[(0,1,2,3) if (ax=='x')==(face<0) else (3,2,1,0)]);o=bpy.data.objects.new('w',me);sc.collection.objects.link(o);add(o,m)
def flat(m,x0,x1,y0,y1,z,up=1):
    me=bpy.data.meshes.new('f');me.from_pydata([(x0,y0,z),(x1,y0,z),(x1,y1,z),(x0,y1,z)],[],[(0,1,2,3) if up>0 else (3,2,1,0)]);o=bpy.data.objects.new('f',me);sc.collection.objects.link(o);return add(o,m)
DOOR=(-2.9,-1.7,0,2.15);WIN=(.5,2.7,1.0,2.15) # in the front wall (y=0)
CH=(1.55,4.0,3.7,6.0) # the corner that becomes the walk-in chiller
def shell(k):
    w={0:'tin',1:'board',2:'tile'}[k];f={0:'conc',1:'sealed',2:'quarry'}[k];flat(f,X0,X1,Y0,Y1,0)
    if k==0:
        corr(w,'x',Y0,X0,X1,0,H,1,DOOR);corr(w,'x',Y1,X0,X1,0,H,-1);corr(w,'y',X0,Y0,Y1,0,H,1);corr(w,'y',X1,Y0,Y1,0,H,-1)
        for x in np.arange(X0+.05,X1,.98):
            if not DOOR[0]-.02<x<DOOR[1]+.02:box('stud',x,.05,0,.05,.09,H,.003)
            box('stud',x,Y1-.05,0,.05,.09,H,.003)
        for y in np.arange(.9,Y1-.3,1.02):box('stud',X0+.05,y,0,.09,.05,H,.003);box('stud',X1-.05,y,0,.09,.05,H,.003)
        for z in(1.32,):box('stud',0,Y1-.045,z,X1-X0,.075,.05,.003);box('stud',X0+.045,3,z,.075,Y1,.05,.003);box('stud',X1-.045,3,z,.075,Y1,.05,.003)
        # roof: tin on beams
        n=int((Y1-Y0)/.076*4);V=[(x,Y0+(Y1-Y0)*i/n,H+.10+.009*math.sin(i/4*2*math.pi)) for i in range(n+1) for x in(X0,X1)];me=bpy.data.meshes.new('r');me.from_pydata(V,[],[(i*2,i*2+2,i*2+3,i*2+1) for i in range(n)]);me.shade_smooth();o=bpy.data.objects.new('r',me);sc.collection.objects.link(o);add(o,'tin')
        for x in(-3,-1,1,3):box('stud',x,3,H-.10,.07,Y1,.19,.004)
        rod('dark',(0,2.9,H-.1),(0,2.9,2.35),.004,6);rod('dark',(0,2.9,2.35),(0,2.9,2.27),.022);bpy.ops.mesh.primitive_uv_sphere_add(radius=.042,segments=16,ring_count=10,location=(0,2.9,2.23));bpy.ops.object.shade_smooth();add(bpy.context.object,'lamp')
        box('ply',.6+.5,.075,1.15,.9,.02,.62,.002)
    else:
        top=1.5 if k==1 else H;h2='board'
        wall(w,'x',Y0,X0,X1,0,H,1,None) if 0 else None
        for ax,at,lo,hi,fc in(('x',Y1,X0,X1,-1),('y',X0,Y0,Y1,1),('y',X1,Y0,Y1,-1)):wall(w,ax,at,lo,hi,0,H,fc)
        for lo,hi,hole in((X0,-.6,DOOR),(-.6,X1,WIN)):wall(w,'x',Y0,lo,hi,0,H,1,hole)
        flat('white',X0,X1,Y0,Y1,H,-1);sk='wood' if k==1 else 'quarry'
        for a in((0,Y1-.012,X1-X0,.024),(X0+.012,3,.024,Y1),(X1-.012,3,.024,Y1),((X0+DOOR[0])/2,.012,DOOR[0]-X0,.024),((X1+DOOR[1])/2,.012,X1-DOOR[1],.024)):box(sk,a[0],a[1],0,a[2],a[3],.11,.004)
        if k==1:
            for x in(-2.2,2.2):
                rod('dark',(x,2.9,H),(x,2.9,2.45),.005,6);bpy.ops.mesh.primitive_cone_add(radius1=.17,radius2=.03,depth=.15,location=(x,2.9,2.42),vertices=28,end_fill_type='NOTHING');bpy.ops.object.shade_smooth();add(bpy.context.object,'dark');bpy.ops.mesh.primitive_uv_sphere_add(radius=.05,segments=16,ring_count=10,location=(x,2.9,2.37));bpy.ops.object.shade_smooth();add(bpy.context.object,'lamp')
        else:
            for x in(-2.4,0,2.4):box('white',x,3,H-.035,.36,3.2,.035,.004);box('lamp',x,3,H-.045,.28,3.1,.012,.002)
        # window
        wx=(WIN[0]+WIN[1])/2;ww=WIN[1]-WIN[0];wh=WIN[3]-WIN[2]
        for a in((wx,-.03,WIN[2]-.05,ww+.12,.13,.05),(wx,-.03,WIN[3],ww+.12,.11,.06),(WIN[0]-.03,-.03,WIN[2]-.02,.06,.11,wh+.04),(WIN[1]+.03,-.03,WIN[2]-.02,.06,.11,wh+.04),(wx,-.04,WIN[2],.035,.05,wh)):box('white' if k==2 else 'wood',*a,.005)
        flat('grass',-14,14,-16,-.2,-.05);flat('sky',0,.001,0,.001,-1)
    fr='stud' if k==0 else 'wood' if k==1 else 'white';dx=(DOOR[0]+DOOR[1])/2;dw=DOOR[1]-DOOR[0]
    for a in((DOOR[0]-.04,.0,0,.08,.13,2.2),(DOOR[1]+.04,.0,0,.08,.13,2.2),(dx,.0,2.15,dw+.16,.13,.08)):box(fr,*a,.005)
    if k==0:flat('grass',-14,14,-16,-.05,-.05)
    # the door, standing open against the wall outside
    box('ply' if k==0 else 'wood' if k==1 else 'white',DOOR[0]-.02,-.62,.02,.045,1.12,2.08,.004)
    box('conc',dx,-.45,-.045,1.7,.8,.05,.01)
def leg4(m,x,y,w,d,h,t=.05):
    for a in(-1,1):
        for b in(-1,1):box(m,x+a*(w/2-t),y+b*(d/2-t),0,t,t,h,.004)
BX,BY=-2.6,4.95 # bench, back left
RX,RY=-.35,4.2 # hanging place, back middle
CX,CY=1.75,2.0 # counter, front right, customers on the window side
P={}
def bench0():
    for x in(BX-.62,BX+.62):
        for s in(-1,1):box('stud',x,BY+s*.19,0,.045,.07,.80,.003,(s*.30,0,0))
        box('stud',x,BY,.74,.07,.62,.07,.003)
    for i in range(4):box('plank',BX+random.uniform(-.03,.03),BY-.255+i*.17,.81,1.85+random.uniform(-.06,.06),.163,.036,.004)
    box('white',BX+.15,BY-.02,.846,.62,.40,.018,.006)
def bench1():
    leg4('wood',BX,BY,1.7,.72,.62,.11);box('wood',BX,BY,.16,1.5,.56,.04);box('maple',BX,BY,.62,1.85,.80,.27,.012);rod('steel',(BX-.95,BY-.3,.72),(BX-.95,BY+.3,.72),.012);box('steel',BX+.8,BY+.36,.95,.04,.02,.0,.0) if 0 else None
def bench2():
    for a in(-1,0,1):
        for b in(-1,1):rod('steel',(BX+a*1.02,BY+b*.34,0),(BX+a*1.02,BY+b*.34,.86),.019)
    box('steel',BX,BY,.20,2.1,.70,.03,.004);box('steel',BX,BY,.86,2.25,.80,.045,.006);box('steel',BX,BY+.39,.90,2.25,.022,.24,.004);box('white',BX-.1,BY-.04,.905,1.1,.52,.028,.006)
    box('steel',BX,BY+.86,1.55,1.6,.24,.02,.003) if 0 else None
    for x in(-.8,-.5,-.2):rod('white',(BX+x,BY+.05,.23),(BX+x,BY+.05,.52),.11,24)
def rail0():
    box('stud',RX,RY,H-.09,2.4,.12,.14,.004);z=2.20
    for s in(-1,1):tube('rope',[(RX+s*.20,RY,H+.02),(RX+s*.26,RY,z+.02)],.010);ring('rope',(RX+s*.20,RY,H-.02),.085,.011,(0,math.pi/2,0))
    rod('wood',(RX-.42,RY,z),(RX+.42,RY,z),.020)
def rail1():
    box('steel',RX,RY,H-.05,2.6,.08,.10,.004);box('dark',RX,RY,H-.27,.17,.13,.20,.02)
    for i in range(16):ring('steel',(RX,RY,2.60-i*.021),.013,.0032,(math.pi/2,0,(i%2)*math.pi/2))
    ring('steel',(RX,RY,2.25),.03,.007,(math.pi/2,0,0));rod('steel',(RX-.40,RY,2.20),(RX+.40,RY,2.20),.013)
    tube('steel',[(RX+.07,RY,2.62),(RX+.075,RY,1.0)],.004,6)
    for s in(-1,1):tube('steel',[(RX+s*.40,RY,2.20),(RX+s*.42,RY,2.12),(RX+s*.37,RY,2.09)],.008)
def rail2():
    for y in(RY,):
        rod('steel',(-3.9,y,2.52),(3.9 if 0 else 1.5,y,2.52),.024,16)
        for x in(-3.2,-1.6,0,1.3):rod('steel',(x,y+.10,H),(x,y+.10,2.52),.012);rod('steel',(x,y+.10,2.52),(x,y,2.52),.012)
    for x in(RX,RX-1.35):
        bpy.ops.mesh.primitive_cylinder_add(radius=.055,depth=.022,vertices=24,location=(x,RY,2.59),rotation=(math.pi/2,0,0));bpy.ops.object.transform_apply(rotation=True);bpy.ops.object.shade_smooth_by_angle(angle=.7);add(bpy.context.object,'steel')
        tube('steel',[(x,RY-.03,2.59),(x,RY-.045,2.44),(x,RY,2.36),(x,RY,2.20)],.009);rod('steel',(x-.40,RY,2.20),(x+.40,RY,2.20),.013)
def cold0(): # a chilly bin on the floor
    x,y=2.85,5.2;box('blue',x,y,.02,.78,.44,.36,.035);box('white',x,y,.375,.82,.48,.075,.03);tube('white',[(x-.40,y,.30),(x-.45,y-.08,.36),(x-.45,y+.08,.36),(x-.40,y,.30)],.010)
def cold1(): # an old fridge
    x,y=3.45,5.35;box('white',x,y,.05,.74,.70,1.72,.03);box('dark',x,y-.352,1.22,.735,.006,.010,.001);box('steel',x-.29,y-.375,1.30,.025,.03,.28,.006);box('steel',x-.29,y-.375,.72,.025,.03,.40,.006);box('dark',x,y+.02,0,.66,.6,.06)
def cold2(racks=0): # a walk-in chiller you can step into through a strip curtain
    a,b,c,d=CH;t=.09;h=2.45;D0,D1=2.05,3.05
    for bx in(((a+t/2),(c+d)/2,t,d-c),((a+D0)/2,c+t/2,D0-a,t),((D1+b)/2,c+t/2,b-D1,t)):box('white',bx[0],bx[1],0,bx[2],bx[3],h,.004)
    box('white',(D0+D1)/2,c+t/2,2.1,D1-D0,t,h-2.1,.004);box('white',(a+b)/2,(c+d)/2,h,b-a+.02,d-c+.02,.09,.006)
    wall('white','x',d-.012,a+t,b-.01,0,h,-1);wall('white','y',b-.012,c+t,d,0,h,-1);flat('sealed',a+t,b,c,d,.012)
    for s in((D0-.03,.06),(D1+.03,.06)):box('steel',s[0],c-.008,0,s[1],.02,2.16,.003)
    box('steel',(D0+D1)/2,c-.008,2.10,D1-D0+.12,.02,.06,.003)
    box('white',D1+.02+.47,c-.10,.03,.98,.08,2.10,.01);box('steel',D1+.90,c-.155,1.0,.03,.05,.24,.008) # door folded open
    box('steel',3.2,5.72,2.02,1.1,.36,.36,.015)
    for i in(-1,1):ring('dark',(3.2+i*.26,5.535,2.20),.145,.010,(math.pi/2,0,0));[rod('dark',(3.2+i*.26,5.535,2.20),(3.2+i*.26+.14*math.cos(q),5.535,2.20+.14*math.sin(q)),.0035,5) for q in np.arange(0,6.28,.7)]
    box('lamp',2.4,4.95,h-.03,.12,.7,.03,.004);rod('steel',(1.75,4.55,2.28),(3.95,4.55,2.28),.022,14)
    for x in(2.15,2.95,3.6):tube('steel',[(x,4.55,2.30),(x,4.52,2.18),(x,4.55,2.12)],.008)
    if racks:
        for x in(1.78,3.88):
            for y in(5.05,5.9):rod('steel',(x,y,0),(x,y,1.75),.014)
        for z in(.35,.80,1.25,1.70):
            for y in np.arange(5.08,5.92,.07):rod('steel',(1.78,y,z),(3.88,y,z),.004,6)
            for y in(5.05,5.9):rod('steel',(1.78,y,z),(3.88,y,z),.009,8)
    else:
        for z in(.45,1.1):box('steel',2.8,5.75,z,2.0,.42,.025,.004)
        for x in(1.85,3.75):rod('steel',(x,5.56,0),(x,5.56,1.12),.014)
def count0(): # a folding table
    box('white',CX,CY,.72,1.75,.72,.045,.012)
    for s in(-1,1):tube('steel',[(CX+s*.70,CY-.28,.72),(CX+s*.72,CY-.30,.02),(CX+s*.72,CY+.30,.02),(CX+s*.70,CY+.28,.72)],.013)
    till(CX+.68,CY,.765,0)
def till(x,y,z,k):
    if k==0:box('red',x,y,z,.26,.19,.085,.008);box('brass',x,y+.098,z+.04,.03,.006,.03,.001);tube('steel',[(x-.05,y,z+.085),(x-.05,y,z+.12),(x+.05,y,z+.12),(x+.05,y,z+.085)],.004)
    else:box('dark',x,y,z,.34,.36,.10,.012);box('dark',x,y+.02,z+.10,.10,.08,.12,.006);box('dark',x,y+.03,z+.17,.34,.03,.24,.01,(.30,0,0));box('sky',x,y+.052,z+.185,.30,.004,.20,.0,(.30,0,0))
def count1():
    box('wood',CX,CY,.0,2.5,.66,.88,.008);
    for i in range(6):box('wood',CX-1.02+i*.41,CY-.34,.12,.35,.022,.64,.006)
    box('maple',CX,CY,.88,2.66,.80,.045,.010);till(CX+1.02,CY,.925,0)
def count2(): # glass display fridge
    w=3.0;box('white',CX,CY,.10,w,.86,.62,.01);box('dark',CX,CY,0,w-.1,.76,.10,.004);box('steel',CX,CY-.435,.60,w,.02,.05,.003);box('steel',CX,CY-.02,.72,w-.06,.74,.02,.003)
    for s in(-1,1):box('steel',CX+s*(w/2-.012),CY,.72,.024,.84,.52,.004)
    box('steel',CX,CY+.16,1.24,w,.50,.035,.005);box('lamp',CX,CY-.06,1.222,w-.1,.03,.016,.002)
    till(CX+1.2,CY+.18,1.275,1)
    for i in(0,1):box('steel',CX-.75+i*1.5,CY+.425,.16,1.35,.012,.52,.003)
def desk(): # where you order things
    x,y=-3.62,2.5;box('ply',x,y,.72,.62,1.0,.03,.003)
    for a in(-1,1):box('stud',x,y+a*.42,0,.56,.05,.72,.004)
    box('dark',x+.02,y-.1,.75,.24,.33,.025,.004);box('white',x+.02,y-.1,.773,.22,.31,.012,.001);rod('brass',(x+.17,y+.05,.758),(x+.17,y+.20,.758),.004,8);rod('white',(x-.12,y+.33,.75),(x-.12,y+.33,.84),.042,20)
    box('wood',X0+.03+.04,y,1.25,.03,1.0,.68,.004);box('chalk',X0+.09+.0,y,1.285,.008,.92,.61,.001)
def chairs():
    for i,x in enumerate((3.05,3.62)):
        y=.42;box('wood',x,y,.44,.42,.42,.03,.008)
        for a in(-1,1):
            for b in(-1,1):rod('wood',(x+a*.18,y+b*.18,0),(x+a*.175,y+b*.175,.45),.014)
            rod('wood',(x+a*.17,y-.19,.46),(x+a*.17,y-.24,.92),.013)
        box('wood',x,y-.225,.76,.38,.02,.15,.006)
def rack(): # the knife board over the bench
    box('wood',BX,Y1-.105,1.40,1.3,.025,.10,.005);box('steel',BX,Y1-.123,1.425,1.24,.012,.05,.002)
def bin_():
    x,y=-.95,5.45;bpy.ops.mesh.primitive_cone_add(radius1=.17,radius2=.21,depth=.52,vertices=32,location=(x,y,.26),end_fill_type='NOTHING');bpy.ops.object.shade_smooth();add(bpy.context.object,'dark');bpy.ops.mesh.primitive_circle_add(radius=.17,vertices=32,fill_type='NGON',location=(x,y,.02));add(bpy.context.object,'dark');ring('dark',(x,y,.52),.21,.011)
    flat('dark',RX-.13,RX+.13,RY-.13,RY+.13,.004);ring('steel',(RX,RY,.006),.15,.012)
def hooks(): # aprons for people who work here
    box('wood',X0+.10,4.05,1.72,.025,1.1,.09,.004)
    for i in range(4):y=3.65+i*.27;tube('brass',[(X0+.11,y,1.77),(X0+.16,y,1.75),(X0+.17,y,1.79)],.006)
PIECES=dict(bench0=bench0,bench1=bench1,bench2=bench2,rail0=rail0,rail1=rail1,rail2=rail2,cold0=cold0,cold1=cold1,cold2=cold2,cold3=lambda:cold2(1),count0=count0,count1=count1,count2=count2,desk=desk,chairs=chairs,rack=rack,bin=bin_,hooks=hooks)
def build(n):
    global G;G=[];shell(int(n[5])) if n.startswith('shell') else PIECES[n]();bpy.ops.object.select_all(action='DESELECT')
    for o in G:o.select_set(True)
    bpy.context.view_layer.objects.active=G[0];bpy.ops.object.join();bpy.ops.object.transform_apply(location=True,rotation=True,scale=True);o=bpy.context.object;o.name=n;return o
def lights(k):
    def L(t,p,e,s,c,r=None,sy=None):
        d=bpy.data.lights.new('l',t);d.energy=e;d.color=c
        if t=='AREA':
            d.size=s
            if sy:d.shape='RECTANGLE';d.size_y=sy
        elif t=='SUN':d.angle=.02
        else:d.shadow_soft_size=s
        o=bpy.data.objects.new('l',d);o.location=p;o.rotation_euler=r or(0,0,0);sc.collection.objects.link(o)
    day=(.80,.90,1);dx=(DOOR[0]+DOOR[1])/2
    L('AREA',(dx,-.25,1.15),70 if k else 95,1.2,day,(-math.pi/2,0,0),2.1)
    if k:L('AREA',(1.6,-.25,1.6),110,2.1,day,(-math.pi/2,0,0),1.1)
    L('SUN',(0,0,5),3.2,0,(1,.88,.70),Vector((.30,.80,-.62)).to_track_quat('-Z','Y').to_euler())
    if k==0:L('POINT',(0,2.9,2.15),95,.05,(1,.78,.52))
    elif k==1:[L('POINT',(x,2.9,2.28),70,.08,(1,.86,.68)) for x in(-2.2,2.2)]
    else:[L('AREA',(x,3,H-.06),62,.28,(.97,.98,1),None,3.1) for x in(-2.4,0,2.4)]
    if NAME in('cold2','cold3') or PRE:
        if NAME in('cold2','cold3') or 'cold2' in sys.argv or 'cold3' in sys.argv:L('AREA',(2.8,4.9,2.35),26,.6,(.90,.96,1),None,.8)
    if NAME=='count2' or 'count2' in sys.argv:L('AREA',(CX,CY-.06,1.20),14,2.9,(1,.97,.92),None,.03)
    w=bpy.data.worlds.new('w');sc.world=w;w.use_nodes=True;b=w.node_tree.nodes['Background'];b.inputs[0].default_value=(.62,.74,.90,1);b.inputs[1].default_value=.45
sc.render.engine='CYCLES';sc.cycles.max_bounces=6;TH=int(os.environ.get('TH','2'));sc.render.threads_mode='FIXED';sc.render.threads=TH
if PRE:
    names=[NAME]+sys.argv[4:];k=int(NAME[5]);[build(n) for n in names];lights(k);c=bpy.data.cameras.new('c');c.lens=19;co=bpy.data.objects.new('c',c);sc.collection.objects.link(co);sc.camera=co;v=os.environ.get('CAM','front');E,Tg={'front':((-.6,.5,1.65),(-.2,5,1.2)),'back':((-1.2,5.4,1.65),(1,1,1.1)),'cold':((1.2,2.9,1.65),(3.1,5,1.1))}[v];co.location=E;co.rotation_euler=(Vector(Tg)-Vector(E)).to_track_quat('-Z','Y').to_euler()
    sc.cycles.samples=int(os.environ.get('SPP','48'));sc.cycles.use_denoising=True;sc.render.resolution_x=800;sc.render.resolution_y=450;sc.view_settings.view_transform='AgX';sc.view_settings.exposure=.6;sc.render.filepath=PRE;bpy.ops.render.render(write_still=True);sys.exit()
print("built");o=build(NAME);k=int(NAME[5]) if NAME.startswith('shell') else 1
SIZE=1024 if NAME.startswith('shell') else 512 if NAME in('cold2','cold3','count1','count2','bench1','bench2') else 256
if not NAME.startswith('shell'):
    me=o;build('shell1')
    # what stands beside it matters little; the shell gives the bounced light
    bpy.ops.object.select_all(action='DESELECT');me.select_set(True);bpy.context.view_layer.objects.active=me;o=me
else:bpy.ops.object.select_all(action='DESELECT');o.select_set(True);bpy.context.view_layer.objects.active=o
lights(k);uv=o.data.uv_layers.new(name='L') if not o.data.uv_layers else o.data.uv_layers[0];o.data.uv_layers.active=uv
bpy.ops.object.mode_set(mode='EDIT');bpy.ops.mesh.select_all(action='SELECT');bpy.ops.mesh.quads_convert_to_tris();bpy.ops.uv.smart_project(angle_limit=1.15,island_margin=2.5/SIZE,margin_method='ADD',area_weight=0,scale_to_bounds=False);bpy.ops.object.mode_set(mode='OBJECT')
im=bpy.data.images.new('L',SIZE,SIZE,float_buffer=True)
for s in o.material_slots:t=s.material.node_tree;n=t.nodes.new('ShaderNodeTexImage');n.image=im;t.nodes.active=n
import time;print('laid out',time.process_time(),len(o.data.polygons),flush=True);sc.cycles.samples=int(os.environ.get('SPP','72'));sc.render.bake.use_pass_direct=True;sc.render.bake.use_pass_indirect=True;sc.render.bake.use_pass_color=False;sc.render.bake.margin=6;bpy.ops.object.bake(type='DIFFUSE',margin=6)
a=np.empty(SIZE*SIZE*4,np.float32);im.pixels.foreach_get(a);a=a.reshape(SIZE,SIZE,4)[::-1,:,:3]
np.save(f'{OUT}/{NAME}.npy',a.astype(np.float16));m=o.data;m.calc_loop_triangles();co=np.empty(len(m.vertices)*3,np.float32);m.vertices.foreach_get('co',co);co=co.reshape(-1,3);nl=len(m.loops);li=np.empty(nl,np.int32);m.loops.foreach_get('vertex_index',li);nr=np.empty(nl*3,np.float32);m.corner_normals.foreach_get('vector',nr);nr=nr.reshape(-1,3);u=np.empty(nl*2,np.float32);m.uv_layers[0].data.foreach_get('uv',u);u=u.reshape(-1,2)
tri=np.empty(len(m.loop_triangles)*3,np.int32);m.loop_triangles.foreach_get('loops',tri);mi=np.empty(len(m.loop_triangles),np.int32);m.loop_triangles.foreach_get('material_index',mi)
np.savez(f'{OUT}/{NAME}.npz',p=co[li],n=nr,u=u,tri=tri.reshape(-1,3),mi=mi,mats=[s.material.name for s in o.material_slots]);print('baked',NAME,len(mi),'triangles',a.mean())
