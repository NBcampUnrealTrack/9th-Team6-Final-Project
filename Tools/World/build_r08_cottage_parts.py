"""Build the R8 cottage as editable Blender/Unreal modules in its original footprint."""

import json
from pathlib import Path
import random

import bmesh
import bpy
import numpy as np
from mathutils import Matrix, Vector

ROOT = Path(__file__).resolve().parents[2]
SOURCE = ROOT/'Saved/R08HouseConcepts/MeshyHouse/R08_GrasslandCottage.glb'
OUT = ROOT/'Saved/R08HouseConcepts/ModularCottage'
OUT.mkdir(parents=True,exist_ok=True)
rng = random.Random(806)
parts = {}


def v(x,y,z):
    return Vector((x/100,-y/100,z/100))


def textured(name, rgb, roughness, pattern):
    material=bpy.data.materials.new('M_R08_'+name)
    material.use_nodes=True
    material.diffuse_color=(*rgb,1)
    nodes=material.node_tree.nodes
    shader=nodes.get('Principled BSDF')
    shader.inputs['Roughness'].default_value=roughness
    if pattern=='iron':
        shader.inputs['Metallic'].default_value=.58
    seed=sum(map(ord,name))
    noise=np.random.default_rng(seed)
    resolution=512
    x,y=np.meshgrid(np.linspace(0,1,resolution,endpoint=False,dtype=np.float32),
                    np.linspace(0,1,resolution,endpoint=False,dtype=np.float32))
    def waves(harmonics):
        return sum(strength*np.sin(2*np.pi*(freq_x*x+freq_y*y)+noise.random()*6.28)
                   for freq_x,freq_y,strength in harmonics)
    def mottling(grid_size):
        base=noise.random((grid_size,grid_size),dtype=np.float32)*2-1
        ux,uy=x*grid_size,y*grid_size
        ix,iy=ux.astype(np.int32),uy.astype(np.int32)
        fx,fy=ux-ix,uy-iy
        fx=fx*fx*(3-2*fx)
        fy=fy*fy*(3-2*fy)
        east,north=(ix+1)%grid_size,(iy+1)%grid_size
        return ((base[iy,ix]*(1-fx)+base[iy,east]*fx)*(1-fy)
                +(base[north,ix]*(1-fx)+base[north,east]*fx)*fy)
    if pattern=='wood':
        graining=(x+.023*waves([(1,1,.6),(3,2,.3),(5,1,.12)]))*28
        bands=.058*np.sin(graining*2*np.pi)+.044*np.sin(graining*5.1)+waves([(4,1,.055),(17,3,.024),(51,2,.017)])
        height=bands*.04
    else:
        bands=mottling(5)*.045+mottling(16)*.032+mottling(55)*.018+noise.normal(0,.014,(resolution,resolution))
        height=bands*(.075 if pattern in ('stone','plaster') else .035)
    rgba=np.ones((resolution,resolution,4),dtype=np.float32)
    rgba[:,:,:3]=np.clip(np.array(rgb,dtype=np.float32)*(1+bands[:,:,None]*1.7),0.002,.92)
    tile=bpy.data.images.new('T_R08_'+name+'_Color',resolution,resolution,alpha=False)
    tile.pixels.foreach_set(rgba.ravel())
    tile.pack()
    color=nodes.new('ShaderNodeTexImage')
    color.image=tile
    material.node_tree.links.new(color.outputs['Color'],shader.inputs['Base Color'])
    if pattern!='iron':
        dx=(np.roll(height,1,1)-np.roll(height,-1,1))*4
        dy=(np.roll(height,1,0)-np.roll(height,-1,0))*4
        normal=np.stack((dx,dy,np.ones_like(dx)),axis=-1)
        normal/=np.linalg.norm(normal,axis=-1,keepdims=True)
        rgba[:,:,:3]=normal*.5+.5
        tile=bpy.data.images.new('T_R08_'+name+'_Normal',resolution,resolution,alpha=False)
        tile.colorspace_settings.name='Non-Color'
        tile.pixels.foreach_set(rgba.ravel())
        tile.pack()
        normal_map=nodes.new('ShaderNodeNormalMap')
        normal_texture=nodes.new('ShaderNodeTexImage')
        normal_texture.image=tile
        material.node_tree.links.new(normal_texture.outputs['Color'],normal_map.inputs['Color'])
        material.node_tree.links.new(normal_map.outputs['Normal'],shader.inputs['Normal'])
    return material


