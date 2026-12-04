"""Import the approved R01 and R03 VRoid exports with project NPC animation profiles."""
import json
import os
from pathlib import Path
import sys
import traceback

import unreal as u


ROOT = Path(u.Paths.convert_relative_path_to_full(u.Paths.project_dir()))
SOURCE = ROOT.parent / '브이로이드 최종'
BATCH = os.environ.get('ISEKAI_FINAL_NPC_BATCH', 'R01R03')
REPORT = ROOT / 'Saved' / ('NPCFinal'+BATCH)
DESTINATION = '/Game/IsekaiClass/NPC/FinalVRoid'
GAME = '/Game/IsekaiClass'
ASSETS = u.EditorAssetLibrary
WORLD = GAME + '/World/Maps/L_NewOpenWorld'
FOLDERS = {'R01': 'R1_시골마을', 'R03': 'R3_농사마을 외곽', 'R04': 'R4_농사마을', 'R05': 'R5_영주성',
    'R06': 'R6_빈 마을', 'R08': 'R8_초원 마을', 'R10': 'R10_산등성이', 'R12': 'R12_정글 마을', 'R13': 'R13_논밭 지대',
    'R14': 'R14_무림 마을', 'R15': 'R15_설원 마을'}
FIRST_CAST = (
    ('NPC_R01_001', '마법사', 'R01_1', 'Staff'),
    ('NPC_R01_002', '왕녀', 'R01_2', 'Sword'),
    ('NPC_R01_003', '성녀', 'R01_3', 'Wand'),
    ('NPC_R01_007', '엘프', 'R01_4', 'Bow'),
    ('NPC_R01_005', '상인 여동생', 'R01_5', 'Sword'),
    ('NPC_R01_101', '마을 상인', 'R01_6', 'Sword'),
    ('NPC_R01_102', '마을 이장', 'R01_7', 'Sword'),
    ('NPC_R01_008', '용사', 'R01_8', 'Staff'),
    ('NPC_R01_017', '채집꾼', 'R01_하벨', 'Sword'),
    ('NPC_R01_009', '친구1(남)', 'R01_9', 'Wand'),
    ('NPC_R01_010', '친구2(여)', 'R02_12', 'Sword'),
    ('NPC_R03_001', '농사꾼1(남)', 'Test5', 'Sword'),
    ('NPC_R03_002', '농사꾼2(여)', 'Test7', 'Sword'),
    ('NPC_R03_003', '농사꾼3(남)', 'Test9', 'Sword'),
)
R04_CAST = (
    ('NPC_R04_001', '농부1(남)', 'Test6', 'Sword'),
    ('NPC_R04_002', '농부2(여)', 'Test8', 'Sword'),
    ('NPC_R04_003', '농부3(여)', 'Test14', 'Sword'),
    ('NPC_R04_004', '약혼자', 'Test19', 'Sword'),
    ('NPC_R04_005', '영애여동생', 'R02_3', 'Wand'),
    ('NPC_R04_006', '영애여동생소꿉친구집사', 'R02_5', 'Sword'),
    ('NPC_R04_007', '친구3(남)', 'R01_10', 'Sword'),
    ('NPC_R04_008', '친구4(여)', 'RR1', 'Wand'),
)
R05_CAST = tuple(('NPC_R05_'+str(number).zfill(3),group+'/'+name,stem,family)
    for number,(group,name,stem,family) in enumerate((
        ('영주성 내부','공작-귀빈','R02_6','Sword'),
        ('영주성 내부','기사1','Test3','Sword'),
        ('영주성 내부','기사2','Test_01','Sword'),
        ('영주성 내부','기사단장','Test4_KnightCommander','Sword'),
        ('영주성 내부','악역영애','R02_1','Wand'),
        ('영주성 내부','집사','Test20','Sword'),
        ('영주성 내부','하녀1','R02_4','Sword'),
        ('영주성 내부','하녀2','R02_8','Wand'),
        ('영주성 내부','황태자-귀빈','R02_7','Sword'),
        ('영주성 주거지역','주민(남)1','Test10','Sword'),
        ('영주성 주거지역','주민(남)2','Test11','Sword'),
        ('영주성 주거지역','주민(남)3','Test12','Sword'),
        ('영주성 주거지역','주민(남)4','Test13','Sword'),
        ('영주성 주거지역','주민(남)5','R04_마일로','Sword'),
        ('영주성 주거지역','주민(남)6','R02_9','Sword'),
        ('영주성 주거지역','주민(여)1','Test15','Sword'),
        ('영주성 주거지역','주민(여)2','Test16','Sword'),
        ('영주성 주거지역','주민(여)3','Test17','Sword'),
        ('영주성 주거지역','주민(여)4','Test18','Sword'),
        ('영주성 주거지역','주민(여)5','R02_10','Sword'),
        ('영주성 주거지역','주민(여)6','R02_2','Sword'),
    ),1))
