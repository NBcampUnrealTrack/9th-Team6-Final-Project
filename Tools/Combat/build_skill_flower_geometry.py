"""Blender source mesh for the S25 Niagara flower."""

import math
from pathlib import Path

import bpy


def build():
    root = Path(__file__).resolve().parents[2]
    export = root / "Saved/SkillShowcaseStills/SM_IC_SpringBloom.fbx"
    export.parent.mkdir(parents=True, exist_ok=True)
    vertices, faces = [], []
    across, length_steps = 10, 18
    for petal in range(8):
        angle = math.tau * petal / 8
        cosine, sine = math.cos(angle), math.sin(angle)
        base = len(vertices)
        for step in range(length_steps + 1):
            t = step / length_steps
            width = .018 + .244 * math.sin(math.pi * t)**.75
            along = .27 + t * (1.0 if petal % 2 else 1.21)
            for side in range(across + 1):
                u = side / across * 2 - 1
                spread = u * width + .052 * t * t
                z = .04 + .22 * t * t + .13 * u * u * math.sin(math.pi * t)
                vertices.append((along * cosine - spread * sine, along * sine + spread * cosine, z))
        for row in range(length_steps):
            for side in range(across):
                first = base + row * (across + 1) + side
                north = first + across + 1
                faces.append((first, north, north + 1, first + 1))
    mesh = bpy.data.meshes.new("SpringBloom")
    mesh.from_pydata(vertices, [], faces)
    mesh.update()
    flower = bpy.data.objects.new("SM_IC_SpringBloom", mesh)
    bpy.context.collection.objects.link(flower)
    bpy.ops.object.select_all(action="DESELECT")
    bpy.context.view_layer.objects.active = flower
    flower.select_set(True)
    bpy.ops.export_scene.fbx(filepath=str(export), use_selection=True, object_types={"MESH"},
                             axis_forward="-Y", axis_up="Z", bake_anim=False)
    print(f"IC_BLOOM_GEOMETRY {len(vertices)} vertices {len(faces)} faces {export}")


if __name__ == "__main__":
    build()
