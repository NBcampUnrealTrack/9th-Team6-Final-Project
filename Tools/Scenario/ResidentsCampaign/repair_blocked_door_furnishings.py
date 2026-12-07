"""Replan the two new rooms whose furnishings intersect an existing entrance."""
import sys,shutil
from pathlib import Path
sys.path.insert(0,str(Path(__file__).resolve().parent))
from common import *
import importlib,plan_interiors
def main():
 backup=WORK/'BeforeRoomRepair/interior_layouts_before_door_clearance.json'
 if not backup.exists():shutil.copy2(WORK/'interior_layouts.json',backup)
 importlib.reload(plan_interiors).main(repair=True,repair_ids_override=['NPC_R03_201','NPC_R14_210'],require_egress=False)
