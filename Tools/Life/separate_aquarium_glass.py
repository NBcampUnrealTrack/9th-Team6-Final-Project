"""Keep the textured Meshy woodwork and export replacement glass as its own mesh."""
import bpy
import bmesh
from mathutils import Vector
from pathlib import Path
import sys

source = Path(sys.argv[sys.argv.index('--')+1])
output = source.parent
bpy.ops.wm.read_factory_settings(use_empty=True)
bpy.ops.import_scene.gltf(filepath=str(source))
objects = [obj for obj in bpy.context.scene.objects if obj.type == 'MESH']
assert len(objects) == 1, len(objects)
base = objects[0]
bpy.context.view_layer.objects.active = base
bpy.ops.object.select_all(action='DESELECT')
base.select_set(True)
bpy.ops.object.transform_apply(location=True, rotation=True, scale=True)
mins = Vector(tuple(min(vertex.co[axis] for vertex in base.data.vertices) for axis in range(3)))
maxs = Vector(tuple(max(vertex.co[axis] for vertex in base.data.vertices) for axis in range(3)))
center = (mins+maxs)*.5
height = maxs.z-mins.z
cut = mins.z+height*.32
editing = bmesh.new()
editing.from_mesh(base.data)
bmesh.ops.bisect_plane(editing, geom=list(editing.verts)+list(editing.edges)+list(editing.faces),
    dist=0.0001,plane_co=(0,0,cut),plane_no=(0,0,1),clear_outer=True)
assert editing.faces
for vertex in editing.verts:
    vertex.co -= Vector((center.x,center.y,mins.z))
editing.to_mesh(base.data)
editing.free()
base.name = 'SM_OakAquarium_Base'
bpy.ops.export_scene.gltf(filepath=str(output/'OakAquariumBase.glb'),export_format='GLB',use_selection=True)

glass = []
glass_material = bpy.data.materials.new('AquariumGlass')
glass_material.diffuse_color = (.58,.82,.91,.14)
glass_material.use_nodes = True
principled = glass_material.node_tree.nodes.get('Principled BSDF')
principled.inputs['Base Color'].default_value = (.58,.82,.91,1)
principled.inputs['Roughness'].default_value = .12
principled.inputs['Alpha'].default_value = .14
width, depth = (maxs.x-mins.x)*.89,(maxs.y-mins.y)*.87
bottom = (cut-mins.z)*.94
glass_height = height-bottom

def pane(label,location,scale):
    bpy.ops.mesh.primitive_cube_add(size=1,location=location)
    obj = bpy.context.object
    obj.name = label
    obj.scale = scale
    obj.data.materials.append(glass_material)
    bpy.ops.object.transform_apply(location=False,rotation=False,scale=True)
    bevel = obj.modifiers.new('Polished edges','BEVEL')
    bevel.width = .003
    bevel.segments = 4
    bpy.ops.object.modifier_apply(modifier=bevel.name)
    glass.append(obj)

z = bottom+glass_height*.5
for side in (-1,1):
    pane('GlassFrontBack',(0,side*depth*.5,z),(width,.012,glass_height))
    pane('GlassSides',(side*width*.5,0,z),(.012,depth,glass_height))
bpy.ops.object.select_all(action='DESELECT')
for obj in glass:
    obj.select_set(True)
bpy.context.view_layer.objects.active = glass[0]
bpy.ops.object.join()
bpy.ops.object.transform_apply(location=True,rotation=True,scale=True)
bpy.context.object.name = 'SM_OakAquarium_Glass'
bpy.ops.export_scene.gltf(filepath=str(output/'OakAquariumGlass.glb'),export_format='GLB',use_selection=True)
print('Aquarium dimensions',width,depth,bottom,glass_height,flush=True)
