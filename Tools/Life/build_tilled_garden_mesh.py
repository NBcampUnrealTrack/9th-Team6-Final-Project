"""Bake the tilled soil mesh with Blender. Pass an FBX destination after --."""

import math
from pathlib import Path
import sys

import bpy
from mathutils import noise, Vector


def smoothstep(start, end, value):
    alpha = min(1.0, max(0.0, (value - start) / (end - start)))
    return alpha * alpha * (3 - 2 * alpha)


bpy.ops.object.select_all(action="SELECT")
bpy.ops.object.delete(use_global=False)
scene = bpy.context.scene
scene.unit_settings.system = "METRIC"
scene.unit_settings.scale_length = 0.01

grid = 56
vertices = []
colors = []
for row in range(grid + 1):
    y = 2 * row / grid - 1
    for column in range(grid + 1):
        x = 2 * column / grid - 1
        corner = 0.065 * (abs(x * y) ** 8)
        out_x, out_y = x * (1 - corner), y * (1 - corner)
        taper = smoothstep(0.70, 1.04, 1 - max(abs(x), abs(y)) + 0.70)
        grit = noise.noise_vector(Vector((x * 17, y * 17, 9.6))).x
        wobble = .014 * math.sin(x * 8 + y * 3) + .008 * math.sin(x * 13 + y * 15)
        ridge = (.5 + .5 * math.cos((y + wobble) * math.tau / .37)) ** 1.65
        runout = 1 - smoothstep(.63, .95, abs(x) + .035 * math.sin(y * 19))
        sides = 1 - smoothstep(.77, .98, abs(y))
        soil_height = -4 + taper * (10 + 1.8 * grit + ridge * runout * sides * 9.0)
        vertices.append((out_x * 50, out_y * 50, soil_height))
        soil_shade = .69 + taper * .16 + ridge * .09 + grit * .055
        colors.append((soil_shade * 1.02, soil_shade, soil_shade * .91, 1.0))

faces = []
for row in range(grid):
    for col in range(grid):
        lower_left = row * (grid + 1) + col
        upper_left = lower_left + grid + 1
        faces.append((lower_left, lower_left + 1, upper_left + 1, upper_left))

# Drop the sloping shoulder slightly below the landscape so the tilled bed
# reads as turned soil rather than a floating square slab.
rim = (
    list(range(grid + 1))
    + [row * (grid + 1) + grid for row in range(1, grid + 1)]
    + [grid * (grid + 1) + col for col in range(grid - 1, -1, -1)]
    + [row * (grid + 1) for row in range(grid - 1, 0, -1)]
)
skirt = len(vertices)
for index in rim:
    x, y, _ = vertices[index]
    vertices.append((x, y, -17))
    colors.append((.57, .55, .50, 1.0))
for i, vertex in enumerate(rim):
    j = (i + 1) % len(rim)
    faces.append((rim[j], vertex, skirt + i, skirt + j))

mesh = bpy.data.meshes.new("TilledGarden")
mesh.from_pydata(vertices, [], faces)
mesh.update()
obj = bpy.data.objects.new("SM_IC_TilledGarden", mesh)
bpy.context.collection.objects.link(obj)
obj.select_set(True)
bpy.context.view_layer.objects.active = obj
mesh.materials.append(bpy.data.materials.new("Tilled Soil"))
uv = mesh.uv_layers.new(name="SoilUV")
shade = mesh.color_attributes.new(name="SoilShade", type="FLOAT_COLOR", domain="POINT")
for i, value in enumerate(colors):
    shade.data[i].color = value
for face in mesh.polygons:
    face.use_smooth = True
    for corner_index in face.loop_indices:
        x, y, z = vertices[mesh.loops[corner_index].vertex_index]
        uv.data[corner_index].uv = (x / 100 * 2.2 + z / 125 + .5, y / 100 * 2.2 + .5)

destination = Path(sys.argv[sys.argv.index("--") + 1])
destination.parent.mkdir(parents=True, exist_ok=True)
bpy.ops.export_scene.fbx(
    filepath=str(destination), use_selection=True, object_types={"MESH"},
    apply_unit_scale=True, apply_scale_options="FBX_SCALE_UNITS", colors_type="LINEAR",
    bake_anim=False, axis_forward="-Y", axis_up="Z",
)
