"""Publish treasure/discovery DTs without creating BPs or touching maps."""
import sys,traceback
from pathlib import Path
sys.path.insert(0,str(Path(__file__).resolve().parent))
from publish_treasure_recipes import publish_tables,OUT,write_json,u
try:
    write_json(OUT/'PublishedData.json',dict(tables=publish_tables(),placed=False))
except Exception:
    write_json(OUT/'PublishDataError.json',dict(error=traceback.format_exc()));raise
finally:u.SystemLibrary.quit_editor()