R06_CAST = (('NPC_R06_001','늙크크엘프','Test72','Staff'),)
R08_CAST = (
    ('NPC_R08_001','초원마을 마을주민1','R02_브리나','Sword'),
    ('NPC_R08_002','초원마을 마을주민2','R05_아렌','Sword'),
    ('NPC_R08_003','초원마을 마을주민3','R05_베르나','Wand'),
)
R12_CAST = (
    ('NPC_R12_003','정글 마을 주민1','R06_카나','Sword'),
    ('NPC_R12_004','정글 마을 주민2','R06_티노','Bow'),
    ('NPC_R12_017','정글 마을 주민3','R05_펠라','Wand'),
)
R15_CAST = (
    ('NPC_R15_001','드워프 여2','Test130','Bow'),
    ('NPC_R15_002','드워프 남1','Test124','Sword'),
    ('NPC_R15_005','드워프 남2','Test122','Sword'),
    ('NPC_R15_012','드워프 여1','Test129','Wand'),
)
R13_CAST = (
    ('NPC_R13_001','농사꾼1','Test36','Sword'),
    ('NPC_R13_002','농사꾼2','Test30','Sword'),
    ('NPC_R13_003','농사꾼3','Test31','Sword'),
)
R14_CAST = (
    ('NPC_R14_001','소가주','R04_8','Sword'),
    ('NPC_R14_007','R04_01','R04_1','Sword'),
    ('NPC_R14_009','R04_02','R04_2','Sword'),
    ('NPC_R14_019','R04_03','R04_3','Wand'),
    ('NPC_R14_010','R04_04','R04_4','Sword'),
    ('NPC_R14_018','R04_05','R04_5','Staff'),
    ('NPC_R14_101','주민1','Test96','Sword'),
    ('NPC_R14_102','낚시꾼1','Test35','Bow'),
    ('NPC_R14_103','농사꾼1','Test33','Sword'),
    ('NPC_R14_104','농사꾼2','Test34','Sword'),
    ('NPC_R14_105','농사꾼3','Test29','Sword'),
)
CLASSMATE_CAST = (
    ('NPC_R09_006','반친구1(여)','반친구여자1','Sword'),
    ('NPC_R14_107','반친구1(남)','R02_15','Sword'),
    ('NPC_R14_108','반친구2(여)','반친구여자2','Wand'),
    ('NPC_R11_009','반친구2(남)','R02_13','Staff'),
    ('NPC_R11_010','반친구3(여)','반친구여자3','Bow'),
)
FORMER_CAPTAIN = ('NPC_R10_001','전직기사','R04_7','Sword')
SOURCE_FOLDERS = {entry[0]:'반친구' for entry in CLASSMATE_CAST}
CAST = {'R01R03': FIRST_CAST,'R04': R04_CAST,'R05': R05_CAST,'R06R12': R06_CAST+R12_CAST,'R08': R08_CAST,
        'R13': R13_CAST,'R14': R14_CAST,'R15': R15_CAST,'R13R15': R15_CAST+R13_CAST,'R08R14': R14_CAST+R08_CAST,
        'FriendsCaptain': (*CLASSMATE_CAST,FORMER_CAPTAIN)}[BATCH]

sys.path.insert(0, str(Path(__file__).resolve().parent))
import npc_import


def save(asset):
    assert asset and ASSETS.save_loaded_asset(asset, only_if_is_dirty=False), str(asset)


def assets_of_type(folder, asset_type):
    for path in ASSETS.list_assets(folder, recursive=False):
        entry = ASSETS.find_asset_data(path)
        if str(entry.asset_class_path.asset_name) == asset_type:
            yield entry.get_asset()


def embedded_portrait(source):
    with source.open('rb') as stream:
        if stream.read(4) != b'glTF':
            return None
        stream.seek(12)
        json_size = int.from_bytes(stream.read(4), 'little')
        if stream.read(4) != b'JSON':
            return None
        gltf = json.loads(stream.read(json_size))
        index = gltf.get('extensions', {}).get('VRMC_vrm', {}).get('meta', {}).get('thumbnailImage')
        if index is None:
            return None
        image = gltf['images'][index]
        if image.get('mimeType') != 'image/png' or 'bufferView' not in image:
            return None
        view = gltf['bufferViews'][image['bufferView']]
        stream.read(4)
        if stream.read(4) != b'BIN\0' or view['buffer'] != 0:
            return None
        stream.seek(view.get('byteOffset', 0), 1)
        image_data = stream.read(view['byteLength'])
    path = REPORT / 'staged' / (source.stem + '_portrait.png')
    path.parent.mkdir(exist_ok=True)
    path.write_bytes(image_data)
    return path


