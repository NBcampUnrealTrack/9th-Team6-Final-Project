"""Male/female life action animations (watering, cooking, crafting, sit, standing read).
Retargets approved 505/FreeAnimationLibrary sources with the existing player retargeters, bakes one sequence per
montage section into Main{Male,Female}/LifeAnim (RT_* retarget outputs are never modified), then builds
Start/Loop/End montages through UICCharacterSetupLibrary::CreateSectionedMontage.
Idempotent: retarget outputs are reused, baked sequences and montages are rewritten deterministically.
Does not touch profiles, maps, NPCs or the 13-character setup in Tools/Characters/setup_assets.py."""
import json
import math
from pathlib import Path
import unreal as u

ROOT=Path(u.Paths.convert_relative_path_to_full(u.Paths.project_dir()))
GAME='/Game/IsekaiClass'
OUT=ROOT/'Saved/LifeAnimation';OUT.mkdir(parents=True,exist_ok=True)
TOOLS=u.AssetToolsHelpers.get_asset_tools();EAL=u.EditorAssetLibrary;POSE=u.AnimPoseExtensions
REPORT={'retargets':{},'sequences':[],'montages':[],'seams':[]}
P505=GAME+'/Animation/SampleAnimation/505_Survival_Mocap_Animations/Animations_UE4/IP/'
PFREE=GAME+'/Animation/SampleAnimation/FreeAnimationLibrary/Animations/'

def save(asset):assert EAL.save_loaded_asset(asset,False),asset.get_path_name()

# ---------------------------------------------------------------- retarget (reuses the established helper)
helper_path=ROOT/'Tools/Characters/setup_assets.py';helper={}
exec(compile(helper_path.read_text(encoding='utf-8').split('\nif __name__ ==')[0],str(helper_path),'exec'),helper)
def life_source_rig(pack,mesh):
    path=GAME+'/Animation/Common/Retarget/IK_SRC_PlayerLife_'+mesh.get_name()
    rig=u.load_asset(path)
    if rig:return rig
    rig=TOOLS.create_asset(path.rsplit('/',1)[1],path.rsplit('/',1)[0],u.IKRigDefinition,u.IKRigDefinitionFactory())
    control=u.IKRigController.get_controller(rig)
    assert control.set_skeletal_mesh(mesh);assert control.apply_auto_generated_retarget_definition()
    save(rig);return rig
helper['source_rig']=life_source_rig
SOURCES={
    '505_Survival_Mocap_Animations':{
        'RepairStart':'Repair/IP_Repair_on_workbench_start','RepairLoop':'Repair/IP_Repair_on_workbench_loop','RepairEnd':'Repair/IP_Repair_on_workbench_end',
        'SawLoop':'Saw/IP_idle_saw_standing_loop',
        'SculptStart':'Idle/IP_idle_sculpt_start','SculptLoop':'Idle/IP_idle_sculpt_loop','SculptEnd':'Idle/IP_idle_sculpt_end',
        'SitDownA':'Transitions/IP_standed_to_sit_chair_01','SitDownB':'Transitions/IP_standed_to_sit_chair_02',
        'SitIdle':'Idle/IP_idle_sit_chair','StandUp':'Transitions/IP_sit_chair_to_standed',
        'ReadStart':'Idle/IP_idle_read_map_start','ReadLoop':'Idle/IP_idle_read_map_loop','ReadEnd':'Idle/IP_idle_read_map_end',
        'StandIdle':'Idle/IP_idle_standing_02',
    },
    'FreeAnimationLibrary':{'SitHandsKnees':'Update_2/Chair/AS_Sit_02'},
}
ROOTS={'505_Survival_Mocap_Animations':P505,'FreeAnimationLibrary':PFREE}
GENDERS=[('Male','M'),('Female','F')]
CLIPS={}
for gender,code in GENDERS:
    mesh=u.load_asset(GAME+f'/Player/SamplePlayer/{gender}/SK_Player_{code}');rig=u.load_asset(GAME+f'/Player/SamplePlayer/{gender}/IK_Player_{code}_Mannequin')
    assert mesh and rig,gender
    CLIPS[code]={}
    for pack,items in SOURCES.items():
        source={key:u.load_asset(ROOTS[pack]+rel) for key,rel in items.items()}
        assert all(source.values()),[k for k,v in source.items() if not v]
        out=helper['retarget'](pack,source,mesh,rig,GAME+f'/Animation/Player/Main{gender}/Life')
        CLIPS[code].update(out)
        REPORT['retargets'].setdefault(code,{}).update({k:v.get_path_name().split('.')[0] for k,v in out.items()})

