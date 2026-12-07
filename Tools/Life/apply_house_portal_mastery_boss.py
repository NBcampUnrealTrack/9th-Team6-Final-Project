"""Apply requested house UI/data; inspect the current level without playing it."""
import csv, hashlib, json, math, shutil
from pathlib import Path
import unreal as u
ROOT=Path(u.Paths.convert_relative_path_to_full(u.Paths.project_dir()))
BACKUP=Path((ROOT/'Tools/Life/house_portal_work_backup.txt').read_text().strip())
OUT=BACKUP/'Review'; OUT.mkdir(exist_ok=True)
BASE='/Game/IsekaiClass/'
HELPER=u.ICBlueprintMaintenanceLibrary
if '-ICHouseRender' in u.SystemLibrary.get_command_line():
    # Keep this owned editor session available for inspection if an assertion fails.
    u.EditorPythonScripting.set_keep_python_script_alive(True)

def backup(asset, ext='.uasset'):
    relative='Content/'+asset.removeprefix('/Game/')+ext
    source=ROOT/relative; target=BACKUP/relative
    if source.exists() and not target.exists():
        target.parent.mkdir(parents=True,exist_ok=True);shutil.copy2(source,target)

def xyz(v): return [v.x,v.y,v.z]
def trans(a): return a.get_actor_transform().export_text()
def save(asset): assert u.EditorAssetLibrary.save_loaded_asset(asset,False),asset.get_path_name()

report={'widgets':{},'portals':[],'bosses':[],'houses':[]}
for name,kind in [('WBP_IC_PlayerHouse','PlayerHouse'),('WBP_IC_GameMenu','GameMenu')]:
    path=BASE+'UI/Widget/'+name;backup(path)
    bp=u.load_asset(path);assert bp and HELPER.build_frontend_widget(bp,kind)
    u.BlueprintEditorLibrary.compile_blueprint(bp);save(bp)
    report['widgets'][name]=list(map(str,HELPER.get_frontend_widget_names(bp)))
    if name=='WBP_IC_PlayerHouse' and '-ICHouseRender' in u.SystemLibrary.get_command_line():
        assert HELPER.render_frontend_preview(bp,str(OUT/(name+'.png')),1920,1080,-1)
hudpath=BASE+'UI/Widget/WBP_GameHUD';backup(hudpath)
hud=u.load_asset(hudpath);before=set(map(str,HELPER.get_frontend_widget_names(hud)))
assert HELPER.add_adventure_hud(hud)
u.BlueprintEditorLibrary.compile_blueprint(hud);save(hud)
after=set(map(str,HELPER.get_frontend_widget_names(hud)))
assert before<=after and 'TXT_HouseBuildHint' in after
report['hud_retained']=len(before);report['hud_added']=sorted(after-before)
path=BASE+'Data/DataTable/StringTables/ST_IC_UI';backup(path)
strings=u.load_asset(path);assert HELPER.import_ui_strings(strings,str(ROOT/'Data/StringTables/ST_IC_UI.csv'));save(strings)
path=BASE+'Data/DataTable/Combat/DT_IC_Monster';backup(path)
table=u.load_asset(path)
assert u.DataTableFunctionLibrary.fill_data_table_from_csv_file(table,str(ROOT/'Data/Combat/DT_IC_Monster.csv'));save(table)
rows=json.loads(u.DataTableFunctionLibrary.export_data_table_to_json_string(table))
bosses={r['Name']:r for r in rows if r['Kind'] in ['RegionalBoss','FinalBoss']}
assert len(bosses)==17 and all(float(r['VisualScaleMultiplier'])==4.0 for r in bosses.values())
report['boss_dt_rows']=len(bosses)
(OUT/'AssetsApplied.json').write_text(json.dumps(report,ensure_ascii=False,indent=2),encoding='utf-8')
u.log('IC_HOUSE_ASSETS_APPLIED')

world=u.EditorLoadingAndSavingUtils.load_map(BASE+'World/Maps/L_NewOpenWorld');assert world
dirty_before={p.get_path_name() for p in u.EditorLoadingAndSavingUtils.get_dirty_map_packages()}
actors=u.get_editor_subsystem(u.EditorActorSubsystem).get_all_level_actors()
for a in actors:
    if isinstance(a,u.ICPlayerHouse):
        point=a.get_editor_property('house_point')
        report['houses'].append(dict(path=a.get_path_name(),transform=trans(a),point=point.get_path_name() if point else None,
             point_transform=trans(point) if point else None,offset=xyz(a.get_editor_property('plot_offset'))))
        assert HELPER.prepare_house_plot(a,u.Name('None'))
    if isinstance(a,u.ICWarpStone):
        arrival=a.get_editor_property('arrival_point');shape=a.get_editor_property('shape')
        report['portals'].append(dict(path=a.get_path_name(),class_path=a.get_class().get_path_name(),transform=trans(a),
            warp_id=str(a.get_effective_warp_id()),arrival=arrival.get_world_transform().export_text(),
            mesh=shape.get_editor_property('static_mesh').get_path_name()))
    if isinstance(a,u.ICEnemyBase) and str(a.get_editor_property('monster_id')) in bosses:
        mesh=a.get_component_by_class(u.SkeletalMeshComponent)
        report['bosses'].append(dict(path=a.get_path_name(),id=str(a.get_editor_property('monster_id')),
            transform=trans(a),guid=str(a.get_editor_property('placement_guid')),scale=xyz(mesh.get_editor_property('relative_scale3d')),
            mesh=mesh.get_skeletal_mesh_asset().get_path_name(),component_functions=[n for n in dir(mesh) if 'bounds' in n or 'world_scale' in n]))
