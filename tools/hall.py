"""The two big buildings: python tools/hall.py work_dir market|works room|fit [preview.png cam]   (tools and materials come from room.py)
Each is baked as two pieces: the room itself, and everything that stands in it. Layout numbers match js/layout.js (z there = -y here)."""
import sys,os
HERE=os.path.dirname(os.path.abspath(__file__));WORK,PLACE_,PART=sys.argv[1:4];SHOT=sys.argv[4:6];src=open(HERE+'/room.py').read();argv=sys.argv;sys.argv=['room.py',WORK,PLACE_+'_'+PART]
exec(src[:src.index('DOOR=(')]);exec(src[src.index('def leg4('):src.index('BX,BY=')]);exec(src[src.index('def till('):src.index('def count1(')])
BIG=PLACE_=='works';X0,X1,Y0,Y1,H=(-13.,13.,0.,20.,6.) if BIG else (-8.,8.,0.,12.,3.4)
MATS['panel']=((.80,.82,.83),.35,0);MATS['yellow']=((.75,.52,.05),.5,0);MATS['green']=((.08,.26,.18),.5,0);MATS['card']=((.48,.33,.19),.85,0)
def holes(m,ax,at,lo,hi,z0,z1,face,H_):
    """a wall with several openings, left to right"""
    H_=sorted(H_);cuts=[lo]+[(a[1]+b[0])/2 for a,b in zip(H_,H_[1:])]+[hi]
    if not H_:return wall(m,ax,at,lo,hi,z0,z1,face)
    for h,a,b in zip(H_,cuts,cuts[1:]):wall(m,ax,at,a,b,z0,z1,face,h)
def frame(m,a,b,z0,z1,t=.07,bars=0,y=0):
    for g in((a-t/2,y,z0-.0,t,.14,z1-z0),(b+t/2,y,z0,t,.14,z1-z0),((a+b)/2,y,z1,b-a+2*t,.14,t)):box(m,*g,.005)
    if z0>.1:box(m,(a+b)/2,y-.0,z0-t,b-a+2*t,.17,t,.005)
    for i in range(bars):box(m,a+(b-a)*(i+1)/(bars+1),y-.02,z0,.045,.06,z1-z0,.003)
def bench(x,y,w=2.2):
    for a in(-1,1):
        for b in(-1,1):rod('steel',(x+a*(w/2-.09),y+b*.34,0),(x+a*(w/2-.09),y+b*.34,.86),.019)
    box('steel',x,y,.20,w-.15,.70,.03,.004);box('steel',x,y,.86,w,.80,.045,.006);box('white',x-.05,y-.05,.905,w*.52,.52,.028,.006)
