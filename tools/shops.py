"""Shops 2 and 3, the village butcher and the town butchery: python tools/shops.py work_dir village|town [preview.png cam]
Only the building and what never changes. The bench, hooks, chiller and counter are the upgrade pieces from room.py, moved into place by js/layout.js."""
import sys,os
HERE=os.path.dirname(os.path.abspath(__file__));WORK,PLACE_=sys.argv[1:3];SHOT=sys.argv[3:5];src=open(HERE+'/room.py').read();hal=open(HERE+'/hall.py').read();sys.argv=['room.py',WORK,PLACE_]
exec(src[:src.index('DOOR=(')]);exec(src[src.index('def leg4('):src.index("PIECES=dict(")])
TOWN=PLACE_=='town';X0,X1,Y0,Y1,H=(-6.2,6.2,0.,9.4,3.6) if TOWN else (-4.9,4.9,0.,7.4,3.0)
exec(hal[hal.index('def holes('):hal.index('def bench(')])
for k,v in dict(panel=((.80,.82,.83),.35,0),green=((.08,.26,.18),.5,0),card=((.48,.33,.19),.85,0),brick=((.42,.20,.14),.8,0),check=((.40,.39,.36),.3,0)).items():MATS[k]=v
if not TOWN:MATS['tile']=((.70,.78,.73),.2,0) # white tiles later turn green, so the bounce sits between
else:MATS['tile']=((.22,.23,.24),.2,0)
OFF=dict(bench=(-1.6,3.4),rail=(-.5,2.6),cold=(2.2,3.4),count=(2.0,1.4),desk=(-2.2,2.0),bin=(-.6,3.4)) if TOWN else dict(bench=(-.7,1.4),rail=(0,1.1),cold=(.9,1.4),count=(1.2,.4),desk=(-.9,.6),bin=(0,1.4))
def text(t,x,y,z,s,m='brass'):
    bpy.ops.object.text_add(location=(x,y,z),rotation=(math.pi/2,0,0));o=bpy.context.object;o.data.body=t;o.data.size=s;o.data.extrude=.012;o.data.align_x='CENTER';o.data.resolution_u=4;bpy.ops.object.convert(target='MESH');o=bpy.context.object;bpy.ops.object.transform_apply(location=True,rotation=True,scale=True);add(o,m)
def ball(m,x,y,z,r):bpy.ops.mesh.primitive_uv_sphere_add(radius=r,segments=18,ring_count=12,location=(x,y,z));bpy.ops.object.shade_smooth();add(bpy.context.object,m)
def cone(m,x,y,z,a,b,h):bpy.ops.mesh.primitive_cone_add(radius1=a,radius2=b,depth=h,location=(x,y,z),vertices=28,end_fill_type='NOTHING');bpy.ops.object.shade_smooth();add(bpy.context.object,m)
def jar(x,y,z,r,h,m):rod(m,(x,y,z),(x,y,z+h),r,14);rod('brass',(x,y,z+h),(x,y,z+h+.018),r*.96,14)
def shelf(at,y0,y1,zs,face,m='wood'): # shelves of jars and boxes on a side wall
    for z in zs:
        box(m,at+face*.13,(y0+y1)/2,z,.24,y1-y0,.03,.004)
        for y in np.arange(y0+.25,y1,.9):tube('dark',[(at+face*.02,y,z-.18),(at+face*.02,y,z-.005),(at+face*.22,y,z-.005)],.008,6)
        y=y0+.12
        while y<y1-.1:
            if random.random()<.72:jar(at+face*random.uniform(.10,.15),y,z+.03,random.uniform(.04,.058),random.uniform(.10,.19),random.choice(['red','rope','green','white','card','maple']));y+=random.uniform(.12,.17)
            else:box(random.choice(['card','white','rope']),at+face*.13,y+.05,z+.03,.16,.17,random.uniform(.10,.22),.006);y+=.24
