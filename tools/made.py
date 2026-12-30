"""Pictures of mince and sausages for the shop: python tools/made.py mince|sausage out.png   (Blender's bpy)"""
import bpy,sys,math,random
from mathutils import Vector
random.seed(4);bpy.ops.wm.read_factory_settings(use_empty=True);sc=bpy.context.scene;what=sys.argv[1];R=random.random
def mat(lean,fat,scale,cov,rough):
    m=bpy.data.materials.new('m');m.use_nodes=True;n=m.node_tree;b=n.nodes['Principled BSDF'];t=n.nodes.new('ShaderNodeTexNoise');t.inputs['Scale'].default_value=scale;t.inputs['Detail'].default_value=6;t.inputs['Roughness'].default_value=.65;g=n.nodes.new('ShaderNodeNewGeometry');n.links.new(g.outputs['Position'],t.inputs['Vector'])
    r=n.nodes.new('ShaderNodeValToRGB');r.color_ramp.elements[0].position=1-cov-.05;r.color_ramp.elements[1].position=1-cov+.05;r.color_ramp.elements[0].color=(*lean,1);r.color_ramp.elements[1].color=(*fat,1);n.links.new(t.outputs[0],r.inputs[0]);n.links.new(r.outputs[0],b.inputs['Base Color']);b.inputs['Roughness'].default_value=rough;b.inputs['Subsurface Weight'].default_value=.25;b.inputs['Subsurface Radius'].default_value=(.25,.08,.05);b.inputs['Subsurface Scale'].default_value=.12
    u=n.nodes.new('ShaderNodeBump');u.inputs['Strength'].default_value=.35;u.inputs['Distance'].default_value=.02;n.links.new(t.outputs[0],u.inputs['Height']);n.links.new(u.outputs[0],b.inputs['Normal']);return m
def tube(P,rad,m,radii=None):
    c=bpy.data.curves.new('c','CURVE');c.dimensions='3D';c.bevel_depth=rad;c.bevel_resolution=5;c.resolution_u=5;c.use_fill_caps=True;s=c.splines.new('NURBS');s.points.add(len(P)-1);s.use_endpoint_u=True;s.order_u=4
    for i,(q,p) in enumerate(zip(s.points,P)):q.co=(*p,1);q.radius=radii[i] if radii else 1
    o=bpy.data.objects.new('c',c);c.materials.append(m);sc.collection.objects.link(o)
if what=='mince':
    ms=[mat((.34+.1*k,.035+.012*k,.03+.01*k),(.72,.46,.40),9,.33+.05*k,.34) for k in range(3)]
    for k in range(560):
        a=R()*6.283;r=math.sqrt(R())*2.5;h=max(0,1.35*(1-(r/2.6)**2))*(.35+.65*R()**.35);x,y=math.cos(a)*r*1.25,math.sin(a)*r*.9;d=R()*6.283;c=(R()-.5)*2.4;P=[]
        for i in range(8):P.append((x,y,.1+max(0,h+(R()-.5)*.12)));d+=c*.28+(R()-.5)*.5;x+=math.cos(d)*.17;y+=math.sin(d)*.17;h=min(h,1.4*max(0,1-(x/3.4)**2-(y/2.5)**2))
        tube(P,.105+.02*R(),ms[k%3])
else:
    ms=[mat((.40,.085,.06),(.66,.36,.28),3.6,.42,.24),mat((.36,.07,.05),(.62,.32,.25),3.8,.40,.24)]
    for k in range(6):
        y=-1.75+k*.70;b=.18*math.sin(k*2.1);P=[];n=13
        for i in range(n):t=i/(n-1);P.append((-2.1+4.2*t+b,y+.16*math.sin(t*3.14+k*.4)*(1 if k%2 else .6),.36+.02*math.sin(t*5+k)))
        tube(P,.34,ms[k%2],[.14,.55,.88,1,1.02,1,.98,1,1.03,1,.88,.55,.14])
        if k<5:e=P[-1] if k%2==0 else P[0];q=1 if k%2==0 else -1;tube([e,(e[0]+.18*q,e[1]+.12,.3),(e[0]+.2*q,e[1]+.5,.3),(e[0]+.02*q,e[1]+.70,.34)],.055,ms[0])
c=bpy.data.cameras.new('c');c.type='ORTHO';c.ortho_scale=7.6 if what=='mince' else 6.2;o=bpy.data.objects.new('c',c);sc.collection.objects.link(o);sc.camera=o;o.location=(0,-9,15);o.rotation_euler=(Vector((0,0,.3))-o.location).to_track_quat('-Z','Y').to_euler()
for p,e,s,k in(((-6,4,9),1100,3,(1,.96,.9)),((7,-2,6),300,5,(.85,.92,1)),((0,9,5),350,3,(1,1,1))):
    l=bpy.data.lights.new('l','AREA');l.energy=e;l.size=s;l.color=k;q=bpy.data.objects.new('l',l);q.location=p;q.rotation_euler=(-q.location).to_track_quat('-Z','Y').to_euler();sc.collection.objects.link(q)
w=bpy.data.worlds.new('w');sc.world=w;w.use_nodes=True;w.node_tree.nodes['Background'].inputs[0].default_value=(.5,.5,.52,1);w.node_tree.nodes['Background'].inputs[1].default_value=.35
sc.render.engine='CYCLES';sc.cycles.samples=24;sc.cycles.use_denoising=True;sc.render.film_transparent=True;sc.render.image_settings.color_mode='RGBA';sc.render.resolution_x=800;sc.render.resolution_y=600;sc.view_settings.view_transform='AgX';sc.view_settings.look='AgX - Medium High Contrast';sc.view_settings.exposure=.2;sc.render.filepath=sys.argv[2];bpy.ops.render.render(write_still=True)
