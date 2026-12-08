"""Regenerate interaction animation assets and import the completed Meshy meshes."""
from pathlib import Path
import unreal as u

root = Path(u.Paths.convert_relative_path_to_full(u.Paths.project_dir()))
for name in ('bake_house_interaction_animations.py','import_life_expansion_models.py'):
    path = root/'Tools/Life'/name
    exec(compile(path.read_text(encoding='utf-8'),str(path),'exec'),dict(__file__=str(path)))
