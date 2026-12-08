"""Apply the current requested UI updates in a single editor session."""
from pathlib import Path
import runpy
import unreal as u

root = Path(u.Paths.convert_relative_path_to_full(u.Paths.project_dir()))
scripts = (
    'apply_watercolor_title_exact_wbp.py',
    'apply_watercolor_character_exact_wbp.py',
    'apply_watercolor_settings_exact_wbp.py',
    'apply_watercolor_gamehud.py',
)
for name in scripts:
    u.log('IC_WATERCOLOR_BUNDLE_START ' + name)
    runpy.run_path(str(root / 'Tools/UI' / name), run_name='__main__')
    u.log('IC_WATERCOLOR_BUNDLE_FINISHED ' + name)
u.log('IC_WATERCOLOR_BUNDLE_COMPLETE')
