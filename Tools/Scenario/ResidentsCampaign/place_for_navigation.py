"""Place confirmed interiors before final navigation build; do not publish routines."""
import sys,importlib
from pathlib import Path
sys.path.insert(0,str(Path(__file__).resolve().parent))
import place_resident_furniture
def main():importlib.reload(place_resident_furniture).main(place_pending=True)