# ---------------------------------------------------------------- quaternion math (Hamilton, matches FQuat)
def qmul(a,b):
    ax,ay,az,aw=a;bx,by,bz,bw=b
    return (aw*bx+ax*bw+ay*bz-az*by,aw*by-ax*bz+ay*bw+az*bx,aw*bz+ax*by-ay*bx+az*bw,aw*bw-ax*bx-ay*by-az*bz)
def qinv(q):return (-q[0],-q[1],-q[2],q[3])
def qnorm(q):
    n=math.sqrt(sum(c*c for c in q)) or 1.0;return tuple(c/n for c in q)
def qrot(q,v):
    x,y,z,w=q;tx=2*(y*v[2]-z*v[1]);ty=2*(z*v[0]-x*v[2]);tz=2*(x*v[1]-y*v[0])
    return (v[0]+w*tx+y*tz-z*ty,v[1]+w*ty+z*tx-x*tz,v[2]+w*tz+x*ty-y*tx)
def qaxis(axis,deg):
    a=math.radians(deg)*.5;s=math.sin(a);n=vnorm(axis);return (n[0]*s,n[1]*s,n[2]*s,math.cos(a))
def qslerp(a,b,t):
    d=sum(x*y for x,y in zip(a,b))
    if d<0:b=tuple(-c for c in b);d=-d
    if d>.9995:return qnorm(tuple(x+(y-x)*t for x,y in zip(a,b)))
    th=math.acos(max(-1,min(1,d)));s=math.sin(th)
    return tuple((math.sin((1-t)*th)*x+math.sin(t*th)*y)/s for x,y in zip(a,b))
def qangle(a,b):
    d=abs(sum(x*y for x,y in zip(a,b)));return math.degrees(2*math.acos(min(1,d)))
def vsub(a,b):return (a[0]-b[0],a[1]-b[1],a[2]-b[2])
def vadd(a,b):return (a[0]+b[0],a[1]+b[1],a[2]+b[2])
def vmul(a,s):return (a[0]*s,a[1]*s,a[2]*s)
def vdot(a,b):return a[0]*b[0]+a[1]*b[1]+a[2]*b[2]
def vcross(a,b):return (a[1]*b[2]-a[2]*b[1],a[2]*b[0]-a[0]*b[2],a[0]*b[1]-a[1]*b[0])
def vnorm(a):
    n=math.sqrt(vdot(a,a)) or 1.0;return (a[0]/n,a[1]/n,a[2]/n)
def vlerp(a,b,t):return tuple(x+(y-x)*t for x,y in zip(a,b))
def qbetween(a,b):
    a=vnorm(a);b=vnorm(b);c=vcross(a,b);w=1+vdot(a,b)
    if w<1e-6:
        perp=vnorm(vcross(a,(0,0,1) if abs(a[2])<.9 else (1,0,0)));return (perp[0],perp[1],perp[2],0.0)
    return qnorm((c[0],c[1],c[2],w))

