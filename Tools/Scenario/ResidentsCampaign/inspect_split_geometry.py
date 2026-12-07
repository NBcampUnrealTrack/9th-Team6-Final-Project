import bpy,json
from pathlib import Path
from mathutils import Vector
OUT=Path('K:/CLASS/ProjectWorkBackups/StoryResidentsSkills_20261207/TreasureRecipes/Models')
bpy.ops.wm.open_mainfile(filepath=str(OUT/'Items_open.blend'))
report=[]
for o in bpy.context.scene.objects:
    if o.type!='MESH':continue
    report.append(dict(name=o.name,verts=len(o.data.vertices),faces=len(o.data.polygons),rotation=list(o.rotation_euler),location=list(o.location),matrix=[list(r)for r in o.matrix_world],local_bounds=[list(v)for v in o.bound_box],materials=[m.name for m in o.data.materials],modifiers=[m.name for m in o.modifiers]))
(OUT/'SplitDiagnostics.json').write_text(json.dumps(report,indent=2))