def portrait(folder, source, vrm):
    png = source.with_suffix('.png')
    if not png.is_file():
        matched = sorted(path for path in source.parent.glob('*.png') if path.stem.replace('_','')==source.stem.replace('_',''))
        if len(matched)==1:
            png = matched[0]
    if not png.is_file() and (source.parent/'상체샷.png').is_file():
        png = source.parent/'상체샷.png'
    if not png.is_file():
        png = next(iter(sorted(source.parent.glob('*상체*.png'))),png)
    if not png.is_file():
        references = [path for path in source.parent.glob('*.png') if '전신' not in path.stem]
        if len(references)==1:
            png = references[0]
    if not png.is_file():
        png = next(iter(sorted(source.parent.glob('*전신.png'))),png)
    if not png.is_file():
        png = next(iter(sorted(source.parent.glob('*전체샷.png'))),png)
    path = folder + '/T_Portrait'
    if asset := u.load_asset(path) if ASSETS.does_asset_exist(path) else None:
        return asset
    if not png.is_file():
        if asset := vrm.get_editor_property('small_thumbnail_texture'):
            return asset
        png = embedded_portrait(source)
        if png is None:
            return None
    task = u.AssetImportTask()
    for key, value in dict(filename=str(png), destination_path=folder, destination_name='T_Portrait',
                           replace_existing=False, automated=True, save=True).items():
        task.set_editor_property(key, value)
    u.AssetToolsHelpers.get_asset_tools().import_asset_tasks([task])
    return u.load_asset(path)


def build_character(entry):
    ident, name, stem, family = entry
    region = ident.split('_')[1]
    source = SOURCE / (SOURCE_FOLDERS.get(ident) or FOLDERS[region]) / name / (stem + '.vrm')
    assert source.is_file(), source
    folder = f'{DESTINATION}/{region}/{ident}'
    previous = list(assets_of_type(folder, 'VrmAssetListObject')) if ASSETS.does_directory_exist(folder) else []
    assert len(previous) <= 1, (ident, previous)
    if previous:
        vrm = previous[0]
    else:
        ascii_source = REPORT / 'staged' / (ident + '.vrm')
        ascii_source.parent.mkdir(exist_ok=True)
        ascii_source.write_bytes(source.read_bytes())
        options = u.ImportOptionData()
        options.set_editor_property('vrm10_remove_local_rotation', False)
        options.set_editor_property('skip_physics', False)
        options.set_editor_property('generate_humanoid_renamed_mesh', False)
        vrm = u.VrmImporterBPFunctionLibrary.import_vrm_file_with_options(str(ascii_source), folder + '/' + ident, options)
        assert vrm, source
        assert ASSETS.save_directory(folder, only_if_is_dirty=True, recursive=False), folder
    _, mesh, meta = npc_import.resolve_vrm(vrm)
    helper = npc_import._setup_helpers()
    animation = GAME + '/Animation/NPC/FinalVRoid/' + ident
    previous_animation = folder + '/Animation'
    if ASSETS.does_directory_exist(previous_animation) and not ASSETS.does_directory_exist(animation):
        assert ASSETS.rename_directory(previous_animation, animation), ident
    rig_path = animation + '/IK_Target'
    donor_rig = GAME + '/NPC/SampleNPC/R01/NPC_R01_001/IK_R01_1_Mannequin'
    if ASSETS.does_asset_exist(rig_path):
        rig = u.load_asset(rig_path)
    else:
        rig = ASSETS.duplicate_asset(donor_rig, rig_path)
        assert rig, donor_rig
        controller = u.IKRigController.get_controller(rig)
        assert controller.set_skeletal_mesh(mesh), ident
        save(rig)
    assert u.IKRigController.get_controller(rig).get_skeletal_mesh() == mesh, ident
    assert u.ICCharacterSetupLibrary.prepare_imported_npc_mesh(mesh, meta), ident
    save(mesh)
    physics = u.ICCharacterSetupLibrary.configure_imported_npc_physics(mesh, meta, True)
    if physics.startswith('ERROR:'):
        u.log_warning(f'IC_NPC_FINAL_PHYSICS {ident} {physics}')

    pack, source_set = helper.source_sets()['Staff' if family == 'Wand' else family]
    clips = helper.retarget(pack, source_set, mesh, rig, animation + '/' + pack)
    for clip in clips.values():
        assert clip.get_editor_property('skeleton') == mesh.get_editor_property('skeleton'), clip
        clip.set_editor_property('force_root_lock', True)
        clip.set_editor_property('root_motion_root_lock', u.RootMotionRootLock.REF_POSE)
        save(clip)
    blend = u.ICCharacterSetupLibrary.create_locomotion(animation + '/BS_' + family, clips['idle'], clips['walk'], clips['run'])
    save(blend)
    montages = {}
    for action in ('attack', 'skill', 'hit'):
        clip = clips['heal'] if action == 'skill' and family == 'Wand' else clips[action]
        montage = u.ICCharacterSetupLibrary.create_action_montage(animation + '/AM_' + family + '_' + action, clip, action != 'hit')
        save(montage)
        montages[action] = montage
    factory = u.DataAssetFactory()
    factory.set_editor_property('data_asset_class', u.ICCharacterAnimationProfile)
    profile = helper.create(animation + '/DA_ANIM_' + ident, u.ICCharacterAnimationProfile, factory)
    family_key = getattr(u.ICWeaponFamily, family.upper())
    profile.set_editor_property('weapon_sets', {family_key: u.ICCharacterAnimationSet(
        locomotion=blend, jump=clips['jump'], **montages)})
    profile.set_editor_property('default_family', family_key)
    sleep = helper.retarget('Sleep_Animation', {'sleep': helper.sequence('Sleep_Animation', 'anim_Sleep_06_L')},
                            mesh, rig, animation + '/Sleep')['sleep']
    profile.set_editor_property('sleep', sleep)
    assert u.ICCharacterSetupLibrary.calibrate_imported_npc(mesh, profile), ident
    save(profile)
    face = portrait(folder, source, vrm)
    return dict(id=ident, region=region, label=name, source=str(source), vrm=vrm.get_path_name(),
                mesh=mesh.get_path_name(), profile=profile.get_path_name(), physics=physics,
                portrait=face.get_path_name() if face else 'None')


