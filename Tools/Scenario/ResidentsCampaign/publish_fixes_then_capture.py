"""Publish validated source tables, then use the same editor for terrain photography."""
import sys
from pathlib import Path
sys.path.insert(0,str(Path(__file__).resolve().parent))
import publish_current_game_fixes
publish_current_game_fixes.main()
import capture_current_minimap
