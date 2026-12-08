"""Split inspected Meshy chests, add inner shells, export game FBXs and preview renders."""
import bpy,bmesh,json,math,sys,struct
from pathlib import Path
from mathutils import Vector
sys.path.insert(0,str(Path(__file__).resolve().parent))
from prepare_treasure_models import OUT,CONFIG,SOURCES,point

def extract_textures(name):
    source=next(SOURCES.glob('*'+CONFIG[name][0]+'*.glb'))
    with source.open('rb')as f:
        f.read(12);n,t=struct.unpack('<II',f.read(8));data=json.loads(f.read(n));n,t=struct.unpack('<II',f.read(8));blob=f.read(n)
    paths={}
    for kind,info in [('base_color',data['materials'][0]['pbrMetallicRoughness']['baseColorTexture']),('orm',data['materials'][0]['pbrMetallicRoughness']['metallicRoughnessTexture']),('normal',data['materials'][0]['normalTexture'])]:
        img=data['images'][data['textures'][info['index']]['source']];view=data['bufferViews'][img['bufferView']]
        path=OUT/(name+'_'+kind+('.jpg'if img['mimeType']=='image/jpeg'else'.png'))
        start=view.get('byteOffset',0);path.write_bytes(blob[start:start+view['byteLength']]);paths[kind]=str(path)
    return paths

def cut(obj,z,body):
    bm=bmesh.new();bm.from_mesh(obj.data)
    bmesh.ops.bisect_plane(bm,geom=list(bm.verts)+list(bm.edges)+list(bm.faces),dist=.000005,plane_co=(0,0,z),plane_no=(0,0,1),clear_outer=body,clear_inner=not body)
    bm.to_mesh(obj.data);bm.free();obj.data.update()
    add_liner(obj,z,body)

def add_liner(obj,z,body):
    # A smooth separate lining cannot punch through the ornamented Meshy exterior.
    pts=sorted(set((round(v.co.x,5),round(v.co.y,5))for v in obj.data.vertices if abs(v.co.z-z)<.0001))
    def cross(a,b,c):return (b[0]-a[0])*(c[1]-a[1])-(b[1]-a[1])*(c[0]-a[0])
    lower=[]
    for p in pts:
        while len(lower)>1 and cross(lower[-2],lower[-1],p)<=0:lower.pop()
        lower.append(p)
    upper=[]
    for p in reversed(pts):
        while len(upper)>1 and cross(upper[-2],upper[-1],p)<=0:upper.pop()
        upper.append(p)
    hull=lower[:-1]+upper[:-1];n=len(hull);assert n>=4,(obj.name,n)
    if body:
        vertices=[(x,y,z-.001)for x,y in hull]+[(x*.80,y*.80,z-.001)for x,y in hull]+[(x*.80,y*.80,.035)for x,y in hull]+[(0,0,.035)]
        faces=[]
        for i in range(n):
            j=(i+1)%n;faces.extend([(i,j,n+j,n+i),(n+i,n+j,2*n+j,2*n+i),(2*n+i,2*n+j,3*n)])
    else:
        vertices=[(x,y,z+.002)for x,y in hull]+[(0,0,z+.002)]
        faces=[((i+1)%n,i,n)for i in range(n)]
    data=bpy.data.meshes.new(obj.name+'_Lining');data.from_pydata(vertices,[],faces);data.materials.append(obj.data.materials[1]);data.update()
    liner=bpy.data.objects.new(obj.name+'_Lining',data);bpy.context.scene.collection.objects.link(liner)
    bpy.ops.object.select_all(action='DESELECT');obj.select_set(True);liner.select_set(True);bpy.context.view_layer.objects.active=obj;bpy.ops.object.join()

def cut_clasp(original):
    """Keep the item chest's central jewel/clasp whole and attached to the lid."""
    scene=bpy.context.scene
    clasp=original.copy();clasp.data=original.data.copy();scene.collection.objects.link(clasp);clasp.name='WholeClasp'
    bpy.ops.mesh.primitive_cube_add(size=1,location=(0,-.445,.36));tool=bpy.context.object;tool.name='ClaspCutTool';tool.dimensions=(.29,.13,.60)
    bpy.ops.object.transform_apply(location=False,rotation=False,scale=True)
    for mat in original.data.materials:tool.data.materials.append(mat)
    for face in tool.data.polygons:face.material_index=1
    for obj,operation in [(clasp,'INTERSECT'),(original,'DIFFERENCE')]:
        modifier=obj.modifiers.new('PreserveWholeGem','BOOLEAN');modifier.object=tool;modifier.operation=operation;modifier.solver='EXACT'
        bpy.context.view_layer.objects.active=obj;bpy.ops.object.modifier_apply(modifier=modifier.name)
    bpy.data.objects.remove(tool,do_unlink=True)
    return clasp

def clasp_backing(original,seam):
    """A textured wooden backing behind the movable latch, using the source's left wood panel."""
    verts=[];faces=[];uvs=[];source_uv=original.data.uv_layers.active
    for p in original.data.polygons:
        center=p.center
        if not(-.34<center.x<-.16 and center.y<-.33 and .04<center.z<seam):continue
        start=len(verts);coords=[]
        for loop in p.loop_indices:
            v=original.data.vertices[original.data.loops[loop].vertex_index].co
            verts.append(((v.x+.25)*1.9,v.y+.022,v.z));coords.append(tuple(source_uv.data[loop].uv))
        faces.append(tuple(range(start,len(verts))));uvs.append(coords)
    data=bpy.data.meshes.new('ClaspBacking');data.from_pydata(verts,[],faces);data.materials.append(original.data.materials[0]);data.update()
    uv=data.uv_layers.new(name='UVMap')
    for p,coords in zip(data.polygons,uvs):
        for loop,coord in zip(p.loop_indices,coords):uv.data[loop].uv=coord
    obj=bpy.data.objects.new('ClaspBacking',data);bpy.context.scene.collection.objects.link(obj);return obj

