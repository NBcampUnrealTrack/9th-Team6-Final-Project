"""Place missing regional life actors and landscape-confirmed foliage in L_NewOpenWorld."""
import json
import math
from pathlib import Path
import re
import sys

import unreal as u

sys.path.insert(0, str(Path(__file__).resolve().parent))
from apply_atlas_first_slice import ASSETS, DATA, GAME, ROOT, SAVED, SOURCE, TABLES, WORLD
from apply_atlas_first_slice import backup, data_table, dump_csv, read_csv
from apply_atlas_water_schedule import index_rows


ASSET_PATH = GAME + '/Life/Rebuild/AtlasFoliage'
RESOURCES = 'Life/DT_IC_Resource'
PRODUCTION = 'Life/DT_IC_Production'
ITEMS = 'Items/DT_IC_Item'
REGISTRY = 'Registry/DT_IC_IDRegistry'
STRINGS = 'StringTables/ST_IC_Definitions'
TIMBER = {
    'R16': ('설산 서리전나무', '설산 전나무 벌목', 'PureNature_Glacier/Models/Trees/SnowFir/SM_SnowFir2'),
    'R17': ('용암 협곡 그을린 목재', '협곡 고사목 벌목', 'PureNature_Volcano/Models/Trees/Burntree/SM_Burntree3')
}
FOLIAGE_TYPE = {'Gathering': 'gather', 'Mining': 'mine', 'Woodcutting': 'wood'}


def string_array(values):
    return '(' + ','.join(f'"{value}"' for value in values) + ')'


def optional_asset(path):
    return u.load_asset(path) if path and path != 'None' else None


def timber_tables():
    sheets = {path:index_rows(path + '.csv') for path in (RESOURCES, PRODUCTION, ITEMS, REGISTRY, STRINGS)}
    mappings = {name: rows for name, (_,rows) in sheets.items()}
    strings = mappings[STRINGS]
    for region, (label, action, mesh_name) in TIMBER.items():
        resource_id, job_id, item_id = ('RES_NEW_TREE_' + region, 'PRD_NEW_TREE_' + region, 'ITM_NEW_TREE_' + region)
        mesh = GAME + '/World/SampleLevel/' + mesh_name
        assert optional_asset(mesh)
        mesh_property = mesh + '.' + mesh.rsplit('/',1)[-1]
        yields = f'((ItemID="{item_id}",Count=1))'
        resource = dict(mappings[RESOURCES]['RES_NEW_TREE_R15'])
        resource.update({'---':resource_id, 'ID':resource_id, 'RegionID':region, 'ProductionID':job_id,
                         'NameKey':resource_id+'.NAME', 'AvailableMesh':mesh_property, 'Yields':yields})
        production = dict(mappings[PRODUCTION]['PRD_NEW_TREE_R15'])
        production.update({'---':job_id, 'ID':job_id, 'Results':yields, 'NameKey':job_id+'.NAME'})
        item = dict(mappings[ITEMS]['ITM_NEW_TREE_R15'])
        loc = TABLES + 'StringTables/ST_IC_Definitions.ST_IC_Definitions'
        item.update({'---':item_id, 'ID':item_id, 'ItemID':item_id, 'NameKey':item_id+'.NAME',
                     'DisplayName':f'LOCTABLE("{loc}", "{item_id}.NAME")'})
        for path, previous, entry in ((RESOURCES,'RES_NEW_TREE_R15',resource), (PRODUCTION,'PRD_NEW_TREE_R15',production),
                                      (ITEMS,'ITM_NEW_TREE_R15',item)):
            ident = entry['ID']
            mappings[path][ident] = entry
            registered = dict(mappings[REGISTRY][previous])
            registered.update({'---':ident,'ID':ident,'RegionID':region,'NameKey':ident+'.NAME','Notes':'Atlas regional timber'})
            mappings[REGISTRY][ident] = registered
        for key, text in ((resource_id+'.NAME',label),(item_id+'.NAME',label),(job_id+'.NAME',action)):
            strings[key] = {'Key':key,'SourceString':text}
    return sheets


