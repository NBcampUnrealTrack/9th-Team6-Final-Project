"""Capture every imported model and assemble each complete theme for the Atlas."""
from pathlib import Path
import unreal as u

work = Path(u.Paths.convert_relative_path_to_full(u.Paths.project_dir()))/'Tools/Life'
for name in ('capture_life_expansion_models.py','capture_complete_house_themes.py'):
    source = work/name
    exec(compile(source.read_text(encoding='utf-8'),str(source),'exec'),dict(__file__=str(source)))