def display(cx,cy,w,tills=(1,)):
    box('panel',cx,cy,.10,w,.86,.62,.01);box('dark',cx,cy,0,w-.1,.76,.10,.004);box('green',cx,cy-.436,.14,w-.02,.016,.42,.003);box('steel',cx,cy-.435,.60,w,.02,.05,.003);box('steel',cx,cy-.02,.72,w-.06,.74,.02,.003)
    for i in range(int(w//2.4)+1):box('steel',cx-w/2+.012+(w-.024)*i/int(w//2.4),cy,.72,.024,.84,.52,.004)
    box('steel',cx,cy+.16,1.24,w,.50,.035,.005);box('lamp',cx,cy-.06,1.222,w-.1,.03,.016,.002)
    for t in tills:till(cx+t*(w/2-.4),cy+.18,1.275,1)
def rail(y,x0,x1,z=2.52,step=1.4):
    rod('steel',(x0,y,z),(x1,y,z),.026,16);n=max(2,int((x1-x0)/2.2))
    for i in range(n+1):x=x0+.1+(x1-x0-.2)*i/n;rod('steel',(x,y+.10,H-(.0 if not BIG else 1.9)),(x,y+.10,z),.013);rod('steel',(x,y+.10,z),(x,y,z),.013)
    if BIG:
        for a in(x0+.1,x1-.1):pass
def hook(x,y,z=2.52):
    bpy.ops.mesh.primitive_cylinder_add(radius=.055,depth=.022,vertices=20,location=(x,y,z+.07),rotation=(math.pi/2,0,0));bpy.ops.object.transform_apply(rotation=True);bpy.ops.object.shade_smooth_by_angle(angle=.7);add(bpy.context.object,'steel')
    tube('steel',[(x,y-.03,z+.07),(x,y-.045,z-.08),(x,y,2.36),(x,y,2.20)],.009);rod('steel',(x-.40,y,2.20),(x+.40,y,2.20),.013)
def chiller(a,b,c,d,h,D0,D1):
    t=.10
    for q in((a+t/2,(c+d)/2,t,d-c),((a+t+D0)/2,c+t/2,D0-a-t,t),((D1+b)/2,c+t/2,b-D1,t)):box('panel',q[0],q[1],0,q[2],q[3],h,.004)
    box('panel',(D0+D1)/2,c+t/2,2.2,D1-D0,t,h-2.2,.004);box('panel',(a+b)/2,(c+d)/2,h,b-a+.02,d-c+.02,.09,.006)
    wall('panel','x',d-.012,a+t,b-.01,0,h,-1);wall('panel','y',b-.012,c+t,d,0,h,-1);flat('sealed',a+t,b,c,d,.012)
    for s in(D0-.03,D1+.03):box('steel',s,c-.008,0,.06,.02,2.26,.003)
    box('steel',(D0+D1)/2,c-.008,2.20,D1-D0+.12,.02,.06,.003);box('steel',D1+.55,c-.02,1.2,.30,.03,.42,.01);box('lamp',D1+.55,c-.037,1.5,.05,.004,.05,.001)
    for i in range(max(1,int((b-a)/2.6))):
        x=a+(b-a)*(i+.5)/max(1,int((b-a)/2.6));box('steel',x,d-.28,h-.46,1.1,.36,.36,.015)
        for s in(-1,1):ring('dark',(x+s*.26,d-.465,h-.28),.145,.010,(math.pi/2,0,0))
        box('lamp',x,(c+d)/2,h-.03,.14,min(2.4,d-c-1),.03,.004)
def racks(x0,x1,y0,y1,z=(.35,.80,1.25,1.70)):
    n=max(1,round((x1-x0)/2))
    for i in range(n+1):
        for y in(y0,y1):rod('steel',(x0+(x1-x0)*i/n,y,0),(x0+(x1-x0)*i/n,y,z[-1]+.06),.014,8)
    for h in z:
        for y in np.arange(y0+.03,y1,.09):rod('steel',(x0,y,h),(x1,y,h),.004,4)
        for y in(y0,y1):rod('steel',(x0,y,h),(x1,y,h),.009,6)
def pallet(x,y,n,m=4):
    for i in range(5):box('stud',x-.5+i*.25,y,.11,.12,1.0,.022,.002)
    for i in(-1,0,1):box('stud',x+i*.5,y,0,.09,1.0,.11,.002)
    for k in range(n):box('card',x-.31+(k%2)*.62,y-.25+(k//2%2)*.5,.135+(k//4)*.34,.60,.48,.33,.006);box('white',x-.31+(k%2)*.62,y-.25+(k//2%2)*.5-.242,.20+(k//4)*.34,.24,.004,.15,.001)
def controls(x,y): # the order desk, with screens
    box('wood',x,y,.72,.72,1.7,.035,.004)
    for a in(-1,1):box('steel',x,y+a*.76,0,.62,.05,.72,.004)
    for i in(-1,0,1):box('dark',x-.16,y+i*.52,.80,.03,.48,.31,.006);box('sky',x-.142,y+i*.52,.815,.004,.45,.28,.0);box('dark',x-.16,y+i*.52,.75,.05,.08,.06,.002)
    box('dark',x+.12,y,.757,.16,.42,.018,.004);box('white',x+.14,y+.5,.756,.22,.31,.012,.001)
# ---- the supermarket butchery
def market_room():
    flat('sealed',X0,X1,Y0,6.0,0);flat('quarry',X0,X1,6.0,Y1,0);flat('white',X0,X1,Y0,Y1,H,-1)
    for ax,at,lo,hi,fc in(('x',Y1,X0,X1,-1),('y',X0,Y0,Y1,1),('y',X1,Y0,Y1,-1)):wall('tile',ax,at,lo,hi,0,H,fc)
    W=[(-6.7,-4.5,0,2.35),(-3.3,-.5,.8,2.6),(.2,3.0,.8,2.6),(3.7,6.5,.8,2.6)];holes('tile','x',Y0,X0,X1,0,H,1,W)
    frame('dark',-6.7,-4.5,0,2.35,.07,1)
    for a in W[1:]:frame('dark',*a,.07,1)
    for a in((0,Y1-.014,16,.028),(X0+.014,6,.028,12),(X1-.014,6,.028,12)):box('quarry',a[0],a[1],0,a[2],a[3],.12,.004)
    box('wood',X0+.03,3.0,2.35,.06,6.0,.62,.004);box('wood',X1-.03,3.0,2.35,.06,6.0,.62,.004) # warm band over the shop floor
    for y in(1.4,3.4,5.4,7.6,9.8):
        for x in(-6,-3,0,3,6):
            if y>7.4 and x>2.9:continue
            box('white',x,y,H-.03,1.5,.36,.03,.004);box('lamp',x,y,H-.04,1.4,.28,.012,.002)
    flat('conc',-20,20,-14,-.05,-.05);flat('grass',-20,20,-30,-14,-.05)
def market_fit():
    display(3.0,5.2,8.0,(-1,1))
    for x in(-.6,3.0,6.0): # chilled islands on the shop floor
        box('panel',x,2.5,.08,2.3,1.05,.62,.03);box('dark',x,2.5,0,2.15,.9,.08,.004);box('green',x,1.972,.16,2.2,.012,.34,.002);box('steel',x,2.5,.70,2.38,1.13,.05,.012);box('white',x,2.5,.755,2.2,.95,.01,.002)
    # tall wall fridges on the left, stacked with packs
    for y0 in(1.2,3.2):
        box('panel',X0+.40,y0+.95,0,.06,1.9,2.2,.004) if 0 else None
        for s in(0,1.9):box('dark',X0+.38,y0+s,0,.74,.05,2.2,.004)
        box('dark',X0+.38,y0+.95,2.2,.76,1.95,.16,.006);box('dark',X0+.38,y0+.95,0,.74,1.9,.26,.004);box('panel',X0+.05,y0+.95,.26,.04,1.85,1.94,.002);box('lamp',X0+.66,y0+.95,2.17,.03,1.8,.02,.002)
        for z in(.45,.88,1.31,1.74):
            box('steel',X0+.36,y0+.95,z,.62,1.84,.018,.002)
            for i in range(7):
                if random.random()<.92:box(random.choice(['white','red','white','card','red']),X0+.42,y0+.20+i*.25,z+.018,.34,.19,random.uniform(.05,.16),.008)
    for x in(-6.3,-3.9,-1.5):bench(x,11.2);box('steel',x,Y1-.05,1.55,1.9,.025,.10,.003);[box('dark',x-.8+k*.2,Y1-.075,1.60+.02,.022,.02,.12,.003) or box('steel',x-.8+k*.2,Y1-.07,1.40,.03,.004,.20,.001) for k in range(9)]
    rail(7.7,-7.6,1.6);rail(9.4,-7.6,1.6)
    for y in(7.7,9.4):
        for i in range(5):hook(.4-i*1.65,y)
    for x in(-4.5,-1.2):flat('dark',x-.14,x+.14,8.45,8.73,.004);ring('steel',(x,8.59,.006),.16,.012)
    chiller(3.3,X1,7.6,Y1,2.7,4.2,5.5);racks(3.55,7.8,11.25,11.85);rod('steel',(3.5,9.5,2.32),(7.95,9.5,2.32),.022,12)
    controls(-7.45,6.9);pallet(7.2,.75,0) if 0 else None
    for x in(-5.6,):flat('dark',x-1.0,x+1.0,.25,1.35,.006)
    ring('dark',(2.35,11.4,.52),.21,.011);bpy.ops.mesh.primitive_cone_add(radius1=.17,radius2=.21,depth=.52,vertices=28,location=(2.35,11.4,.26),end_fill_type='NOTHING');bpy.ops.object.shade_smooth();add(bpy.context.object,'dark')
# ---- the meat works
def works_room():
    flat('sealed',X0,X1,Y0,Y1,0);wall('panel','x',Y1,X0,X1,0,H,-1);wall('panel','y',X0,Y0,Y1,0,H,1);wall('panel','y',X1,Y0,Y1,0,H,-1)
    W=[(-11.6,-7.6,0,4.0),(-5.4,-4.0,0,2.3),(3.2,6.4,.9,2.8),(7.0,10.2,.9,2.8)];holes('panel','x',Y0,X0,X1,0,H,1,W);frame('yellow',-11.6,-7.6,0,4.0,.14);frame('dark',-5.4,-4.0,0,2.3,.08)
    for a in W[2:]:frame('dark',*a,.07,1)
    for x in np.arange(X0+1.15,X1,1.15):box('steel',x,Y1-.004,0,.012,.008,H,.0)
    for y in np.arange(1.15,Y1,1.15):box('steel',X0+.004,y,0,.008,.012,H,.0);box('steel',X1-.004,y,0,.008,.012,H,.0)
    box('blue',0,Y1-.012,3.62,26,.024,.34,.0);box('blue',X0+.012,10,3.62,.024,20,.34,.0);box('blue',X1-.012,10,3.62,.024,20,.34,.0)
    for a in((0,Y1-.04,26,.08),(X0+.04,10,.08,20),(X1-.04,10,.08,20)):box('conc',a[0],a[1],0,a[2],a[3],.22,.01)
    corr('white','x',99,X0,X0+.02,0,.1,1) if 0 else None;flat('white',X0,X1,Y0,Y1,H,-1)
    for y in(.5,5,10,15,19.5): # steel frames holding the roof up
        for s in(-1,1):box('steel',s*12.82,y,0,.10,.26,H,.004);box('steel',s*12.74,y,0,.26,.10,H,.004) if 0 else None
        for z in(H-.75,H-.10):box('steel',0,y,z,26,.10,.09,.004)
        for i in range(26):a=-13+i;rod('steel',(a,y,H-.70 if i%2 else H-.08),(a+1,y,H-.08 if i%2 else H-.70),.022,6)
    for x in np.arange(-12,12.1,3):box('steel',x,10,H-.10,.08,20,.07,.003)
    for x in(-9.5,-3.2,3.2,9.5):
        for y in(3,7.6,12.4,17.2):box('dark',x,y,H-.92,.95,.40,.10,.01);box('lamp',x,y,H-.935,.85,.32,.014,.002);rod('dark',(x,y,H-.82),(x,y,H),.006,5)
    # yellow lines: where people walk
    for a in((-.0,5.35,.06,19.0,0),):pass
    for y in(5.4,11.1):box('yellow',-3.4,y,.0,18.4,.09,.004,.0)
    for x in(-12.0,-7.2):box('yellow',x,2.6,.0,.09,5.0,.004,.0)
    flat('conc',-30,30,-26,-.05,-.05)
def belt(x0,x1,y,w=.72,z=.90):
    box('steel',(x0+x1)/2,y-w/2-.02,z-.12,x1-x0,.04,.17,.004);box('steel',(x0+x1)/2,y+w/2+.02,z-.12,x1-x0,.04,.17,.004);box('dark',(x0+x1)/2,y,z-.03,x1-x0,w,.03,.004);n=int((x1-x0)/1.6)
    for i in range(n+1):
        x=x0+.15+(x1-x0-.3)*i/n
        for s in(-1,1):rod('steel',(x,y+s*(w/2),0),(x,y+s*(w/2),z-.1),.024)
        rod('steel',(x,y-w/2,.3),(x,y+w/2,.3),.016,8)
    for x in(x0,x1):rod('steel',(x,y-w/2,z-.045),(x,y+w/2,z-.045),.045,20)
def tank(x,y,r,h,z=.35):
    bpy.ops.mesh.primitive_cylinder_add(radius=r,depth=h,vertices=40,location=(x,y,z+h/2));bpy.ops.object.shade_smooth_by_angle(angle=.7);add(bpy.context.object,'steel');bpy.ops.mesh.primitive_cone_add(radius1=r,radius2=.10,depth=.22,vertices=40,location=(x,y,z+h+.11));bpy.ops.object.shade_smooth_by_angle(angle=.5);add(bpy.context.object,'steel')
    for i in range(3):a=i*2.09+.5;rod('steel',(x+r*.8*math.cos(a),y+r*.8*math.sin(a),0),(x+r*.8*math.cos(a),y+r*.8*math.sin(a),z+.1),.03)
    rod('steel',(x,y,z+h+.2),(x,y,H-.8),.035)
def works_fit():
    display(7.9,4.3,7.0,(-1,1))
    for y in(7.2,9.6):
        rail(y,-11.8,3.4)
        for i in range(8):hook(1.9-i*1.75,y)
    # the loop that joins the two rails
    for s,x in((1,3.4),(-1,-11.8)):tube('steel',[(x+s*1.2*math.sin(a),8.4-1.2*math.cos(a),2.52) for a in np.linspace(0,math.pi,13)],.026,12)
    belt(-10.6,4.4,13.3)
    for i in range(10):x=-9.8+i*1.5;box('steel',x,12.72,.86,1.30,.42,.04,.005);box('white',x,12.70,.90,.90,.34,.022,.005);rod('steel',(x-.55,12.56,0),(x-.55,12.56,.86),.02);rod('steel',(x+.55,12.56,0),(x+.55,12.56,.86),.02)
    for x in(-8.3,-3.8,.7):box('yellow',x,14.35,0,.60,.60,.55,.02);box('dark',x,14.35,.55,.5,.5,.05,.01) # stands for the robot arms
    # mince, sausages and curing along the back wall
    box('steel',-10.2,18.7,.55,1.5,1.3,1.1,.04);bpy.ops.mesh.primitive_cone_add(radius1=.45,radius2=1.0,depth=.8,vertices=4,location=(-10.2,18.7,2.05),rotation=(0,0,math.pi/4),end_fill_type='NOTHING');bpy.ops.object.transform_apply(rotation=True);add(bpy.context.object,'steel')
    for a in(-1,1):
        for b in(-1,1):rod('steel',(-10.2+a*.6,18.7+b*.5,0),(-10.2+a*.6,18.7+b*.5,.6),.04)
    rod('steel',(-9.5,18.7,1.0),(-9.0,18.7,1.0),.17,28);box('blue',-10.2,18.03,.95,.5,.03,.35,.01)
    belt(-8.9,-5.2,18.7,.5);tank(-4.3,18.8,.55,1.5);tank(-2.9,18.8,.55,1.5);box('steel',-1.4,18.7,0,1.0,1.0,1.35,.03);rod('steel',(-1.4,18.15,1.1),(-1.4,17.8,1.1),.03);box('dark',-1.4,18.19,.9,.3,.02,.2,.004)
    for i in range(3): # smokehouses
        x=.6+i*1.45;box('steel',x,18.9,0,1.4,1.7,2.5,.02);box('steel',x,18.03,.12,1.16,.05,2.2,.015);box('dark',x,18.0,1.0,.55,.012,.85,.03);box('dark',x+.45,17.98,1.05,.04,.05,.30,.006);rod('steel',(x,18.9,2.5),(x,18.9,H-.8),.09,16)
    chiller(6.0,X1,11.2,Y1,3.3,7.4,9.4)
    racks(6.4,12.8,19.0,19.8)
    for y in(13.6,15.6,17.4):rod('steel',(6.3,y,2.32),(12.9,y,2.32),.024,12)
    controls(3.6-6.3,1.9) if 0 else controls(-12.45,8.4)
    for x,y,n in((-12.0,1.0,0),(-6.5,1.2,12),(-6.5,3.2,8),(-6.5,4.5,4)):
        if n:pallet(x,y,n)
    belt(-12.2,-12.2+3.4,17.0,.6) if 0 else None
    for x in(-6,0):
        for y in(8.4,11.7):flat('dark',x-.5,x+.5,y-.1,y+.1,.004);box('steel',x,y,.002,1.04,.02,.006,.0)
    # an eye for safety: barrier posts at the dock
    for x in(-11.9,-7.3):rod('yellow',(x,.5,0),(x,.5,1.0),.07,20)
def halllights():
    def L(t,p,e,s,c,r=None,sy=None):
        d=bpy.data.lights.new('l',t);d.energy=e;d.color=c
        if t=='AREA':
            d.size=s
            if sy:d.shape='RECTANGLE';d.size_y=sy
        elif t=='SUN':d.angle=.02
        o=bpy.data.objects.new('l',d);o.location=p;o.rotation_euler=r or(0,0,0);sc.collection.objects.link(o)
    day=(.80,.90,1);inn=(-math.pi/2,0,0);L('SUN',(0,0,5),3.0,0,(1,.88,.70),Vector((.30,.80,-.62)).to_track_quat('-Z','Y').to_euler())
    if BIG:
        L('AREA',(-9.6,-.3,2.0),420,4.0,day,inn,4.0);L('AREA',(4.8,-.3,1.85),120,3.2,day,inn,1.9);L('AREA',(8.6,-.3,1.85),120,3.2,day,inn,1.9)
        for x in(-9.5,-3.2,3.2,9.5):
            for y in(3,7.6,12.4,17.2):L('AREA',(x,y,H-.95),230,.85,(.97,.98,1),None,.32)
        L('AREA',(7.9,4.24,1.20),30,6.8,(1,.97,.92),None,.03)
        for x in(8.3,10.8):L('AREA',(x,15.6,3.2),75,.14,(.90,.96,1),None,2.4)
    else:
        L('AREA',(-5.6,-.3,1.2),120,2.2,day,inn,2.3)
        for x in(-1.9,1.6,5.1):L('AREA',(x,-.3,1.7),130,2.8,day,inn,1.8)
        for y in(1.4,3.4,5.4,7.6,9.8):
            for x in(-6,-3,0,3,6):
                if not(y>7.4 and x>2.9):L('AREA',(x,y,H-.06),34,1.4,(1,.97,.93),None,.28)
        L('AREA',(3.0,5.14,1.20),34,7.8,(1,.97,.92),None,.03);L('AREA',(5.65,9.8,2.6),46,.14,(.90,.96,1),None,2.4)
        for y in(2.15,4.15):L('AREA',(X0+.66,y,2.15),9,.03,(1,1,1),None,1.8)
    w=bpy.data.worlds.new('w');sc.world=w;w.use_nodes=True;b=w.node_tree.nodes['Background'];b.inputs[0].default_value=(.62,.74,.90,1);b.inputs[1].default_value=.45
def piece(part):
    global G;random.seed(4);G=[];globals()[f'{PLACE_}_{part}']();bpy.ops.object.select_all(action='DESELECT')
    for o in G:o.select_set(True)
    bpy.context.view_layer.objects.active=G[0];bpy.ops.object.join();bpy.ops.object.transform_apply(location=True,rotation=True,scale=True);o=bpy.context.object;o.name=part;print(part,len(o.data.polygons),flush=True);return o
sc.render.engine='CYCLES';sc.cycles.max_bounces=6;TH=int(os.environ.get('TH','2'));sc.render.threads_mode='FIXED';sc.render.threads=TH;P={k:piece(k) for k in('room','fit')};halllights()
if SHOT:
    c=bpy.data.cameras.new('c');c.lens=19;co=bpy.data.objects.new('c',c);sc.collection.objects.link(co);sc.camera=co
    E,Tg=dict(market=dict(front=((-6,.8,1.65),(1.5,8,1.2)),back=((-3,10.2,1.65),(3,2,1.1)),cold=((2.2,6.6,1.65),(5.5,11,1.2))),works=dict(front=((-4.6,1,1.65),(-3,14,1.5)),back=((3,16.4,1.65),(-7,4,1.4)),cold=((5,8.8,1.65),(9,16,1.3))))[PLACE_][SHOT[1]]
    co.location=E;co.rotation_euler=(Vector(Tg)-Vector(E)).to_track_quat('-Z','Y').to_euler();sc.cycles.samples=int(os.environ.get('SPP','24'));sc.cycles.use_denoising=True;sc.render.resolution_x=800;sc.render.resolution_y=450;sc.view_settings.view_transform='AgX';sc.view_settings.exposure=.2;sc.render.filepath=SHOT[0];bpy.ops.render.render(write_still=True);sys.exit()
bpy.ops.object.select_all(action='DESELECT');o=P[PART];o.select_set(True);bpy.context.view_layer.objects.active=o;SIZE=2048 if PART=='room' or BIG else 1536;NAME=f'{PLACE_}_{PART}';print('built')
exec(src[src.index('uv=o.data.uv_layers.new'):])
