"""The other hunter in the hunt: python tools/person.py out.png"""
import sys,math,bpy
bpy.ops.wm.read_factory_settings(use_empty=True);sc=bpy.context.scene
def mat(c,r=.85,n=0):
    m=bpy.data.materials.new('m');m.use_nodes=True;p=m.node_tree.nodes['Principled BSDF'];p.inputs['Base Color'].default_value=(*c,1);p.inputs['Roughness'].default_value=r
    if n:
        t=m.node_tree;a=t.nodes.new('ShaderNodeTexNoise');a.inputs['Scale'].default_value=n;a.inputs['Detail'].default_value=8;b=t.nodes.new('ShaderNodeBump');b.inputs['Strength'].default_value=.7;b.inputs['Distance'].default_value=.03;t.links.new(a.outputs[0],b.inputs['Height']);t.links.new(b.outputs[0],p.inputs['Normal'])
        x=t.nodes.new('ShaderNodeMix');x.data_type='RGBA';x.inputs[6].default_value=(*[v*.55 for v in c],1);x.inputs[7].default_value=(*[min(1,v*1.25) for v in c],1);t.links.new(a.outputs[0],x.inputs[0]);t.links.new(x.outputs[2],p.inputs['Base Color'])
    return m
def limb(name,P,m):
    """a chain of points (x,y,z,radius), joined into one smooth shape"""
    b=bpy.data.metaballs.new(name);b.resolution=b.render_resolution=.028;b.threshold=.35;o=bpy.data.objects.new(name,b);sc.collection.objects.link(o)
    for p,q in zip(P,P[1:]):
        n=max(2,int(math.dist(p[:3],q[:3])/.025))
        for i in range(n+1):
            t=i/n;e=b.elements.new();e.co=[p[k]+(q[k]-p[k])*t for k in range(3)];e.radius=(p[3]+(q[3]-p[3])*t)*1.24
    b.materials.append(m)
ORG=mat((.72,.13,.02),.8,9);GRN=mat((.075,.085,.045),.9,12);SK=mat((.52,.30,.20),.6);BL=mat((.03,.03,.03),.6);WD=mat((.10,.045,.02),.4)
limb('torso',[(0,0,.98,.17),(0,.0,1.16,.17),(0,.01,1.36,.20),(0,.0,1.47,.13)],ORG);limb('sh',[(-.19,0,1.44,.085),(.19,0,1.44,.085)],ORG)
limb('la',[(-.21,0,1.43,.08),(-.29,-.03,1.17,.07),(-.10,-.24,1.10,.055)],ORG);limb('ra',[(.21,0,1.43,.08),(.31,-.02,1.17,.07),(.14,-.22,1.02,.055)],ORG)
limb('lh',[(-.09,-.26,1.10,.045),(-.05,-.27,1.11,.04)],SK);limb('rh',[(.13,-.24,1.02,.045),(.10,-.26,1.03,.04)],SK)
limb('ll',[(-.09,0,.95,.12),(-.11,-.03,.52,.085),(-.12,.02,.12,.07)],GRN);limb('rl',[(.09,0,.95,.12),(.13,-.04,.52,.085),(.16,.0,.12,.07)],GRN);limb('lb',[(-.12,.03,.07,.07),(-.13,-.13,.05,.055)],BL);limb('rb',[(.16,.02,.07,.07),(.18,-.14,.05,.055)],BL)
limb('head',[(0,.0,1.52,.06),(0,-.01,1.62,.075),(0,-.01,1.71,.095)],SK);limb('hat',[(0,.012,1.755,.105),(0,.012,1.80,.075)],ORG);limb('peak',[(-.04,-.11,1.755,.02),(.04,-.11,1.755,.02)],ORG)
limb('gun',[(.24,-.24,.90,.032),(.12,-.27,1.02,.026)],WD);from mathutils import Vector
a,b=Vector((.14,-.27,1.0)),Vector((-.42,-.30,1.44));bpy.ops.mesh.primitive_cylinder_add(radius=.014,depth=(b-a).length,location=(a+b)/2,rotation=(b-a).to_track_quat('Z','Y').to_euler());bpy.context.object.data.materials.append(BL)
for o in sc.objects:
    if o.type=='META':o.name=o.name+'_'  # separate families so they do not melt together
c=bpy.data.cameras.new('c');co=bpy.data.objects.new('c',c);sc.collection.objects.link(co);sc.camera=co;co.location=(1.6,-14,1.0);co.rotation_euler=(math.radians(90.2),0,math.radians(6.5));c.type='ORTHO';c.ortho_scale=2.0
s=bpy.data.lights.new('s','SUN');s.energy=3.6;s.color=(1,.88,.7);so=bpy.data.objects.new('s',s);sc.collection.objects.link(so);so.rotation_euler=(math.radians(52),0,math.radians(-50))
w=bpy.data.worlds.new('w');sc.world=w;w.use_nodes=True;w.node_tree.nodes['Background'].inputs[0].default_value=(.45,.52,.62,1);w.node_tree.nodes['Background'].inputs[1].default_value=.7
sc.render.engine='CYCLES';sc.cycles.samples=40;sc.cycles.use_denoising=True;sc.render.threads_mode='FIXED';sc.render.threads=2;sc.render.resolution_x=300;sc.render.resolution_y=600;sc.render.film_transparent=True;sc.view_settings.view_transform='AgX';sc.render.filepath=sys.argv[1];bpy.ops.render.render(write_still=True)