def sill(a,b,z,m): # a deep window ledge with things standing on it
    box(m,(a+b)/2,.17,z-.05,b-a+.1,.34,.05,.008);x=a+.22
    while x<b-.2:
        q=random.random()
        if q<.45: # herbs in a pot
            cone('quarry',x,.19,z+.07,.055,.075,.14)
            for i in range(16):an=random.uniform(0,6.28);d=random.uniform(.02,.10);ball('green',x+d*math.cos(an),.19+d*.8*math.sin(an),z+.17+random.uniform(0,.13),random.uniform(.022,.040))
        else:jar(x,.19,z,random.uniform(.05,.065),random.uniform(.13,.2),random.choice(['red','maple','rope','white']))
        x+=random.uniform(.30,.55)
def village():
    flat('quarry',X0,X1,Y0,Y1,0);flat('white',X0,X1,Y0,Y1,H,-1);B=1.72
    for ax,at,lo,hi,fc in(('x',Y1,X0,X1,-1),('y',X0,Y0,Y1,1),('y',X1,Y0,Y1,-1)):wall('tile',ax,at,lo,hi,0,B,fc);wall('board',ax,at,lo,hi,B,H,fc)
    for a in((0,Y1-.02,X1-X0,.04),(X0+.02,Y1/2,.04,Y1),(X1-.02,Y1/2,.04,Y1)):box('wood',a[0],a[1],B-.03,a[2],a[3],.07,.006);box('wood',a[0],a[1],0,a[2],a[3],.13,.004)
    W=[(-4.3,-1.9,.75,2.35),(-1.2,0.0,0,2.2),(.7,4.3,.75,2.35)];holes('board','x',Y0,X0,X1,0,H,1,W);frame('wood',*W[0],.08,2);frame('wood',*W[1],.08);frame('wood',*W[2],.08,3)
    for a in(W[0],W[2]):box('wood',(a[0]+a[1])/2,-.02,1.98,a[1]-a[0],.05,.04,.003);sill(a[0],a[1],.78,'wood')
    for x in(-3.9,-1.95,0,1.95,3.9):box('wood',x,Y1/2,2.86,.15,Y1,.15,.008) # old beams
    box('wood',0,5.3,2.80,X1-X0,.17,.12,.006)
    for x,y in((-3.0,1.9),(0.6,1.9),(3.0,2.2),(-2.9,6.1),(.95,6.2),(-2.9,4.0),(1.0,4.0)):rod('dark',(x,y,H),(x,y,2.48),.005,6);cone('green',x,y,2.44,.19,.03,.17);ball('lamp',x,y,2.38,.05)
    shelf(X0,.55,2.2,(1.95,2.3),1);shelf(X1,.6,4.6,(1.95,2.3),-1)
    box('wood',-1.05,Y1-.03,1.98,1.9,.04,.52,.012);text('FAMILY',-1.05,Y1-.052,2.26,.20);text('BUTCHER',-1.05,Y1-.052,2.06,.20)
    # an old chopping block by the wall
    leg4('wood',-4.45,6.0-.55,.62,.62,.5,.09) if 0 else None
    box('wood',-1.7+1.1,-.62,.02,.045,1.12,2.08,.004) if 0 else None;box('wood',-1.24,-.62,.02,.045,1.12,2.08,.004);flat('conc',-20,20,-3.2,-.05,-.05);flat('grass',-20,20,-22,-3.2,-.06);flat('dark',-1.15,-.05,.12,.95,.006)
