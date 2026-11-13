"""Life animation clip survey (read-only). Lists 505/Free/Sleep candidates for the five life actions."""
import json
from pathlib import Path
import unreal as u

ROOT=Path(u.Paths.convert_relative_path_to_full(u.Paths.project_dir()))
GAME='/Game/IsekaiClass'
OUT=ROOT/'Saved/LifeAnimation';OUT.mkdir(parents=True,exist_ok=True)
FOLDERS=[
    GAME+'/Animation/SampleAnimation/505_Survival_Mocap_Animations/Animations_UE4/IP',
    GAME+'/Animation/SampleAnimation/FreeAnimationLibrary',
    GAME+'/Animation/SampleAnimation/Sleep_Animation',
]
KEYS={
    'Watering':['water','pour','fill','drink','sow','plant','harvest','bucket','bottle'],
    'Cooking':['cook','mix','stir','pan','pot','fire','taste','eat','butcher'],
    'Crafting':['repair','workbench','saw','build','sculpt','hammer','craft'],
    'Sit':['sit','chair','sofa','seat','stand'],
    'ReadStanding':['read','map','book','look','idle_standing','inspect'],
}
REPORT={'clips':[]}
for folder in FOLDERS:
    for path in u.EditorAssetLibrary.list_assets(folder,True,False):
        data=u.EditorAssetLibrary.find_asset_data(path)
        if str(data.asset_class_path.asset_name)!='AnimSequence':continue
        name=str(data.asset_name).lower()
        tags=[k for k,words in KEYS.items() if any(w in name for w in words)]
        if not tags:continue
        anim=u.load_asset(path)
        REPORT['clips'].append({
            'path':path.split('.')[0],'actions':tags,
            'length':round(anim.get_play_length(),3),
            'frames':u.AnimationLibrary.get_num_frames(anim),
            'root_motion':anim.get_editor_property('enable_root_motion'),
            'skeleton':anim.get_editor_property('skeleton').get_path_name().split('.')[0],
        })
(OUT/'ClipSurvey.json').write_text(json.dumps(REPORT,ensure_ascii=False,indent=1),encoding='utf-8')
u.log('LIFE_ANIM_SURVEY_OK %d'%len(REPORT['clips']))