def audit():
    levels = u.get_editor_subsystem(u.LevelEditorSubsystem)
    assert levels.load_level(WORLD) and levels.set_current_level_by_name(WORLD.rsplit('/',1)[-1])
    world = u.get_editor_subsystem(u.UnrealEditorSubsystem).get_editor_world()
    actor_api = u.get_editor_subsystem(u.EditorActorSubsystem)
    world_actors = actor_api.get_all_level_actors()
    life = {}
    for actor in world_actors:
        if isinstance(actor,u.ICLifeActor):
            ident = str(actor.get_editor_property('definition_id'))
            if ident.startswith('RES_NEW_'):
                life.setdefault(ident,actor)
    return world, actor_api, world_actors, life


def placer(world, actor_api, actors, life, rows):
    candidates = json.loads((SAVED/'atlas-ground-candidates.json').read_text(encoding='utf-8'))
    hints = json.loads((ROOT/'Saved/LifeRebuild/Placement.json').read_text(encoding='utf-8'))
    hint_locations = {entry['id'][4:]:entry['location'][:2] for entry in hints['placed']}
    chests = [actor.get_actor_location() for actor in actors if isinstance(actor,u.ICTreasureChest)]
    blocked = [(value.x,value.y,350) for value in chests]
    for actor in life.values():
        point=actor.get_actor_location()
        blocked.append((point.x,point.y,380))
    water = []
    for area in json.loads((DATA/'Life/FishingWaterAreas.json').read_text(encoding='utf-8-sig')):
        for patch in area['patches']:
            outline = patch['outline']
            xs,ys = zip(*outline)
            water.append((min(xs),max(xs),min(ys),max(ys),outline,patch['z'],patch.get('slope',[0,0])))

    def ground(x,y,minimum=.75):
        hits = u.SystemLibrary.line_trace_multi_for_objects(world,u.Vector(x,y,40000),u.Vector(x,y,-40000),
            [u.ObjectTypeQuery.ECC_WORLD_STATIC], False, [], u.DrawDebugTrace.NONE, True)
        for hit in hits or []:
            shape = hit.to_dict()
            if not isinstance(shape['hit_actor'], u.LandscapeProxy) or shape['impact_normal'].z < minimum:
                continue
            location = shape['impact_point']
            for left,right,bottom,top,outline,base,(gx,gy) in water:
                if not left<=x<=right or not bottom<=y<=top:
                    continue
                surface = base+(x-outline[0][0])*gx+(y-outline[0][1])*gy
                if location.z > surface+12:
                    continue
                ring = outline[1:]+outline[:1]
                crossed = sum((y1>y)!=(y2>y) and x < x1+(x2-x1)*(y-y1)/(y2-y1)
                              for (x1,y1),(x2,y2) in zip(outline,ring))
                if crossed % 2:
                    return None
            return location
        return None

    missing = [row for ident,row in rows.items() if ident not in life]
    planned = []
    step_xys = [(0,0),(-350,0),(0,350),(350,0),(0,-350),(570,340),(-570,340),(570,-340),(-570,-340)]
    indices = {}
    for row in missing:
        ident,region,activity = row['ID'],row['RegionID'],row['Activity']
        steps = candidates[region]
        center = tuple(sum(step[i] for step in steps)/len(steps) for i in range(2))
        key = (region,activity)
        count = indices.get(key,0)
        indices[key]=count+1
        angle = (count * 2.39996) + {'Gathering':.2,'Mining':1.5,'Woodcutting':2.7}[activity]
        radius = 3200 + (count % 4)*1825
        aim = (center[0]+math.cos(angle)*radius, center[1]+math.sin(angle)*radius)
        old = hint_locations.get(ident)
        if old and any(math.dist(old,cell)<2300 for cell in steps):
            aim = old
        nearby = [(aim[0]+dx,aim[1]+dy) for dx,dy in step_xys]
        nearby.extend(sorted(steps,key=lambda candidate: math.dist(aim,candidate)))
        for x,y in nearby:
            if any(math.hypot(x-a,y-b)<r for a,b,r in blocked):
                continue
            if (position := ground(x,y)) is not None:
                cls = u.load_class(None,row['ResourceActorClass'])
                assert cls, ident
                planned.append((row,cls,position))
                blocked.append((x,y,550 if activity=='Woodcutting' else 380))
                break
        else:
            raise RuntimeError(f'No dry ground for {ident} in {region}')

    for row, cls, location in planned:
        ident = row['ID']
        actor = actor_api.spawn_actor_from_class(cls,location,u.Rotator())
        assert actor and actor.get_outermost().get_name()==WORLD,ident
        point = 'PNT_' + ident
        actor.set_actor_label(point)
        actor.set_folder_path('Atlas/' + row['RegionID'] + '/Resources')
        actor.set_editor_property('definition_id',u.Name(ident))
        actor.set_editor_property('point_id',u.Name(point))
        mesh = optional_asset(row['AvailableMesh'])
        if mesh:
            actor.get_editor_property('visual_mesh').set_static_mesh(mesh)
        life[ident] = actor
    return ground, len(planned)