# ---------------------------------------------------------------- pose IO
class Rig:
    def __init__(self,seq):
        # Track-name queries return lower-cased FNames; the pose keeps the skeleton's own casing.
        self.bones=[str(b) for b in POSE.get_bone_names(POSE.get_anim_pose_at_time(seq,0,u.AnimPoseEvaluationOptions()))]
        self.parent={}
        for b in self.bones:
            path=[str(p) for p in u.AnimationLibrary.find_bone_path_to_root(seq,b)]
            self.parent[b]=path[1] if len(path)>1 and path[1] in self.bones else None
        order=[];seen=set()
        def visit(b):
            if b in seen:return
            if self.parent[b]:visit(self.parent[b])
            seen.add(b);order.append(b)
        for b in self.bones:visit(b)
        self.order=order
        self.children={b:[c for c in self.bones if self.parent[c]==b] for b in self.bones}
    def sample(self,seq,t):
        opt=u.AnimPoseEvaluationOptions();opt.set_editor_property('evaluation_type',u.AnimDataEvalType.RAW)
        pose=POSE.get_anim_pose_at_time(seq,t,opt);local={}
        for b in self.bones:
            x=POSE.get_bone_pose(pose,b,u.AnimPoseSpaces.LOCAL)
            tr=x.translation;q=x.rotation;s=x.scale3d
            local[b]=[(tr.x,tr.y,tr.z),qnorm((q.x,q.y,q.z,q.w)),(s.x,s.y,s.z)]
        return local
    def world(self,local):
        w={}
        for b in self.order:
            p,q,s=local[b];par=self.parent[b]
            if par is None:w[b]=(p,q)
            else:
                pp,pq=w[par];w[b]=(vadd(pp,qrot(pq,p)),qnorm(qmul(pq,q)))
        return w
    def set_world_rot(self,local,w,bone,new_world_q):
        par=self.parent[bone];pq=w[par][1] if par else (0,0,0,1)
        local[bone][1]=qnorm(qmul(qinv(pq),new_world_q))

def frame_axes(rig,local):
    w=rig.world(local)
    right=vsub(w['J_Bip_R_UpperArm'][0],w['J_Bip_L_UpperArm'][0]);right=vnorm((right[0],right[1],0))
    fwd=vnorm(vcross(right,(0,0,1)))  # UE axes: X forward, Y right, Z up -> Y x Z = X
    return fwd,right,(0,0,1)
def char_dir(axes,f,r,z):
    fw,ri,up=axes;return vnorm(vadd(vadd(vmul(fw,f),vmul(ri,r)),vmul(up,z)))

# edit primitives (operate on a local pose dict, recomputing world as needed)
def aim(rig,local,bone,child,desired,weight=1.0):
    w=rig.world(local);cur=vsub(w[child][0],w[bone][0])
    full=qbetween(cur,desired);delta=qslerp((0,0,0,1),full,weight) if weight<=1 else qmul(full,qslerp((0,0,0,1),full,weight-1))
    rig.set_world_rot(local,w,bone,qnorm(qmul(delta,w[bone][1])))
def turn(rig,local,bone,axis,deg):
    if abs(deg)<1e-4:return
    w=rig.world(local);rig.set_world_rot(local,w,bone,qnorm(qmul(qaxis(axis,deg),w[bone][1])))
def signed(rig,local,bone,probe,axis,want):
    """Return +1/-1 so that turning `bone` about `axis` moves `probe` along `want`."""
    w=rig.world(local);before=w[probe][0];test={k:[v[0],v[1],v[2]] for k,v in local.items()}
    turn(rig,test,bone,axis,10);after=rig.world(test)[probe][0]
    return 1 if vdot(vsub(after,before),want)>=0 else -1
def blend_pose(a,b,t):
    return {k:[vlerp(a[k][0],b[k][0],t),qslerp(a[k][1],b[k][1],t),vlerp(a[k][2],b[k][2],t)] for k in a}
def mismatch(a,b,bones):
    return round(sum(qangle(a[k][1],b[k][1]) for k in bones),2),round(math.dist(a['J_Bip_C_Hips'][0],b['J_Bip_C_Hips'][0]),2)

def smooth(x):x=max(0.0,min(1.0,x));return x*x*(3-2*x)
def ease_out_back(x,overshoot=1.6):
    x=max(0.0,min(1.0,x));c=overshoot;return 1+(c+1)*(x-1)**3+c*(x-1)**2

# ---------------------------------------------------------------- baking
FPS=30
def new_sequence(path,template,frames):
    if not EAL.does_asset_exist(path):
        assert EAL.duplicate_asset(template.get_path_name().split('.')[0],path),path
    seq=u.load_asset(path);ctl=seq.get_editor_property('controller')
    ctl.open_bracket(u.Text('IC life bake'),False)
    ctl.set_frame_rate(u.FrameRate(FPS,1),False)
    ctl.set_number_of_frames(u.FrameNumber(frames),False)
    ctl.close_bracket(False)
    return seq
