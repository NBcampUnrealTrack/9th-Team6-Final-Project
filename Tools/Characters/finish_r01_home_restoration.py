"""Correct the remaining pre-existing bookshelf ID alias, then verify all links."""
from pathlib import Path
import hashlib
import json
import sys
import unreal as u
sys.path.insert(0,str(Path(__file__).resolve().parent))
import verify_r01_home_restoration as review

assert u.get_editor_subsystem(u.LevelEditorSubsystem).load_level(review.WORLD)
actors=u.get_editor_subsystem(u.EditorActorSubsystem).get_all_level_actors()
books=[a for a in actors if a.get_actor_label()=='BP_IC_LO_BookShelf_R01_009']
assert len(books)==1
a=books[0]
assert isinstance(a,u.ICLifeObjectActor) and str(a.get_editor_property('ObjectID'))=='LO_BookShelf_R01_007'
assert not any(isinstance(b,u.ICLifeObjectActor) and str(b.get_editor_property('ObjectID'))=='LO_BookShelf_R01_009' for b in actors)
a.modify();a.set_editor_property('ObjectID','LO_BookShelf_R01_009')
assert u.EditorLoadingAndSavingUtils.save_packages([a.get_outermost()],False)
file=review.OUT/'Applied.json'
result=json.loads(file.read_text(encoding='utf-8'))
result['life_links'].append(dict(path=a.get_path_name(),properties={'ObjectID':'LO_BookShelf_R01_009'}))
rel='Content/IsekaiClass/World/Maps/SubLevel/L_SmartObject.umap'
result['sha256'][rel]=hashlib.sha256((review.ROOT/rel).read_bytes()).hexdigest()
file.write_text(json.dumps(result,ensure_ascii=False,indent=2),encoding='utf-8')
review.main()
