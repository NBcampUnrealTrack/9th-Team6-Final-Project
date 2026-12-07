"""Measured furnishing sizes, normalized for adult VRoid characters (centimetres)."""
from common import *
BASE='/Game/IsekaiClass/NPC/LifeObject/SmartObjects/BP_IC_LO_'
# w,d,height are conservative half-width/half-depth/full-height after scale/yaw.
SPECS={
 'Bed':dict(path=BASE+'Bed01',scale=.65,yaw=90,w=107,d=65,height=140,center=[.102722,-.446609],bottom=0),
 'Chest':dict(path='/Game/IsekaiClass/NPC/Blueprints/Containers/BP_IC_NPCChest',scale=.5,yaw=0,w=70,d=45,height=95,center=[-.283308,4.28057],bottom=0),
 'Dresser':dict(path='/Game/IsekaiClass/NPC/Blueprints/Containers/BP_IC_NPCWardrobe',scale=.5,yaw=0,w=63,d=40,height=110,center=[0,.272918],bottom=0),
 'Read':dict(path=BASE+'BookShelf',scale=.63,yaw=90,w=78,d=33,height=175,center=[-1.031079,0],bottom=0),
 'Craft':dict(path=BASE+'Craft',scale=.5,yaw=0,w=78,d=78,height=120,center=[-54.390405,-22.278387],bottom=-10.72092),
 'Cook':dict(path=BASE+'Kitchen',scale=.6,yaw=90,w=90,d=46,height=175,center=[-17.270735,21.781919],bottom=-6.570372),
 'Garden':dict(path=BASE+'Plant',scale=.65,yaw=90,w=90,d=60,height=140,center=[-.059151,.600662],bottom=0),
 'Guard':dict(path=BASE+'Sandbag',scale=.55,yaw=0,w=50,d=50,height=180,center=[-34.942012,0],bottom=-6.906469),
 # The original Counter BP has no visual mesh. A dedicated compact counter is
 # authored from an existing table before placement instead of spawning invisibly.
 'Shop':dict(path='/Game/IsekaiClass/NPC/StoryCampaign20261207/Furniture/BP_IC_CampaignCounter',scale=1,yaw=0,w=80,d=50,height=110,center=[0,0],bottom=0),
}