def bake(path,template,rig,poses,notes):
    """poses: list of local pose dicts, one per key (frames+1)."""
    seq=new_sequence(path,template,len(poses)-1);ctl=seq.get_editor_property('controller')
    ctl.open_bracket(u.Text('IC life bake keys'),False)
    for b in rig.bones:
        pos=[u.Vector(*p[b][0]) for p in poses];rot=[u.Quat(*p[b][1]) for p in poses];scl=[u.Vector(*p[b][2]) for p in poses]
        ctl.set_bone_track_keys(b,pos,rot,scl,False)
    ctl.close_bracket(False)
    seq.set_editor_property('enable_root_motion',False)
    save(seq)
    REPORT['sequences'].append({'path':path,'frames':len(poses)-1,'seconds':round((len(poses)-1)/FPS,3),'notes':notes})
    return seq
def sample_all(rig,seq):
    n=u.AnimationLibrary.get_num_frames(seq);length=seq.get_play_length()
    return [rig.sample(seq,min(length,i/FPS)) for i in range(int(round(length*FPS))+1)]

ARM_BONES=['J_Bip_R_UpperArm','J_Bip_R_LowerArm','J_Bip_R_Hand','J_Bip_L_UpperArm','J_Bip_L_LowerArm','J_Bip_L_Hand']
MAJOR=['J_Bip_C_Hips','J_Bip_C_Spine','J_Bip_C_Chest','J_Bip_C_Neck','J_Bip_C_Head']+ARM_BONES+['J_Bip_L_UpperLeg','J_Bip_R_UpperLeg','J_Bip_L_LowerLeg','J_Bip_R_LowerLeg']
FADE=int(.35*FPS);FADE_LONG=int(.6*FPS)
def fade_len(a,b):return FADE_LONG if mismatch(a,b,MAJOR)[0]>60 else FADE

def fade_tail_to(frames,target,label):
    """Bake a smooth handoff into the last FADE frames so the next section starts without a pop."""
    REPORT['seams'].append({'seam':label,'before_deg_cm':mismatch(frames[-1],target,MAJOR)})
    n=len(frames);k=min(fade_len(frames[-1],target),n-1)
    for i in range(n-k,n):frames[i]=blend_pose(frames[i],target,smooth((i-(n-k)+1)/k))
    return frames
def fade_head_from(frames,source,label):
    REPORT['seams'].append({'seam':label,'before_deg_cm':mismatch(source,frames[0],MAJOR)})
    k=min(fade_len(source,frames[0]),len(frames)-1)
    for i in range(k):frames[i]=blend_pose(source,frames[i],smooth(i/k))
    return frames
def loop_seam(frames,label):
    REPORT['seams'].append({'seam':label,'before_deg_cm':mismatch(frames[-1],frames[0],MAJOR)})
    return fade_tail_to(frames,frames[0],label+' (closed)')

# ---------------------------------------------------------------- per-gender variants
VARIANTS={
    # anime-style tuning: quick anticipation, readable key pose, small overshoot/settle on lift
    'M':{'water':{'upper':(.35,.15,-.92),'fore':(.85,.10,-.25),'left':None,'tilt':30,'tilt_amp':8,'lean':8,'period':2.0,'lift':.8,'lower':.8},
         'cook':None,'read':None,'rate':{'Watering':1.0,'Cooking':1.0,'Crafting':1.0,'Sit':1.0,'ReadStanding':1.0}},
    'F':{'water':{'upper':(.20,.08,-.97),'fore':(.90,.0,.05),'left':((.30,-.05,-.95),(.75,.60,0.0)),'tilt':22,'tilt_amp':6,'lean':4,'period':1.6,'lift':.7,'lower':.7},
         'cook':{'amp':.7,'elbow_in':6,'fore_up':8,'head_up':5},
         'read':{'amp':1.0,'elbow_in':8,'fore_up':10,'head_up':6},
         # knees/feet together while seated (skirt modesty); scaled by sit depth
         'sit':{'knee_gap':12.0,'foot_gap':14.0},
         'rate':{'Watering':1.0,'Cooking':1.1,'Crafting':1.0,'Sit':1.0,'ReadStanding':.9}},
}

