"""Save the common UI and loading layouts after their authoring code changes."""
import runpy
from pathlib import Path

directory = Path(__file__).parent
runpy.run_path(str(directory / 'build_root_wbp.py'))
runpy.run_path(str(directory / 'build_loading_wbp.py'))