def save_render(name,suffix):
    bpy.context.scene.render.filepath=str(OUT/f'{name}_{suffix}.png');bpy.ops.render.render(write_still=True)

def export(obj,path):
    bpy.ops.object.select_all(action='DESELECT');obj.select_set(True);bpy.context.view_layer.objects.active=obj
    bpy.ops.export_scene.fbx(filepath=str(path),use_selection=True,object_types={'MESH'},apply_unit_scale=True,apply_scale_options='FBX_SCALE_UNITS',bake_anim=False,axis_forward='-Y',axis_up='Z',use_mesh_modifiers=True,path_mode='STRIP')

def split(name,fraction):
    bpy.ops.wm.open_mainfile(filepath=str(OUT/f'{name}_prepared.blend'))
    scene=bpy.context.scene;scene.unit_settings.system='METRIC';scene.unit_settings.scale_length=1
    original=bpy.data.objects[name];height=max(v.co.z for v in original.data.vertices);seam=height*fraction
    # glTF UV seams duplicate vertices. Weld geometry while retaining per-loop UVs before booleans/shells.
    bm=bmesh.new();bm.from_mesh(original.data)
    bmesh.ops.remove_doubles(bm,verts=list(bm.verts),dist=.00001)
    bm.to_mesh(original.data);bm.free()
    original.data.normals_split_custom_set([(0,0,0)]*len(original.data.loops))
    bpy.context.view_layer.objects.active=original
    dec=original.modifiers.new('FinalGameBudget','DECIMATE');dec.ratio=min(1,20000/len(original.data.polygons));dec.use_collapse_triangulate=True
    bpy.ops.object.modifier_apply(modifier=dec.name)
    inside=bpy.data.materials.new(f'M_{name}_Interior');inside.use_nodes=True
    colors={'Recipe':(.17,.11,.045),'Items':(.1,.026,.012),'Growth':(.035,.02,.08)}
    bsdf=inside.node_tree.nodes.get('Principled BSDF');bsdf.inputs['Base Color'].default_value=(*colors[name],1);bsdf.inputs['Metallic'].default_value=.12;bsdf.inputs['Roughness'].default_value=.52
    original.data.materials.append(inside)
    backing=clasp_backing(original,seam)if name=='Items'else None
    clasp=cut_clasp(original)if name=='Items'else None
    lid=original.copy();lid.data=original.data.copy();scene.collection.objects.link(lid)
    body=original;body.name=f'{name}_Body';lid.name=f'{name}_Lid'
    cut(body,seam,True);cut(lid,seam,False)
    if backing:
        bpy.ops.object.select_all(action='DESELECT');body.select_set(True);backing.select_set(True);bpy.context.view_layer.objects.active=body;bpy.ops.object.join()
    if clasp:
        bpy.ops.object.select_all(action='DESELECT');lid.select_set(True);clasp.select_set(True);bpy.context.view_layer.objects.active=lid;bpy.ops.object.join()
    back=max(v.co.y for v in lid.data.vertices if abs(v.co.z-seam)<.035)-.015
    hinge=Vector((0,back,seam))
    # Both FBXs retain the common chest-bottom origin. Runtime hinge compensation preserves their closed fit.
    body_path=OUT/f'{name}_Body.fbx';lid_path=OUT/f'{name}_Lid.fbx'
    export(body,body_path);export(lid,lid_path)
    camera=scene.camera;camera.location=(1.7,-2.5,1.65);point(camera,(0,0,height*.52));camera.data.ortho_scale=1.5
    save_render(name,'closed')
    for v in lid.data.vertices:v.co-=hinge
    lid.location=hinge;lid.rotation_mode='XYZ';lid.rotation_euler.x=math.radians(-105)
    bpy.context.view_layer.update()
    camera.location=(1.7,-2.5,1.8);point(camera,(0,0,.62));camera.data.ortho_scale=1.75
    save_render(name,'open')
    # UE FBX import preserves X and reverses Y; rotations use explicit named axes.
    record={'body':str(body_path),'lid':str(lid_path),'hinge':[0,-back*100,seam*100],'rotation':{'pitch':0,'yaw':0,'roll':-105},'glow':[0,0,seam*100-12],
        'width_cm':100,'seam_fraction':fraction,'height_cm':height*100,'faces':len(body.data.polygons)+len(lid.data.polygons),
        'materials':{f'M_{name}_0':extract_textures(name),f'M_{name}_Interior':dict(color=colors[name],roughness=.52,metallic=.12)}}
    (OUT/f'{name}_export.json').write_text(json.dumps(record,indent=2),encoding='utf-8')
    bpy.ops.wm.save_as_mainfile(filepath=str(OUT/f'{name}_open.blend'))
    print('TREASURE_SPLIT_COMPLETE '+name,flush=True)

if __name__=='__main__':
    selected=sys.argv[sys.argv.index('--')+1:]if '--'in sys.argv else list(CONFIG)
    for value in selected:
        parts=value.split(':');name=parts[0];split(name,float(parts[1])if len(parts)>1 else CONFIG[name][1])
    records={n:json.loads((OUT/f'{n}_export.json').read_text())for n in CONFIG if (OUT/f'{n}_export.json').exists()}
    if len(records)==3:(OUT/'Prepared.json').write_text(json.dumps(records,indent=2),encoding='utf-8')