def apply_offsets(rig,local,axes,cfg,weight):
    if not cfg or weight<=0:return local
    fw,ri,up=axes;w=rig.world(local);center=w['J_Bip_C_Spine'][0]
    for side in 'LR':
        ua=f'J_Bip_{side}_UpperArm';la=f'J_Bip_{side}_LowerArm';hand=f'J_Bip_{side}_Hand'
        inward=vnorm(vsub((center[0],center[1],0),(w[la][0][0],w[la][0][1],0)))
        turn(rig,local,ua,fw,signed(rig,local,ua,la,fw,inward)*cfg['elbow_in']*weight)
        turn(rig,local,la,ri,signed(rig,local,la,hand,ri,up)*cfg['fore_up']*weight)
    turn(rig,local,'J_Bip_C_Head',ri,signed(rig,local,'J_Bip_C_Head','J_Adj_L_FaceEye',ri,up)*cfg['head_up']*weight)
    return local

def close_legs(code,frames,stand_h,seat_h,cfg):
    """Bring knees/feet toward the midline in proportion to sit depth (standing frames stay untouched)."""
    if not cfg:return frames
    rig=RIGS[code]
    for local in frames:
        w=rig.world(local);depth=smooth((stand_h-w['J_Bip_C_Hips'][0][2])/max(1.0,stand_h-seat_h))
        if depth<=0:continue
        _,ri,_=frame_axes(rig,local)
        center=vmul(vadd(w['J_Bip_L_UpperLeg'][0],w['J_Bip_R_UpperLeg'][0]),.5)
        for side,sgn in (('L',-1),('R',1)):
            for top,low,gap in ((f'J_Bip_{side}_UpperLeg',f'J_Bip_{side}_LowerLeg',cfg['knee_gap']),(f'J_Bip_{side}_LowerLeg',f'J_Bip_{side}_Foot',cfg['foot_gap'])):
                w=rig.world(local);lat=vdot(vsub(w[low][0],center),ri);want=sgn*gap*.5
                if abs(lat)<=abs(want):continue
                target=vadd(w[low][0],vmul(ri,(want-lat)*depth))
                aim(rig,local,top,low,vsub(target,w[top][0]),1.0)
    REPORT.setdefault('legs',[]).append({'code':code,'stand_hips':round(stand_h,1),'seat_hips':round(seat_h,1),**cfg})
    return frames

def amplitude(frames,ref,bones,a):
    for f in frames:
        for b in bones:f[b][1]=qslerp(ref[b][1],f[b][1],a)
    return frames

def section_weights(n,mode):
    if mode=='in':return [smooth(i/max(1,n-1)) for i in range(n)]
    if mode=='out':return [1-smooth(i/max(1,n-1)) for i in range(n)]
    return [1.0]*n

def styled(code,key,frames,cfg,mode):
    if not cfg:return frames
    rig=RIGS[code];axes=frame_axes(rig,frames[0])
    if mode=='loop' and cfg.get('amp',1)<1:frames=amplitude(frames,frames[0],ARM_BONES,cfg['amp'])
    weights=section_weights(len(frames),{'start':'in','end':'out'}.get(mode,'hold'))
    return [apply_offsets(rig,f,axes,cfg,wt) for f,wt in zip(frames,weights)]