def town():
    flat('check',X0,X1,Y0,5.7,0);flat('quarry',X0,X1,5.7,Y1,0);box('brass',0,5.7,0,X1-X0,.03,.004,.0);flat('white',X0,X1,Y0,Y1,H,-1);B=2.08
    for ax,at,lo,hi,fc in(('x',Y1,X0,X1,-1),('y',X0,Y0,Y1,1),('y',X1,Y0,Y1,-1)):wall('tile',ax,at,lo,hi,0,B,fc);wall('brick',ax,at,lo,hi,B,H,fc)
    for a in((0,Y1-.012,X1-X0,.024),(X0+.012,Y1/2,.024,Y1),(X1-.012,Y1/2,.024,Y1)):box('brass',a[0],a[1],B-.01,a[2],a[3],.03,.002);box('dark',a[0],a[1],0,a[2],a[3],.16,.004)
    W=[(-5.8,-4.0,.55,2.75),(-3.4,-2.0,0,2.45),(-1.3,1.8,.55,2.75),(2.4,5.7,.55,2.75)];holes('brick','x',Y0,X0,X1,0,H,1,W);frame('dark',*W[0],.08,1);frame('dark',*W[1],.08);frame('dark',*W[2],.08,2);frame('dark',*W[3],.08,2)
    for a in(W[0],W[2],W[3]):box('dark',(a[0]+a[1])/2,-.02,2.28,a[1]-a[0],.05,.05,.003);sill(a[0],a[1],.58,'maple')
    for x in(-3.0,1.95):
        box('dark',x,Y1/2,3.30,.12,Y1,.24,.004);rod('dark',(x,5.55,0),(x,5.55,3.3),.065,20);cone('dark',x,5.55,.10,.13,.07,.2);cone('dark',x,5.55,3.2,.07,.14,.2);ring('brass',(x,5.55,.24),.074,.012);ring('brass',(x,5.55,3.05),.074,.012)
    box('steel',-1.85,6.8,2.88,7.6,.10,.12,.004)
    for x in(-5.5,-4.2,-1.8,-.6,1.0):rod('steel',(x,6.8,3.0),(x,6.8,H),.016)
    for y in(1.5,3.9):
        for x in(-4.7,-1.6,.6,3.6,5.4):rod('brass',(x,y,H),(x,y,2.78),.006,6);cone('brass',x,y,2.80,.045,.02,.07);ball('lamp',x,y,2.66,.115)
    for x in(-4.6,-2.0,1.0):box('white',x,8.3,H-.035,1.5,.34,.035,.004);box('lamp',x,8.3,H-.045,1.4,.27,.012,.002)
    text('BUTCHERS',-1.6,Y1-.03,2.62,.52);box('brass',-1.6,Y1-.02,2.50,3.4,.02,.018,.0);box('brass',-1.6,Y1-.02,3.10,3.4,.02,.018,.0)
    shelf(X0,.5,3.0,(1.35,1.75,2.2),1,'maple');shelf(X1,3.4,5.6,(1.5,1.9),-1,'maple')
    # a chilled island in the middle of the floor, and a tall fridge by the wall
    x,y=-.4,2.7;box('dark',x,y,.08,2.1,1.0,.62,.03);box('brass',x,y-.505,.55,2.0,.012,.02,.001);box('steel',x,y,.70,2.18,1.08,.05,.012);box('white',x,y,.755,2.0,.9,.01,.002)
    y0=1.0
    for s in(0,1.9):box('dark',X1-.38,y0+s,0,.74,.05,2.05,.004)
    box('dark',X1-.38,y0+.95,2.05,.76,1.95,.12,.006);box('dark',X1-.38,y0+.95,0,.74,1.9,.26,.004);box('panel',X1-.05,y0+.95,.26,.04,1.85,1.80,.002);box('lamp',X1-.66,y0+.95,2.02,.03,1.8,.02,.002)
    for z in(.45,.88,1.31,1.68):
        box('steel',X1-.36,y0+.95,z,.62,1.84,.018,.002)
        for i in range(7):
            if random.random()<.9:box(random.choice(['white','red','white','card','red']),X1-.42,y0+.20+i*.25,z+.018,.34,.19,random.uniform(.05,.16),.008)
    flat('conc',-24,24,-4.5,-.05,-.05);flat('dark',-24,24,-10.5,-4.5,-.12);flat('conc',-24,24,-14,-10.5,-.05);flat('grass',-24,24,-30,-14,-.05);flat('dark',-3.35,-2.05,.12,1.1,.006)