def make_mesh(group, coords, faces, material, bevel=0, grain='z'):
    obj_mesh=bpy.data.meshes.new(group)
    obj_mesh.from_pydata([v(*p) for p in coords],[],faces)
    obj_mesh.update()
    mesh_obj=bpy.data.objects.new(group,obj_mesh)
    bpy.context.collection.objects.link(mesh_obj)
    if bevel:
        bm=bmesh.new()
        bm.from_mesh(obj_mesh)
        bmesh.ops.bevel(bm,geom=list(bm.edges),offset=bevel/100,segments=2,affect='EDGES',clamp_overlap=True)
        bm.to_mesh(obj_mesh)
        bm.free()
    obj_mesh.materials.append(material)
    uv=obj_mesh.uv_layers.new(name='UVMap')
    for poly in obj_mesh.polygons:
        direction=max(range(3),key=lambda axis:abs(poly.normal[axis]))
        # Grain follows the long axis on visible timber faces.
        if direction==2:
            axes=(1,0) if grain=='x' else (0,1)
        elif direction==1:
            axes=(2,0) if grain=='x' else (0,2)
        else:
            axes=(2,1) if grain=='y' else (1,2)
        for loop in poly.loop_indices:
            pos=obj_mesh.vertices[obj_mesh.loops[loop].vertex_index].co
            uv.data[loop].uv=(pos[axes[0]]*.85,pos[axes[1]]*.85)
    parts.setdefault(group,[]).append(mesh_obj)
    return mesh_obj


def box(group, material, x0,x1,y0,y1,z0,z1, bevel=1, grain='z'):
    if min(x1-x0,y1-y0,z1-z0)<=.01:
        return
    coords=[(x0,y0,z0),(x1,y0,z0),(x1,y1,z0),(x0,y1,z0),
            (x0,y0,z1),(x1,y0,z1),(x1,y1,z1),(x0,y1,z1)]
    faces=((0,1,2,3),(4,7,6,5),(0,4,5,1),(1,5,6,2),(2,6,7,3),(3,7,4,0))
    make_mesh(group,coords,faces,material,bevel,grain)


def wall(group, plane, extent, thickness, vertical, openings=()):
    start,end=extent
    low,high=vertical
    edges=sorted({start,end,*(point for opening in openings for point in opening[:2])})
    for a,b in zip(edges,edges[1:]):
        clipped=next((entry for entry in openings if entry[0]<=a and b<=entry[1]),None)
        ranges=[(low,high)] if clipped is None else [(low,clipped[2]),(clipped[3],high)]
        for bottom,top in ranges:
            render=plaster if plane in ('front','east','west','back') else lime
            corners=(a,b,*thickness) if plane in ('front','back') else (*thickness,a,b)
            box(group,render,*corners,bottom,top,bevel=0)


def gable(group, x0,x1):
    profile=[(-252,267),(255,267),(255,331),(24,504),(-252,307)]
    coords=[(x,y,z) for x in (x0,x1) for y,z in profile]
    n=len(profile)
    faces=[tuple(reversed(range(n))),tuple(range(n,n*2))]
    faces+= [(i,(i+1)%n,(i+1)%n+n,i+n) for i in range(n)]
    make_mesh(group,coords,faces,plaster,1)


def window(group, side, center, plane, low, high, width):
    opening=(center-width/2,center+width/2)
    def strip(material,a,b,z0,z1,projection,depth, bevel=1.2):
        direction=1 if side in ('front','east') else -1
        normal=sorted((plane+direction*(projection-depth),plane+direction*projection))
        extent=(a,b,*normal) if side in ('front','back') else (*normal,a,b)
        box(group,material,*extent,z0,z1,bevel, 'x' if side in ('front','back') else 'y')
    left,right=opening
    for a,b in ((left-9,left+3),(right-3,right+9)):
        strip(oak,a,b,low-5,high+8,5,35)
    strip(oak,left-9,right+9,high-2,high+10,5,35)
    strip(stone,left-13,right+13,low-8,low+2,14,43,2.1)
    strip(light_wood,center-3,center+3,low+2,high-1,-8,7)
    strip(light_wood,left+3,right-3,(low+high)/2-2,(low+high)/2+3,-8,7)
    if side in ('front','east'):
        for pivot, sign in ((left,-1),(right,1)):
            ends=sorted((pivot+sign*6,pivot+sign*40))
            for i in range(3):
                a=ends[0]+i*11.3
                strip([dark_wood,oak,oak][i],a,a+11.1,low+1,high+1,12,4,.65)
            for z in (low+15,high-18):
                strip(iron,ends[0]+1,ends[1]-1,z,z+4,14,2,.45)


bpy.ops.wm.read_factory_settings(use_empty=True)
bpy.ops.import_scene.gltf(filepath=str(SOURCE))
source=next(o for o in bpy.context.scene.objects if o.type=='MESH')
bpy.context.view_layer.objects.active=source
source.select_set(True)
bpy.ops.object.transform_apply(location=True,rotation=True,scale=True)