def survey():
    level = u.get_editor_subsystem(u.LevelEditorSubsystem)
    assert level.load_level(WORLD)
    actors = u.get_editor_subsystem(u.EditorActorSubsystem).get_all_level_actors()
    regions = []
    for actor in actors:
        pos = actor.get_actor_location()
        region = 'R01' if -71000 < pos.x < -40000 and 612000 < pos.y < 646000 else ''
        if not region and not isinstance(actor, (u.ICWorldAnchor, u.ICLifeObjectActor, u.ICNPCBase)):
            continue
        kind = actor.get_class().get_name()
        tag = None
        if isinstance(actor, u.ICWorldAnchor):
            tag = str(actor.get_editor_property('anchor_id'))
        elif isinstance(actor, u.ICNPCBase):
            tag = str(actor.get_editor_property('npc_definition_id'))
        elif isinstance(actor, u.ICLifeObjectActor):
            tag = str(actor.get_editor_property('object_id'))
        regions.append(dict(id=tag, kind=kind, label=actor.get_actor_label(), at=[pos.x, pos.y, pos.z],
                            yaw=actor.get_actor_rotation().yaw, level=actor.get_outer().get_path_name()))
    (REPORT / 'WorldSurvey.json').write_text(json.dumps(regions, ensure_ascii=False, indent=2), encoding='utf-8')
    u.log(f'IC_NPC_FINAL_WORLD_SURVEY {len(regions)}')


def main():
    REPORT.mkdir(exist_ok=True)
    result = REPORT / 'Models.json'
    models = json.loads(result.read_text(encoding='utf-8')) if result.is_file() else {}
    for entry in CAST:
        ident = entry[0]
        if 'profile' in models.get(ident, {}):
            model = models[ident]
            if model.get('portrait', 'None') == 'None':
                face = portrait(model['mesh'].rsplit('/', 1)[0], Path(model['source']), u.load_asset(model['vrm']))
                if face:
                    model['portrait'] = face.get_path_name()
                    result.write_text(json.dumps(models, ensure_ascii=False, indent=2), encoding='utf-8')
            continue
        try:
            models[ident] = build_character(entry)
            u.log('IC_NPC_FINAL_MODEL_READY ' + ident)
        except Exception:
            models[ident] = {'error': traceback.format_exc()}
            u.log_warning(models[ident]['error'])
        result.write_text(json.dumps(models, ensure_ascii=False, indent=2), encoding='utf-8')
        u.SystemLibrary.collect_garbage()
    assert all('profile' in model for model in models.values()), 'One or more models require import recovery.'


if __name__ == '__main__':
    main()