def shoplights():
    def L(t,p,e,s,c,r=None,sy=None):
        d=bpy.data.lights.new('l',t);d.energy=e;d.color=c
        if t=='AREA':
            d.size=s
            if sy:d.shape='RECTANGLE';d.size_y=sy
        elif t=='SUN':d.angle=.02
        else:d.shadow_soft_size=s
        o=bpy.data.objects.new('l',d);o.location=p;o.rotation_euler=r or(0,0,0);sc.collection.objects.link(o)
    day=(.80,.90,1);inn=(-math.pi/2,0,0);L('SUN',(0,0,5),3.2,0,(1,.88,.70),Vector((.30,.80,-.62)).to_track_quat('-Z','Y').to_euler())
    if TOWN:
        for x,w in((-4.9,1.8),(.25,3.1),(4.05,3.3)):L('AREA',(x,-.3,1.65),70*w/1.4,w,day,inn,2.2)
        L('AREA',(-2.7,-.3,1.2),90,1.4,day,inn,2.4)
        for y in(1.5,3.9):[L('POINT',(x,y,2.52),52,.11,(1,.86,.66)) for x in(-4.7,-1.6,.6,3.6,5.4)]
        for x in(-4.6,-2.0,1.0):L('AREA',(x,8.3,H-.06),75,1.4,(1,.97,.93),None,.27)
        L('AREA',(X1-.66,1.95,2.0),9,.03,(1,1,1),None,1.8);L('AREA',(5.0,8.3,2.35),26,.6,(.90,.96,1),None,.8)
    else:
        L('AREA',(-3.1,-.3,1.55),95,2.4,day,inn,1.6);L('AREA',(2.5,-.3,1.55),130,3.6,day,inn,1.6);L('AREA',(-.6,-.3,1.1),60,1.2,day,inn,2.2)
        for x,y in((-3.0,1.9),(0.6,1.9),(3.0,2.2),(-2.9,6.1),(.95,6.2),(-2.9,4.0),(1.0,4.0)):L('POINT',(x,y,2.30),58,.08,(1,.86,.68))
        L('AREA',(3.7,6.3,2.35),22,.6,(.90,.96,1),None,.8)
    w=bpy.data.worlds.new('w');sc.world=w;w.use_nodes=True;b=w.node_tree.nodes['Background'];b.inputs[0].default_value=(.62,.74,.90,1);b.inputs[1].default_value=.45
def make(f,n,off=None):
    global G,X0,X1,Y0,Y1,H;keep=(X0,X1,Y0,Y1,H);G=[];random.seed(4)
    if off:X0,X1,Y0,Y1,H=-4.,4.,0.,6.,2.9
    f();X0,X1,Y0,Y1,H=keep;bpy.ops.object.select_all(action='DESELECT')
    for o in G:o.select_set(True)
    bpy.context.view_layer.objects.active=G[0];bpy.ops.object.join();bpy.ops.object.transform_apply(location=True,rotation=True,scale=True);o=bpy.context.object;o.name=n
    if off:o.location=(*off,0);bpy.ops.object.transform_apply(location=True,rotation=False,scale=False)
    return o
CH=(1.55,4.0,3.7,6.0);sc.render.engine='CYCLES';sc.cycles.max_bounces=6;TH=int(os.environ.get('TH','2'));sc.render.threads_mode='FIXED';sc.render.threads=TH
o=make(town if TOWN else village,PLACE_);print(PLACE_,len(o.data.polygons),flush=True);shoplights()
if SHOT:
    for f,k in((bench2,'bench'),(rack,'bench'),(rail2,'rail'),(lambda:cold2(1),'cold'),(count2,'count'),(desk,'desk'),(bin_,'bin')):make(f,k,OFF[k])
    c=bpy.data.cameras.new('c');c.lens=19;co=bpy.data.objects.new('c',c);sc.collection.objects.link(co);sc.camera=co
    E,Tg=dict(village=dict(front=((-.6,.5,1.62),(.2,6,1.25)),back=((-2.2,6.6,1.62),(1.5,.5,1.2))),town=dict(front=((-2.8,.6,1.62),(.1,8,1.35)),back=((-3,8.6,1.62),(2.0,.5,1.3))))[PLACE_][SHOT[1]]
    co.location=E;co.rotation_euler=(Vector(Tg)-Vector(E)).to_track_quat('-Z','Y').to_euler();sc.cycles.samples=int(os.environ.get('SPP','24'));sc.cycles.use_denoising=True;sc.render.resolution_x=800;sc.render.resolution_y=450;sc.view_settings.view_transform='AgX';sc.view_settings.exposure=.2;sc.render.filepath=SHOT[0];bpy.ops.render.render(write_still=True);sys.exit()
bpy.ops.object.select_all(action='DESELECT');o.select_set(True);bpy.context.view_layer.objects.active=o;SIZE=2048;NAME=PLACE_;print('built')
exec(src[src.index('uv=o.data.uv_layers.new'):])
