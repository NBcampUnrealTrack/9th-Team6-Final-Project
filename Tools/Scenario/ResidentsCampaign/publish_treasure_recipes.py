"""Publish data and exactly THREE reusable chest BPs. IDs come from DT; never touch a gameplay map."""
import sys,shutil,traceback
from pathlib import Path
sys.path.insert(0,str(Path(__file__).resolve().parent))
from common import *
import unreal as u
OUT=WORK/'TreasureRecipes'
BASE='/Game/IsekaiClass/World/Blueprints/Treasure'
ASSETS=u.AssetToolsHelpers.get_asset_tools()
MODEL_BASE=BASE+'/Models'
def backup(path):
    disk=ROOT/('Content/'+path.removeprefix('/Game/')+'.uasset');target=OUT/'Before'/disk.relative_to(ROOT)
    if disk.exists() and not target.exists():target.parent.mkdir(parents=True,exist_ok=True);shutil.copy2(disk,target)
def make_bp(path,parent):
    backup(path);asset=u.load_asset(path)
    if not asset:
        f=u.BlueprintFactory();f.set_editor_property('parent_class',parent)
        asset=ASSETS.create_asset(path.rsplit('/',1)[1],path.rsplit('/',1)[0],u.Blueprint,f)
    assert asset,path
    u.BlueprintEditorLibrary.compile_blueprint(asset)
    return asset
def publish_tables():
    tables=[]
    for rel in ['World/DT_IC_TreasureChest','Rewards/DT_IC_TreasureReward','Recipes/DT_IC_Recipe','Rewards/DT_IC_Reward','Life/DT_IC_HouseStyle','StringTables/ST_IC_UI','StringTables/ST_IC_Definitions']:
        path='/Game/IsekaiClass/Data/DataTable/'+rel;backup(path);table=u.load_asset(path);assert table,path
        source=ROOT/'Data'/(rel+'.csv')
        ok=u.ICBlueprintMaintenanceLibrary.import_ui_strings(table,str(source)) if isinstance(table,u.StringTable) else u.DataTableFunctionLibrary.fill_data_table_from_csv_string(table,source.read_text(encoding='utf-8-sig'))
        assert ok,rel
        assert u.EditorAssetLibrary.save_loaded_asset(table,False)
        tables.append(path)
    return tables

def import_file(source,path,options=None):
    assert Path(source).is_file(),source
    backup(path)
    task=u.AssetImportTask()
    task.set_editor_properties(dict(filename=str(source),destination_path=path.rsplit('/',1)[0],destination_name=path.rsplit('/',1)[1],automated=True,replace_existing=True,save=True))
    if options:task.set_editor_property('options',options)
    ASSETS.import_asset_tasks([task])
    asset=u.load_asset(path);assert asset,(source,path,task.get_editor_property('imported_object_paths'))
    return asset

def material(name,spec):
    path=MODEL_BASE+'/M_'+name
    result=u.load_asset(path)or ASSETS.create_asset('M_'+name,MODEL_BASE,u.Material,u.MaterialFactoryNew())
    lib=u.MaterialEditingLibrary;lib.delete_all_material_expressions(result)
    result.set_editor_property('two_sided',True)
    for prop,key,default in [(u.MaterialProperty.MP_BASE_COLOR,'base_color',None),(u.MaterialProperty.MP_NORMAL,'normal',None),(None,'orm',None)]:
        if key not in spec:continue
        texture=import_file(spec[key],MODEL_BASE+'/T_'+name+'_'+key)
        texture.set_editor_property('max_texture_size',{'base_color':2048,'normal':1024,'orm':512}[key])
        if key!='base_color':texture.set_editor_property('srgb',False)
        if key=='normal':
            texture.set_editor_property('compression_settings',u.TextureCompressionSettings.TC_NORMALMAP)
            texture.set_editor_property('flip_green_channel',True)
        u.EditorAssetLibrary.save_loaded_asset(texture,False)
        sample=lib.create_material_expression(result,u.MaterialExpressionTextureSample,-400,0)
        sample.set_editor_property('texture',texture)
        if key=='normal':sample.set_editor_property('sampler_type',u.MaterialSamplerType.SAMPLERTYPE_NORMAL)
        elif key=='orm':sample.set_editor_property('sampler_type',u.MaterialSamplerType.SAMPLERTYPE_LINEAR_COLOR)
        if key=='orm':
            assert lib.connect_material_property(sample,'G',u.MaterialProperty.MP_ROUGHNESS)
            assert lib.connect_material_property(sample,'B',u.MaterialProperty.MP_METALLIC)
        else:assert lib.connect_material_property(sample,'RGB',prop)
    if 'color'in spec:
        node=lib.create_material_expression(result,u.MaterialExpressionConstant3Vector,-400,0)
        node.set_editor_property('constant',u.LinearColor(*spec['color'],1));lib.connect_material_property(node,'',u.MaterialProperty.MP_BASE_COLOR)
    if 'orm'not in spec:
        for prop,key,value in [(u.MaterialProperty.MP_ROUGHNESS,'roughness',.55),(u.MaterialProperty.MP_METALLIC,'metallic',.12)]:
            node=lib.create_material_expression(result,u.MaterialExpressionConstant,-400,200)
            node.set_editor_property('r',spec.get(key,value));lib.connect_material_property(node,'',prop)
    lib.recompile_material(result);assert u.EditorAssetLibrary.save_loaded_asset(result,False)
    return result