def add_group(world,settings,key,mesh_path,x,y,count,ground,scale):
    mesh = optional_asset(mesh_path)
    assert mesh, (key,mesh_path)
    path = ASSET_PATH + '/FT_' + key
    existing = ASSETS.does_asset_exist(path)
    foliage = u.load_asset(path) if existing else u.AssetToolsHelpers.get_asset_tools().create_asset(
        'FT_' + key,ASSET_PATH,u.FoliageType_InstancedStaticMesh,u.FoliageType_InstancedStaticMeshFactory())
    assert foliage
    foliage.set_editor_property('mesh',mesh)
    assert ASSETS.save_loaded_asset(foliage,False)
    transforms = []
    for i in range(12):
        angle=i*2.39996
        extent=130+(i%4)*55
        position=ground(x+math.cos(angle)*extent,y+math.sin(angle)*extent)
        if not position:
            continue
        ratio=scale*(.9+(i%3)*.11)
        transforms.append(u.Transform(location=position,rotation=u.Rotator(0,i*51,0),
                                      scale=u.Vector(ratio,ratio,ratio)))
        if len(transforms)==count:
            break
    assert len(transforms)==count,(key,len(transforms))
    tag=u.Name('AtlasFoliage_'+key)
    tags=list(settings.tags)
    if tag not in tags:
        u.InstancedFoliageActor.add_instances(world,foliage,transforms)
        settings.set_editor_property('tags',[*tags,tag])
    return dict(id='FOL_'+key, definition=mesh_path,cm=[round(x,2),round(y,2)],
                instances=count, verified=True)