report['actors']=len(actors)
(OUT/'LevelBefore.json').write_text(json.dumps(report,ensure_ascii=False,indent=2),encoding='utf-8')
if '-ICHouseWorldApply' in u.SystemLibrary.get_command_line():
    assert len(report['houses'])==1 and len(report['bosses'])==17, 'Expected one home and seventeen regional bosses'
    stable={a.get_path_name():trans(a) for a in actors}
    modified_worlds={world.get_path_name().split('.')[0]:world}
    home=next(a for a in actors if isinstance(a,u.ICPlayerHouse))
    homepoint=home.get_editor_property('house_point') or home
    offset=home.get_editor_property('plot_offset'); angle=math.radians(homepoint.get_actor_rotation().yaw)
    origin=homepoint.get_actor_location()+u.Vector(offset.x*math.cos(angle)-offset.y*math.sin(angle),offset.x*math.sin(angle)+offset.y*math.cos(angle),offset.z)
    # Only landscapes intersecting this house are candidates for the dedicated house edit layer.
    for a in actors:
        if isinstance(a,u.Landscape):
            center,extent=a.get_actor_bounds(False)
            if not(abs(origin.x-center.x)<=extent.x+10000 and abs(origin.y-center.y)<=extent.y+10000): continue
            levelworld=a.get_outer().get_outer()
            backup(levelworld.get_path_name().split('.')[0],'.umap')
    backup(BASE+'World/Maps/L_NewOpenWorld','.umap')
    for a in actors:
        if isinstance(a,u.ICPlayerHouse):
            assert HELPER.prepare_house_plot(a,u.Name('layer_01'))
            assert HELPER.smooth_house_plot_edges(a)
    for package in u.EditorLoadingAndSavingUtils.get_dirty_map_packages():
        # Only the current task's explicitly dirtied maps are saved below; no save-all.
        if package.get_path_name() in dirty_before: continue
        asset=u.load_asset(package.get_path_name())
        if isinstance(asset,u.World): modified_worlds[package.get_path_name()]=asset
    effects={
      'discovery_effect':BASE+'VFX/SampleVFX/Free/Free_Spells/VFX_Niagara/NS_Free_Spells_Shockwave',
      'discovery_ring_effect':BASE+'VFX/SampleVFX/Free/Free_Magic/VFX_Niagara/NS_Free_Magic_Circle2',
      'discovery_spark_effect':BASE+'VFX/SampleVFX/Free/Free_Magic/VFX_Niagara/NS_Free_Magic_Hit2'}
    assert all(u.load_asset(v) for v in effects.values())
    bps={}
    for a in actors:
        if not isinstance(a,u.ICWarpStone): continue
        path=a.get_class().get_path_name().split('.')[0]
        if path.startswith('/Game/') and path not in bps:
            backup(path);bp=u.load_asset(path);cdo=u.get_default_object(bp.generated_class())
            for prop,effect in effects.items(): cdo.set_editor_property(prop,u.load_asset(effect))
            u.BlueprintEditorLibrary.compile_blueprint(bp);save(bp);bps[path]=bp
    # Compilation may reconstruct instances; restore exact authored endpoints.
    bypath={a.get_path_name():a for a in u.get_editor_subsystem(u.EditorActorSubsystem).get_all_level_actors()}
    for prior in report['portals']:
        a=bypath[prior['path']]
        arrival=a.get_editor_property('arrival_point')
        keep=u.Transform();assert keep.import_text(prior['arrival'])
        # These are EditDefaultsOnly properties; recompiling the Blueprint above
        # propagates them to its instances without writing a forbidden override.
        a.refresh_portal_appearance();arrival.set_world_transform(keep,False,True)
        assert max(abs(x-y) for x,y in zip(xyz(arrival.get_world_location()),xyz(keep.translation))) < .05
        assert a.get_editor_property('shape').get_editor_property('static_mesh').get_name()=='SM_Farm_StonePost_01'
        assert str(a.get_effective_warp_id())==prior['warp_id']
    report['bosses_updated']=HELPER.refresh_regional_boss_visuals(world)
    assert report['bosses_updated']==17
    report['boss_visuals_after']=[]
    # Root positions/rotation/identifiers stay authored; the portal root's scale alone is decorative.
    for prior in report['bosses']:
        a=bypath[prior['path']]
        assert trans(a)==prior['transform'] and str(a.get_editor_property('placement_guid'))==prior['guid']
        mesh=a.get_component_by_class(u.SkeletalMeshComponent)
        report['boss_visuals_after'].append(dict(id=prior['id'],scale=xyz(mesh.get_editor_property('relative_scale3d'))))
    for a in actors:
        if not isinstance(a,u.ICWarpStone): assert trans(a)==stable[a.get_path_name()], a.get_path_name()
    for path,levelworld in modified_worlds.items():
        assert u.EditorLoadingAndSavingUtils.save_map(levelworld,path),path
    report['maps_saved']=list(modified_worlds)
    report['portal_blueprints']=list(bps)
    report['house_ground_flattened']=True
    (OUT/'WorldApplied.json').write_text(json.dumps(report,ensure_ascii=False,indent=2),encoding='utf-8')
    u.log('IC_HOUSE_WORLD_APPLIED')

(OUT/'LevelBefore.json').write_text(json.dumps(report,ensure_ascii=False,indent=2),encoding='utf-8')
u.log('IC_HOUSE_LEVEL_INSPECTED '+str({k:len(report[k]) for k in ['houses','portals','bosses']}))
if '-ICHouseRender' in u.SystemLibrary.get_command_line():
    u.SystemLibrary.quit_editor()
