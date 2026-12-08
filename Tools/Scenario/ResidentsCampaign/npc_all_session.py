"""Read-only map audit, then all-resident live checks using an isolated save."""
import sys,time,runpy,traceback,json
from pathlib import Path
sys.path.insert(0,str(Path(__file__).resolve().parent))
from common import *
import unreal as u
OUT=WORK/'NPCAll/20261207_01';QUEUE=OUT/'Queue';QUEUE.mkdir(parents=True,exist_ok=True)
SCRIPTS=Path(__file__).resolve().parent
u.EditorPythonScripting.set_keep_python_script_alive(True)
assert u.get_editor_subsystem(u.LevelEditorSubsystem).load_level(WORLD)

def audit():
    tables=[]
    for folder,name in [('NPC','NPC'),('NPC','Schedule'),('NPC','NPCStorageProduction'),('World','Anchor'),('World','Home')]:
        relative=f'{folder}/DT_IC_{name}'
        live=u.load_asset('/Game/IsekaiClass/Data/DataTable/'+relative)
        assert live,relative
        staged=u.new_object(u.DataTable,name='ResidentAudit_'+name)
        assert u.DataTableFunctionLibrary.fill_data_table_from_csv_string(staged,(ROOT/f'Data/{relative}.csv').read_text(encoding='utf-8-sig'),live.get_editor_property('row_struct'))
        a={r['Name']:r for r in json.loads(u.DataTableFunctionLibrary.export_data_table_to_json_string(live))}
        b={r['Name']:r for r in json.loads(u.DataTableFunctionLibrary.export_data_table_to_json_string(staged))}
        keys=set(a)|set(b)
        mismatch=[k for k in sorted(keys) if a.get(k)!=b.get(k)]
        tables.append(dict(table=relative,csv_rows=len(b),dt_rows=len(a),mismatch=mismatch))
    world=u.get_editor_subsystem(u.UnrealEditorSubsystem).get_editor_world()
    objects=[]
    for cls in [u.ICLifeObjectActor,u.ICNPCContainerActor]:
        for actor in u.GameplayStatics.get_all_actors_of_class(world,cls):
            owner=str(actor.get_editor_property('OwnerNPCID'))
            if owner=='None':continue
            pos=actor.get_actor_location()
            row=dict(owner=owner,label=actor.get_actor_label(),path=actor.get_path_name(),location=[pos.x,pos.y,pos.z],kind=cls.__name__)
            if cls==u.ICLifeObjectActor:
                row.update(object_id=str(actor.get_editor_property('ObjectID')),object_type=str(actor.get_editor_property('ObjectType')),linked_anchor=str(actor.get_editor_property('LinkedAnchorID')))
            else:row.update(container_id=str(actor.get_editor_property('ContainerID')),pickup_only=actor.get_editor_property('bPickupOnly'),affinity=actor.get_editor_property('RequiredAffinity'))
            objects.append(row)
    write_json(OUT/'DataAudit.json',dict(tables=tables,objects=objects,csv_dt_equal=all(not x['mismatch'] for x in tables)))

audit()
started=time.monotonic();launched=False;busy=False
def tick(_):
    global launched,busy
    if busy or time.monotonic()-started<20:return
    if not launched:
        world=u.get_editor_subsystem(u.UnrealEditorSubsystem).get_editor_world()
        u.SystemLibrary.execute_console_command(world,'Automation RunTests IC.NPC.AllResidentLife')
        launched=True;write_json(OUT/'Launched.json',dict(launched=True));return
    for request in sorted(QUEUE.glob('*.request.json')):
        result=request.with_name(request.name.replace('.request.json','.result.json'))
        if result.exists():continue
        data=read_json(request)
        if data.get('quit'):
            write_json(result,dict(ok=True));u.unregister_slate_post_tick_callback(handle);u.SystemLibrary.quit_editor();return
        try:
            busy=True
            script=(SCRIPTS/data['script']).resolve();assert script.parent==SCRIPTS and script.suffix=='.py'
            runpy.run_path(str(script),run_name='npc_all_job')['main']()
            write_json(result,dict(ok=True))
        except Exception:write_json(result,dict(ok=False,error=traceback.format_exc()))
        finally:busy=False
        return
handle=u.register_slate_post_tick_callback(tick)
