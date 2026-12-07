"""Blender-only preparation of the three supplied Meshy GLBs; originals stay untouched."""
import bpy, json, math, sys
from pathlib import Path
from mathutils import Vector

OUT=Path('K:/CLASS/ProjectWorkBackups/StoryResidentsSkills_20261207/TreasureRecipes/Models')
SOURCES=Path('K:/box3')
CONFIG={'Recipe':('Recipe_Chest',.77), 'Items':('Item_Chest',.59), 'Growth':('Tome_of_Growth_Chest',.62)}

def point(obj, target):
    obj.rotation_euler=(Vector(target)-obj.location).to_track_quat('-Z','Y').to_euler()

def render_setup():
    s=bpy.context.scene;s.render.engine='CYCLES';s.cycles.samples=24;s.cycles.use_denoising=True
    s.render.resolution_x=900;s.render.resolution_y=900;s.render.resolution_percentage=100
    s.render.image_settings.file_format='PNG';s.render.film_transparent=False
    if not s.world:s.world=bpy.data.worlds.new('ChestReviewWorld')
    s.world.color=(.12,.12,.12)
    s.world.use_nodes=True;s.world.node_tree.nodes['Background'].inputs[0].default_value=(.11,.14,.19,1)
    s.world.node_tree.nodes['Background'].inputs[1].default_value=.45
    s.view_settings.view_transform='AgX'
    for name,loc,power,size in [('Key',(-2,-3,4),700,3),('Fill',(3,-1,2),450,2),('Rim',(0,3,3),800,2)]:
        light=bpy.data.lights.new(name,'AREA');light.energy=power;light.shape='DISK';light.size=size
        o=bpy.data.objects.new(name,light);s.collection.objects.link(o);o.location=loc;point(o,(0,0,.4))
    camera=bpy.data.cameras.new('ReviewCamera');c=bpy.data.objects.new('ReviewCamera',camera);s.collection.objects.link(c)
    camera.type='ORTHO';camera.ortho_scale=1.5;s.camera=c
    return c

def render(name, view, camera, target_z=.4):
    camera.location={'front':(0,-3,target_z),'angle':(1.7,-2.5,1.6),'back':(0,3,target_z)}[view]
    point(camera,(0,0,target_z));bpy.context.scene.render.filepath=str(OUT/f'{name}_{view}.png')
    bpy.ops.render.render(write_still=True)

def inspect(name):
    bpy.ops.wm.read_factory_settings(use_empty=True)
    source=next(SOURCES.glob('*'+CONFIG[name][0]+'*.glb'))
    bpy.ops.import_scene.gltf(filepath=str(source))
    objs=[o for o in bpy.context.scene.objects if o.type=='MESH'];assert len(objs)==1
    obj=objs[0];obj.name=name
    bpy.context.view_layer.objects.active=obj;obj.select_set(True)
    bpy.ops.object.transform_apply(location=False,rotation=True,scale=True)
    bounds=[obj.matrix_world@Vector(v)for v in obj.bound_box];low=Vector([min(v[i]for v in bounds)for i in range(3)]);high=Vector([max(v[i]for v in bounds)for i in range(3)])
    width=high.x-low.x;center=(low+high)*.5
    for v in obj.data.vertices:v.co=(v.co-Vector((center.x,center.y,low.z)))/width
    obj.location=(0,0,0)
    original=len(obj.data.polygons)
    dec=obj.modifiers.new('GameMesh','DECIMATE');dec.ratio=min(1,60000/original);dec.use_collapse_triangulate=True
    bpy.ops.object.modifier_apply(modifier=dec.name)
    obj.data.update()
    OUT.mkdir(parents=True,exist_ok=True)
    for i,mat in enumerate(obj.data.materials):mat.name=f'M_{name}_{i}'
    for img in bpy.data.images:
        if img.source=='FILE' and img.size[0]>0:
            img.filepath_raw=str(OUT/f'{name}_{img.name}.png');img.file_format='PNG';img.save();img.pack()
    camera=render_setup()
    bpy.ops.wm.save_as_mainfile(filepath=str(OUT/f'{name}_prepared.blend'))
    render(name,'front',camera);render(name,'angle',camera);render(name,'back',camera)
    report={'source':str(source),'original_faces':original,'faces':len(obj.data.polygons),'bounds':[list(v)for v in obj.bound_box]}
    (OUT/f'{name}_inspect.json').write_text(json.dumps(report,indent=2),encoding='utf-8')
    print('TREASURE_INSPECT_COMPLETE '+name,flush=True)

if __name__=='__main__':
    selected=sys.argv[sys.argv.index('--')+1:]if '--'in sys.argv else list(CONFIG)
    for name in selected:inspect(name)
