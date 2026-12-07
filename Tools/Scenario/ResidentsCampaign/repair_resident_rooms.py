"""Replan unresolved rooms inside their assigned existing houses only."""
import sys,shutil,importlib
from pathlib import Path
sys.path.insert(0,str(Path(__file__).resolve().parent))
from common import *
import plan_interiors

def main():
 for name in ['interior_layouts.json','interior_egress.json','interior_egress_complete.json']:
  dest=WORK/'BeforeRoomRepair'/name
  if not dest.exists():dest.parent.mkdir(exist_ok=True);shutil.copy2(WORK/name,dest)
 importlib.reload(plan_interiors).main(repair=True)