def watering(code,base_pose):
    """Authored on the target skeleton (no source clip pours water): hold can, tilt/pour loop, restore."""
    cfg=VARIANTS[code]['water'];rig=RIGS[code];axes=frame_axes(rig,base_pose);fw,ri,up=axes
    def pose(lift,tilt,sway):
        local={k:[v[0],v[1],v[2]] for k,v in base_pose.items()}
        turn(rig,local,'J_Bip_C_Spine',ri,signed(rig,local,'J_Bip_C_Spine','J_Bip_C_Head',ri,fw)*cfg['lean']*min(lift,1.0))
        aim(rig,local,'J_Bip_R_UpperArm','J_Bip_R_LowerArm',char_dir(axes,*cfg['upper']),lift)
        aim(rig,local,'J_Bip_R_LowerArm','J_Bip_R_Hand',char_dir(axes,*cfg['fore']),lift)
        if cfg['left']:
            aim(rig,local,'J_Bip_L_UpperArm','J_Bip_L_LowerArm',char_dir(axes,*cfg['left'][0]),lift)
            aim(rig,local,'J_Bip_L_LowerArm','J_Bip_L_Hand',char_dir(axes,*cfg['left'][1]),lift)
        down=signed(rig,local,'J_Bip_R_Hand','J_Bip_R_Middle1',ri,(-up[0],-up[1],-up[2]))
        turn(rig,local,'J_Bip_R_Hand',ri,down*tilt)
        turn(rig,local,'J_Bip_C_Chest',up,sway)
        return local
    lift_n=int(cfg['lift']*FPS);loop_n=int(cfg['period']*FPS);low_n=int(cfg['lower']*FPS);T0=cfg['tilt']
    start=[]
    for i in range(lift_n+1):
        x=i/lift_n;lift=ease_out_back(min(1,x/.7));tilt=T0*smooth((x-.6)/.4)
        start.append(pose(lift,tilt,0))
    loop=[pose(1.0,T0+cfg['tilt_amp']*math.sin(2*math.pi*i/loop_n),2.0*math.sin(2*math.pi*i/loop_n)) for i in range(loop_n+1)]
    end=[]
    for i in range(low_n+1):
        x=i/low_n;end.append(pose(1-smooth((x-.3)/.7),T0*(1-smooth(x/.45)),0))
    return start,loop,end

