"""Save corrected chest hinges without changing any gameplay level or rewards."""
import sys,json,shutil
from pathlib import Path
import unreal as u
sys.path.insert(0,str(Path(__file__).resolve().parent))
from common import WORK,ROOT

out=WORK/'TreasureRecipes'
prepared={}
report=[]
for name in ['Items','Recipe','Growth']:
    path=out/f'Models/{name}_export.json'
    spec=json.loads(path.read_text(encoding='utf-8'))
    if isinstance(spec['rotation'],list):
        spec['hinge']=[0,spec['hinge'][0],spec['hinge'][2]]
        spec['rotation']=dict(pitch=0,yaw=0,roll=-105)
    path.write_text(json.dumps(spec,indent=2),encoding='utf-8')
    prepared[name]=spec
    assetpath='/Game/IsekaiClass/World/Blueprints/Treasure/BP_IC_Treasure_'+name
    disk=ROOT/('Content/'+assetpath.removeprefix('/Game/')+'.uasset')
    backup=out/'BeforeHingeFix'/disk.name
    backup.parent.mkdir(parents=True,exist_ok=True)
    if not backup.exists():shutil.copy2(disk,backup)
    asset=u.load_asset(assetpath);assert asset,assetpath
    default=u.get_default_object(asset.generated_class())
    hinge=u.Vector(*spec['hinge'])
    default.set_editor_property('hinge_offset',hinge)
    default.set_editor_property('open_rotation',u.Rotator(**spec['rotation']))
    default.get_editor_property('lid_hinge').set_relative_location(hinge,False,True)
    default.get_editor_property('lid').set_relative_location(-hinge,False,True)
    default.get_editor_property('lid_hinge').set_relative_rotation(u.Rotator(),False,True)
    u.BlueprintEditorLibrary.compile_blueprint(asset)
    assert u.EditorAssetLibrary.save_loaded_asset(asset,False)
    report.append(dict(asset=assetpath,hinge=spec['hinge'],rotation=spec['rotation']))
(out/'Models/Prepared.json').write_text(json.dumps(prepared,indent=2),encoding='utf-8')
(out/'HingesFinalized.json').write_text(json.dumps(report,indent=2),encoding='utf-8')
# Inspect the defaults just saved in a disposable world, with no per-instance hinge fixes.
exec(compile((Path(__file__).parent/'capture_treasure_models.py').read_text(encoding='utf-8'),'capture_treasure_models.py','exec'))