def mesh(source,name,materials):
    opt=u.FbxImportUI()
    opt.set_editor_properties(dict(automated_import_should_detect_type=False,mesh_type_to_import=u.FBXImportType.FBXIT_STATIC_MESH,import_as_skeletal=False,import_materials=False,import_textures=False))
    opt.get_editor_property('static_mesh_import_data').set_editor_properties(dict(combine_meshes=True,auto_generate_collision=True,generate_lightmap_u_vs=True))
    result=import_file(source,MODEL_BASE+'/SM_'+name,opt)
    assert isinstance(result,u.StaticMesh)
    for i,slot in enumerate(result.get_editor_property('static_materials')):
        slot_name=str(slot.get_editor_property('material_slot_name'))
        assert slot_name in materials,(name,slot_name,list(materials))
        result.set_material(i,materials[slot_name])
    assert u.EditorAssetLibrary.save_loaded_asset(result,False)
    return result

def main():
    prepared=read_json(OUT/'Models/Prepared.json')
    assert set(prepared)=={'Recipe','Items','Growth'}
    # No placeholder or legacy mesh is published if final art preparation is incomplete.
    for model in prepared.values():
        assert Path(model['body']).is_file()and Path(model['lid']).is_file()
    report=dict(tables=publish_tables(),blueprints=[],placed=False)
    for kind,letter in [('recipes','B'),('items','A'),('growth','D')]:
        name={'recipes':'Recipe','items':'Items','growth':'Growth'}[kind]
        asset=make_bp(BASE+'/BP_IC_Treasure_'+name,u.ICTreasureChest)
        default=u.get_default_object(asset.generated_class())
        spec=prepared[name]
        materials={key:material(key,value)for key,value in spec['materials'].items()}
        body=mesh(spec['body'],name+'_Body',materials);lid=mesh(spec['lid'],name+'_Lid',materials)
        shape=default.get_editor_property('shape')
        shape.set_static_mesh(body);shape.set_relative_scale3d(u.Vector(1,1,1))
        shape.set_collision_profile_name('BlockAll')
        default.get_editor_property('lid').set_static_mesh(lid)
        default.set_editor_property('hinge_offset',u.Vector(*spec['hinge']))
        default.set_editor_property('open_rotation',u.Rotator(**spec['rotation']))
        default.set_editor_property('glow_offset',u.Vector(*spec['glow']))
        color={'Recipe':(1,.72,.24),'Items':(.2,.75,1),'Growth':(.65,.3,1)}[name]
        default.set_editor_property('glow_color',u.LinearColor(*color,1))
        default.set_editor_property('opening_seconds',.65)
        default.set_editor_property('reveal_seconds',1.1)
        sound=u.load_asset('/Game/IsekaiClass/Audio/SampleAudio/Strategy_Game_Sound_Pack/wav/UI_Menu/UI_Rpg_Chest_Open');assert sound
        default.set_editor_property('opening_sound',sound)
        level={'Recipe':'lvl5_yellow','Items':'lvl3_blue','Growth':'lvl4_purple'}[name]
        fx=u.load_asset('/Game/IsekaiClass/VFX/SampleVFX/LootDropsV2/Particles/NiagaraSystems/LootDrop03/NS_LootDrop03_'+level);assert fx
        component=default.get_editor_property('interior_sparkles');component.set_asset(fx);component.set_relative_scale3d(u.Vector(.35,.35,.35))
        default.get_editor_property('label').set_visibility(False)
        default.set_editor_property('chest_type',getattr(u.ICTreasureType,letter))
        default.set_editor_property('restrict_chest_type',True)
        default.set_editor_property('chest_id','None')
        u.BlueprintEditorLibrary.compile_blueprint(asset);assert u.EditorAssetLibrary.save_loaded_asset(asset,False)
        report['blueprints'].append(asset.get_path_name())
    assert len(report['blueprints'])==3
    table=u.load_asset('/Game/IsekaiClass/Data/DataTable/World/DT_IC_TreasureChest')
    assert len(u.DataTableFunctionLibrary.get_data_table_row_names(table))==340
    write_json(OUT/'Published.json',report)
if __name__=='__main__':
    try:main()
    except Exception:write_json(OUT/'PublishError.json',dict(error=traceback.format_exc()));raise
    finally:u.SystemLibrary.quit_editor()