# ---------------------------------------------------------------- build
RIGS={}
MONTAGES={}
for gender,code in GENDERS:
    clips=CLIPS[code];RIGS[code]=Rig(clips['StandIdle']);rig=RIGS[code]
    folder=GAME+f'/Animation/Player/Main{gender}/LifeAnim'
    template=clips['StandIdle'];V=VARIANTS[code]
    def out(name):return f'{folder}/AS_Life_{name}_{code}'
    built={}
    # Watering (authored)
    s,l,e=watering(code,rig.sample(clips['StandIdle'],0))
    built['Watering']=[bake(out('Watering_Start'),template,rig,s,'authored lift+tilt, ease-out-back overshoot'),
                       bake(out('Watering_Loop'),template,rig,l,'authored pour loop (sin tilt+chest sway, closed)'),
                       bake(out('Watering_End'),template,rig,e,'authored restore')]
    # Cooking: standing sculpt base, female amplitude/elbow/hand-height/head offsets
    cs,cl,ce=[sample_all(rig,clips[k]) for k in ('SculptStart','SculptLoop','SculptEnd')]
    cs=styled(code,'cook',cs,V['cook'],'start');cl=styled(code,'cook',cl,V['cook'],'loop');ce=styled(code,'cook',ce,V['cook'],'end')
    cs=fade_tail_to(cs,cl[0],f'{code} Cooking Start->Loop');cl=loop_seam(cl,f'{code} Cooking Loop->Loop');ce=fade_head_from(ce,cl[-1],f'{code} Cooking Loop->End')
    built['Cooking']=[bake(out('Cooking_Start'),template,rig,cs,'IP_idle_sculpt_start'),bake(out('Cooking_Loop'),template,rig,cl,'IP_idle_sculpt_loop'),bake(out('Cooking_End'),template,rig,ce,'IP_idle_sculpt_end')]
    # Crafting: male hammer loop, female saw loop between shared repair start/end
    ks,ke=sample_all(rig,clips['RepairStart']),sample_all(rig,clips['RepairEnd'])
    kl=sample_all(rig,clips['RepairLoop' if code=='M' else 'SawLoop'])
    ks=fade_tail_to(ks,kl[0],f'{code} Crafting Start->Loop');kl=loop_seam(kl,f'{code} Crafting Loop->Loop');ke=fade_head_from(ke,kl[-1],f'{code} Crafting Loop->End')
    built['Crafting']=[bake(out('Crafting_Start'),template,rig,ks,'IP_Repair_on_workbench_start'),
                       bake(out('Crafting_Loop'),template,rig,kl,'IP_Repair_on_workbench_loop' if code=='M' else 'IP_idle_saw_standing_loop'),
                       bake(out('Crafting_End'),template,rig,ke,'IP_Repair_on_workbench_end')]
    # Sit: different sit-down source and seated idle per gender, shared stand-up
    # SitDownA (IP_standed_to_sit_chair_01) turns the Root 180 deg (faces the chair, then turns to sit), which read as
    # "turn away then snap back to front" next to front-facing seated idles. Both genders use the non-turning SitDownB.
    ss=sample_all(rig,clips['SitDownB'])
    sl=sample_all(rig,clips['SitIdle' if code=='M' else 'SitHandsKnees'])
    se=sample_all(rig,clips['StandUp'])
    # Seated idles come from different packs; put the seated hips over the same seat point (XY only, feet keep height).
    w_end=rig.world(ss[-1])['J_Bip_C_Hips'][0];w_loop=rig.world(sl[0])['J_Bip_C_Hips'][0]
    shift=(w_end[0]-w_loop[0],w_end[1]-w_loop[1],0.0)
    for f in sl:f['Root'][0]=vadd(f['Root'][0],shift)
    REPORT.setdefault('seat_align',[]).append({'code':code,'shift_cm':[round(c,1) for c in shift]})
    if V.get('sit'):
        stand_h=rig.world(ss[0])['J_Bip_C_Hips'][0][2];seat_h=rig.world(sl[0])['J_Bip_C_Hips'][0][2]
        ss,sl,se=[close_legs(code,f,stand_h,seat_h,V['sit']) for f in (ss,sl,se)]
    ss=fade_tail_to(ss,sl[0],f'{code} Sit Start->Loop');sl=loop_seam(sl,f'{code} Sit Loop->Loop');se=fade_head_from(se,sl[-1],f'{code} Sit Loop->End')
    built['Sit']=[bake(out('Sit_Start'),template,rig,ss,'IP_standed_to_sit_chair_02'),
                  bake(out('Sit_Loop'),template,rig,sl,'IP_idle_sit_chair' if code=='M' else 'AS_Sit_02'),
                  bake(out('Sit_End'),template,rig,se,'IP_sit_chair_to_standed')]
    # Read standing: read-map base, female book higher/elbows in/head up
    rs,rl,re_=[sample_all(rig,clips[k]) for k in ('ReadStart','ReadLoop','ReadEnd')]
    rs=styled(code,'read',rs,V['read'],'start');rl=styled(code,'read',rl,V['read'],'loop');re_=styled(code,'read',re_,V['read'],'end')
    rs=fade_tail_to(rs,rl[0],f'{code} Read Start->Loop');rl=loop_seam(rl,f'{code} Read Loop->Loop');re_=fade_head_from(re_,rl[-1],f'{code} Read Loop->End')
    built['ReadStanding']=[bake(out('ReadStanding_Start'),template,rig,rs,'IP_idle_read_map_start'),bake(out('ReadStanding_Loop'),template,rig,rl,'IP_idle_read_map_loop'),
                           bake(out('ReadStanding_End'),template,rig,re_,'IP_idle_read_map_end')]
    for action,seqs in built.items():
        path=f'{folder}/AM_Life_{action}_{code}'
        montage=u.ICCharacterSetupLibrary.create_sectioned_montage(path,seqs,['Start','Loop','End'],'Loop',.2,.25,V['rate'][action])
        assert montage,path;save(montage)
        MONTAGES[f'{action}_{code}']=path
        REPORT['montages'].append({'path':path,'rate':V['rate'][action],'sections':[{'name':n,'seq':s.get_path_name().split('.')[0],'seconds':round(s.get_play_length(),3)} for n,s in zip(['Start','Loop','End'],seqs)]})
(OUT/'Setup.json').write_text(json.dumps(REPORT,ensure_ascii=False,indent=1),encoding='utf-8')
u.log('LIFE_ANIMATIONS_SETUP_OK %d montages'%len(MONTAGES))