def roof_part(name, cuts):
    mesh=source.data.copy()
    bm=bmesh.new()
    bm.from_mesh(mesh)
    for point,normal,clear_inner,clear_outer in cuts:
        bmesh.ops.bisect_plane(bm,geom=list(bm.verts)+list(bm.edges)+list(bm.faces),dist=.00005,
            plane_co=point,plane_no=normal,clear_inner=clear_inner,clear_outer=clear_outer)
    bm.to_mesh(mesh)
    bm.free()
    chunk=bpy.data.objects.new(name,mesh)
    bpy.context.collection.objects.link(chunk)
    assert len(mesh.polygons)>900,name
    parts[name]=[chunk]

roof_part('ThatchFront',[((0,0,5.37),(0,-.865,1),True,False),((0,-.43,0),(0,1,0),False,True)])
roof_part('ThatchBack',[((0,0,5.07),(0,.81,1),True,False),((0,-.06,0),(0,1,0),True,False)])
roof_part('ThatchRidge',[((0,0,4.99),(0,0,1),True,False),((0,-.43,0),(0,1,0),True,False),((0,-.06,0),(0,1,0),False,True)])
bpy.data.objects.remove(source,do_unlink=True)

plaster=textured('LimePlaster',(.76,.68,.51),.87,'plaster')
lime=textured('InteriorLime',(.70,.61,.45),.88,'plaster')
mortar=textured('Mortar',(.22,.16,.11),.94,'stone')
clay=[textured('Stone'+str(i),tone,.91,'stone') for i,tone in enumerate(((.48,.25,.13),(.56,.32,.19),(.52,.28,.18),(.37,.22,.14)))]
stone=textured('SillStone',(.54,.42,.27),.9,'stone')
oak=textured('WeatheredOak',(.29,.15,.065),.84,'wood')
dark_wood=textured('EndGrainOak',(.185,.083,.035),.89,'wood')
light_wood=textured('Honeyboard',(.46,.277,.13),.83,'wood')
iron=textured('WroughtIron',(.072,.057,.043),.69,'iron')

box('FoundationMortar',mortar,-265,272,-265,266,-26,6,2)
for x0,x1 in ((-266,-239),(238,270)):
    box('FoundationMortar',mortar,x0,x1,-264,266,5,47,1)
box('FoundationMortar',mortar,-266,270,-264,-231,5,47,1)
for x0,x1 in ((-265,62),(193,270)):
    box('FoundationMortar',mortar,x0,x1,229,266,5,47,1)
for index in range(3):
    height=-20+index*23
    for side,y in (('Front',265),('Back',-262)):
        boundaries=[-267]+[round(-268+j*59+(7 if index%2 else -3)+rng.uniform(-6,6),1) for j in range(1,9)]+[273]
        for a,b in zip(boundaries,boundaries[1:]):
            if side=='Front' and b>62 and a<193:
                extents=[(a,min(b,62)),(max(a,193),b)]
            else:
                extents=[(a,b)]
            for l,r in extents:
                box('StonePlinth'+side,rng.choice(clay),l+.8,r-.8,y-3,y+3+rng.uniform(1,3),height,height+22,2.2,'x')
    for side,x in (('West',-263),('East',269)):
        boundaries=[-267]+[round(-268+j*57+(5 if index%2 else 0)+rng.uniform(-7,7),1) for j in range(1,9)]+[267]
        for a,b in zip(boundaries,boundaries[1:]):
            box('StonePlinth'+side,rng.choice(clay),x-4,x+5,a+.8,b-.8,height,height+22,2.1,'y')

# The door clearance and the flat 12 cm finished floor match the existing house BP.
entry=(66,189,10,251)
front_window=(-194,-93,118,222)
east_window=(-116,-29,122,217)
back_window=(32,132,125,214)
wall('FrontWall','front',(-262,270),(231,260),(12,295),(front_window,entry))
wall('BackWall','back',(-262,270),(-262,-230),(12,288),(back_window,))
wall('WestWall','west',(-231,231),(-260,-232),(12,287))
wall('EastWall','east',(-231,231),(237,267),(12,287),(east_window,))
gable('WestGable',-260,-234)
gable('EastGable',239,266)

for x in (-260.,262.):
    for y in (-255.,252.):
        for i in range(6):
            z=44+i*38
            width=(20 if i%2 else 16)
            box('StoneQuoins',rng.choice(clay),x-width,x+width,y-width*.7,y+width*.7,z,z+37,2.4, 'z')