def decorate(world, life, definitions, ground):
    if not ASSETS.does_directory_exist(ASSET_PATH):
        assert ASSETS.make_directory(ASSET_PATH)
    settings=world.get_world_settings()
    output=[]
    for number in range(1,18):
        region=f'R{number:02d}'
        for activity, track in FOLIAGE_TYPE.items():
            options=[(key,row) for key,row in definitions.items() if row['RegionID']==region and row['Activity']==activity
                     and row['AvailableMesh'] not in ('','None')]
            if not options:
                continue
            ident,row=options[0]
            location=life[ident].get_actor_location()
            scale={'Gathering':.75,'Mining':.29,'Woodcutting':.48}[activity]
            group=add_group(world,settings,region+'_'+track,row['AvailableMesh'],location.x,location.y,
                            3,ground,scale)
            output.append(dict(group,region=region,layer=track,name=ident))
    flower = GAME+'/World/SampleLevel/DreamscapeSeries/DreamscapeFarm/Meshes/Foliage/Flowers/SM_Farm_Flower_Patch_Stem_01'
    fern = GAME+'/World/SampleLevel/PureNature_Redwood/Models/Plants/SM_ThinFern2'
    for key,mesh,x,y,count,label,color in (
        ('R01_DANDELION',flower,-51340,627810,5,'민들레 · 둑길','#f28b26'),
        ('R01_DANDELION_NE',flower,-50660,630010,3,'민들레 · 북동 둔덕','#f28b26'),
        ('R01_DANDELION_S',flower,-56190,628140,4,'민들레 · 남쪽 호숫길','#f28b26'),
        ('R01_FERN',fern,-54700,628720,4,'고사리 · 남서 갈림길','#ae62dd')
    ):
        record=add_group(world,settings,key,mesh,x,y,count,ground,.83)
        output.append(dict(record,region='R01',layer='gather',name=label,color=color))
    return output


def apply():
    sheets=timber_tables()
    fields=[f'Data/{path}.csv' for path in sheets]+[f'Content/IsekaiClass/Data/DataTable/{path}.uasset' for path in sheets]
    fields+=['Content/IsekaiClass/World/Maps/L_NewOpenWorld.umap']
    backup(fields)
    resources={ident:row for ident,row in sheets[RESOURCES][1].items() if ident.startswith('RES_NEW_')
               and row['bDeprecated']!='True' and row['bTestOnly']!='True'}
    world,actor_api,actors,life=audit()
    ground,added=placer(world,actor_api,actors,life,resources)
    assert set(resources)<=set(life)
    groups=decorate(world,life,resources,ground)
    imported=[]
    for path,(cols,records) in sheets.items():
        if path==STRINGS:
            file=SAVED/'StagedTimberStrings.csv'
            file.write_text(dump_csv(cols,list(records.values())),encoding='utf-8-sig',newline='')
            asset=u.load_asset(TABLES+path)
            assert u.ICBlueprintMaintenanceLibrary.import_ui_strings(asset,str(file))
            imported.append(asset)
        else:
            imported.append(data_table(path,cols,list(records.values())))
    assert u.EditorLoadingAndSavingUtils.save_packages([world.get_outermost()],False)
    for asset in imported:
        assert ASSETS.save_loaded_asset(asset,False),asset.get_path_name()
    for path,(cols,records) in sheets.items():
        (DATA/(path+'.csv')).write_text(dump_csv(cols,list(records.values())),encoding='utf-8-sig',newline='')
    import csv
    for language in ('English','Japanese'):
        file=ROOT/f'Content/IsekaiClass/Localization/{language}.json'
        catalogue=json.loads(file.read_text(encoding='utf-8-sig'))
        with (DATA/f'Localization/{language}_AtlasTimber.tsv').open(encoding='utf-8-sig',newline='') as stream:
            catalogue.update(csv.reader(stream,delimiter='\t'))
        file.write_text(json.dumps(dict(sorted(catalogue.items())),ensure_ascii=False,indent=2)+'\n',encoding='utf-8')
    output=[]
    for ident,row in resources.items():
        actor=life[ident]
        xy=actor.get_actor_location()
        output.append(dict(definition=ident,id=str(actor.get_editor_property('point_id')),region=row['RegionID'],
                           layer=FOLIAGE_TYPE[row['Activity']],cm=[round(i,2) for i in (xy.x,xy.y,xy.z)]))
    (SOURCE/'LifeWorldPlaced.json').write_text(json.dumps(dict(map=WORLD,points=output,foliage=groups),ensure_ascii=False,indent=2)+'\n',encoding='utf-8')
    u.log(f'IC_ATLAS_WORLD_LIFE_SAVED {len(output)} resources ({added} new), {len(groups)} foliage groups')


if __name__=='__main__':
    apply()
