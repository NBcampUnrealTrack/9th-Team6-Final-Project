"""Fit the existing chest Blueprint inside each historic spot, without moving the spot."""
import csv
import hashlib
import io
import json
import math
from pathlib import Path
import shutil
import sys
import unreal as u
sys.path.insert(0,str(Path(__file__).resolve().parent))
import verify_r01_home_restoration as review

def main():
    out=review.OUT;root=review.ROOT
    assert not (out/'ChestFit.json').exists()
    for rel in ['Content/IsekaiClass/World/Maps/L_NewOpenWorld.umap','Content/IsekaiClass/Data/DataTable/World/DT_IC_Anchor.uasset','Data/World/DT_IC_Anchor.csv']:
        dst=out/'BeforeChestFit'/rel;dst.parent.mkdir(parents=True,exist_ok=True);shutil.copy2(root/rel,dst)
    assert u.get_editor_subsystem(u.LevelEditorSubsystem).load_level(review.WORLD)
    world=u.get_editor_subsystem(u.UnrealEditorSubsystem).get_editor_world()
    actors=u.get_editor_subsystem(u.EditorActorSubsystem).get_all_level_actors()
    anchors={str(a.get_editor_property('AnchorID')):a for a in actors if isinstance(a,u.ICWorldAnchor)}
    audit=json.loads((out/'GeometryAudit.json').read_text(encoding='utf-8'))
    proposed=[]
    for ident in sorted(review.IDS):
        chest=next(a for a in actors if isinstance(a,u.ICNPCContainerActor) and str(a.get_editor_property('ContainerID'))=='CNT_'+ident+'_CHEST')
        pos=chest.get_actor_location()
        base_yaw=audit['candidates'][ident]['historical']['hit']['yaw']
        choice=None
        for scale in [.7,.65,.6,.55,.5,.45,.4]:
            for angle in [0,90,180,270,45,135,225,315,22.5,67.5,112.5,157.5]:
                yaw=base_yaw+angle;theta=math.radians(yaw);valid=True
                for x in [-132,-66,0,66,132]:
                    for y in [-76,-38,0,40,81]:
                        dx=(x*math.cos(theta)-y*math.sin(theta))*scale
                        dy=(x*math.sin(theta)+y*math.cos(theta))*scale
                        top=pos+u.Vector(dx,dy,95*scale+20);bottom=pos+u.Vector(dx,dy,-12)
                        hit=u.SystemLibrary.line_trace_single_for_objects(world,top,bottom,
                            [u.ObjectTypeQuery.ECC_WORLD_STATIC,u.ObjectTypeQuery.ECC_WORLD_DYNAMIC],False,[chest],u.DrawDebugTrace.NONE,True)
                        h=hit.to_dict() if hit else {}
                        if not h.get('blocking_hit') or not -5<=h['impact_point'].z-pos.z<=8 or h['impact_normal'].z<.9:
                            valid=False;break
                    if not valid:break
                if valid:choice=dict(npc=ident,position=review.vec(pos),scale=scale,yaw=yaw);break
            if choice:break
        assert choice,('Historic spot cannot accommodate a chest',ident)
        proposed.append((chest,anchors['ANC_'+ident+'_CHEST'],choice))
    table=u.load_asset('/Game/IsekaiClass/Data/DataTable/World/DT_IC_Anchor')
    rows=review.table('World/DT_IC_Anchor');by_id={r['ID']:r for r in rows}
    with (root/'Data/World/DT_IC_Anchor.csv').open(encoding='utf-8-sig',newline='') as f:
        reader=csv.DictReader(f);fields=reader.fieldnames;csv_rows=list(reader)
    csv_by_id={r['ID']:r for r in csv_rows}
    for chest,anchor,choice in proposed:
        chest.modify();anchor.modify()
        chest.set_actor_scale3d(u.Vector(choice['scale'],choice['scale'],choice['scale']))
        rotation=u.Rotator(yaw=choice['yaw'])
        chest.set_actor_rotation(rotation,False);anchor.set_actor_rotation(rotation,False)
        ident=str(anchor.get_editor_property('AnchorID'));q=anchor.get_actor_transform().rotation
        by_id[ident]['WorldTransform']['Rotation']={k:getattr(q,k.lower()) for k in ['X','Y','Z','W']}
        x,y,z=choice['position']
        csv_by_id[ident]['WorldTransform']=f'(Rotation=(X={q.x:.10f},Y={q.y:.10f},Z={q.z:.10f},W={q.w:.10f}),Translation=(X={x:.4f},Y={y:.4f},Z={z:.4f}),Scale3D=(X=1,Y=1,Z=1))'
    assert u.DataTableFunctionLibrary.fill_data_table_from_json_string(table,json.dumps(rows,ensure_ascii=False))
    assert u.EditorLoadingAndSavingUtils.save_packages([proposed[0][0].get_outermost(),table.get_outermost()],False)
    with (root/'Data/World/DT_IC_Anchor.csv').open('w',encoding='utf-8-sig',newline='') as f:
        writer=csv.DictWriter(f,fieldnames=fields);writer.writeheader();writer.writerows(csv_rows)
    (out/'ChestFit.json').write_text(json.dumps([p[2] for p in proposed],ensure_ascii=False,indent=2),encoding='utf-8')
    applied=json.loads((out/'Applied.json').read_text(encoding='utf-8'))
    for rel in applied['sha256']:applied['sha256'][rel]=hashlib.sha256((root/rel).read_bytes()).hexdigest()
    (out/'Applied.json').write_text(json.dumps(applied,ensure_ascii=False,indent=2),encoding='utf-8')
    review.main()

if __name__=='__main__':main()