for y in (-258,254):
    box('EaveBeams',dark_wood,-282,286,y-13,y+14,269,291,2,'x')
    for x in range(-234,240,52):
        box('ExposedRafterEnds',oak,x-5,x+5,y-37,y+37,274,286+rng.uniform(0,4),.9,'y')
for x in (-263,267):
    box('GableTieBeams',oak,x-10,x+10,-273,270,272,287,1.4,'y')

window('FrontWindow','front',-143.5,262,118,222,101)
window('EastWindow','east',-72.5,267,122,217,87)
window('RearWindow','back',82,-261,125,214,100)
for x in (60,195):
    box('EntryJamb',oak,x-7,x+7,224,274,10,254,2)
box('EntryLintel',oak,49,208,223,275,245,266,2.7,'x')
box('EntryLintel',light_wood,56,201,273,278,260,264,.8,'x')
box('Threshold',stone,59,196,220,296,-4,13,3.3,'y')

plank_colors=(light_wood,light_wood,oak)
for i,y in enumerate(range(-229,231,22)):
    seam=-76+(i*123)%176
    for a,b in ((-235,seam),(seam,240)):
        box('InteriorFloor',plank_colors[(i+(a==-235))%3],a+.4,b-.4,y+.35,min(y+21.7,230),6,12,.45,'x')
for i,y in enumerate(range(-231,232,27)):
    box('CeilingBoards',oak if i%4 else dark_wood,-235,245,y+.2,min(y+26.7,231),279,291,.42,'x')
for y in (-176,-76,24,125,213):
    box('CeilingJoists',dark_wood,-238,247,y-6,y+6,261,284,1.3,'x')
for x in (-230,237):
    box('InteriorSkirting',oak,x-4,x+4,-230,228,12,27,.8,'y')
for x0,x1,y in ((-234,240,-228),(-234,65.5,231),(189.5,240,231)):
    box('InteriorSkirting',oak,x0,x1,y-4,y+4,12,27,.8,'x')
for x in (-224,231):
    for y in (-221,224):
        box('InteriorPosts',oak,x-7,x+7,y-7,y+7,12,276,1.8)

# Local origin of the separately swinging, 120 × 235 cm door leaf is its hinge.
for i in range(6):
    left=i*20+.18 if i else 0
    right=(i+1)*20-.18 if i<5 else 120
    box('DoorLeaf',light_wood if i%3 else oak,left,right,-3.5,3.5,5,240,1.3)
for offset in (-1,1):
    for z in (29,125,211):
        y=offset*4.8
        box('DoorLeaf',oak,1,119,y-1.65,y+1.65,z,z+12,1,'x')
    for z in (44,202):
        y=offset*6.6
        box('DoorLeaf',iron,0,45,y-1.2,y+1.2,z,z+5,1,'x')
    y=offset*8
    box('DoorLeaf',iron,99,107,y-1.8,y+1.8,112,131,1)
    box('DoorLeaf',iron,91,107,y-2.2,y+2.2,119,124,1,'x')

for j in range(3):
    for i in range(3-j):
        x=78+i*50+(j*22)+rng.uniform(-5,3)
        y=300+j*39+rng.uniform(-3,5)
        box('EntryFlagstones',stone if i%2 else clay[1],x-20,x+20,y-13,y+14,1,9+rng.uniform(-1,2),4,'x')

assembly={}
for name, members in parts.items():
    bpy.ops.object.select_all(action='DESELECT')
    for obj in members:
        obj.select_set(True)
    bpy.context.view_layer.objects.active=members[0]
    bpy.ops.object.join()
    obj=bpy.context.object
    mesh=obj.data
    obj.name=mesh.name='SM_R08_'+name
    low=Vector(min(p.co[i] for p in mesh.vertices) for i in range(3))
    high=Vector(max(p.co[i] for p in mesh.vertices) for i in range(3))
    origin=(low+high)*.5
    origin.z=low.z
    if name=='DoorLeaf':
        origin=Vector()
    mesh.transform(Matrix.Translation(-origin))
    assembly[name]={'asset':obj.name,'position':[round(origin.x*100,4),round(-origin.y*100,4),round(origin.z*100,4)],
                    'size':[round(n*100,3) for n in high-low],'faces':len(mesh.polygons)}

bpy.ops.object.select_all(action='SELECT')
bpy.ops.export_scene.gltf(filepath=str(OUT/'R08_ModularCottage.glb'),use_selection=True,
                         export_materials='EXPORT',export_image_format='AUTO')
(OUT/'assembly.json').write_text(json.dumps(assembly,indent=2),encoding='utf-8')
print(f'R08_MODULAR_BUILD {len(assembly)} separate assets, {sum(row["faces"] for row in assembly.values())} source faces')
