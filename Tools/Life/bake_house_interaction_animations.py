"""Bake purpose-specific house interactions on the two in-game VRoid skeletons."""
import math
from pathlib import Path
import unreal as u

root = Path(u.Paths.convert_relative_path_to_full(u.Paths.project_dir()))
template = root/'Tools/Life/setup_life_animations.py'
text = template.read_text(encoding='utf-8')
# Reuse the exact project pose fitting routines without rerunning older retarget jobs.
utilities = text[text.index('def qmul('):text.index('ARM_BONES=')]
shared = dict(u=u,math=math,POSE=u.AnimPoseExtensions,EAL=u.EditorAssetLibrary,
              save=lambda asset: u.EditorAssetLibrary.save_loaded_asset(asset,False),REPORT={'sequences':[]})
exec(compile(utilities,str(template),'exec'),shared)
Rig = shared['Rig']
aim = shared['aim']
turn = shared['turn']
signed = shared['signed']
blend_pose = shared['blend_pose']
frame_axes = shared['frame_axes']
char_dir = shared['char_dir']
bake = shared['bake']
smooth = shared['smooth']

# Upper arm, forearm and head directions are in character space. More subtle movement
# stays below the reach and hand-washing beats so the upper body has time to settle.
poses = {
    'Switch': ((.61,.17,-.77),(.93,.04,.33),None,.09,39),
    'Slide': ((.56,.35,-.76),(.95,-.23,.23),None,.20,47),
    'ReachLow': ((.35,.24,-.90),(.90,-.02,-.36),None,.08,48),
    'Wash': ((.38,.18,-.91),(.82,-.19,-.43),((.38,-.18,-.91),(.83,.15,-.42)),.11,78),
    'Observe': ((.14,.30,-.94),(.64,-.53,-.55),None,.07,56),
}


def new_montage(path, clips, names):
    montage = u.ICCharacterSetupLibrary.create_sectioned_montage(
        path,clips,names,'None',.11,.18,1.0)
    assert montage and u.EditorAssetLibrary.save_loaded_asset(montage,False),path
    return montage


for gender,code in [('Male','M'),('Female','F')]:
    base = f'/Game/IsekaiClass/Animation/Player/Main{gender}/LifeAnim/'
    idle = u.load_asset(base+'AS_Life_ReadStanding_End_'+code)
    assert idle
    rig = Rig(idle)
    neutral = rig.sample(idle,idle.get_play_length()-.025)
    axes = frame_axes(rig,neutral)
    read_sequences = [u.load_asset(base+'AS_Life_ReadStanding_'+section+'_'+code)
                      for section in ('Start','Loop','End')]
    assert all(read_sequences)
    new_montage(base+'AM_House_Read_'+code,read_sequences,['Start','Loop','End'])
    for name,(upper,fore,left,shift,length) in poses.items():
        frames = []
        for i in range(length+1):
            time = i/length
            weight = smooth(time/.37)*smooth((1-time)/.35)
            posed = {key:[value[0],value[1],value[2]] for key,value in neutral.items()}
            arm = list(upper)
            hand = list(fore)
            if name=='Slide':
                lateral = smooth((time-.34)/.32)-.5
                arm[1] += lateral*shift
                hand[1] += lateral*.46
            if name=='Wash':
                oscillation = math.sin(time*math.tau*3)*.085
                hand[1] += oscillation
            for side, directions in [('R',(arm,hand)),('L',left)]:
                if not directions:
                    continue
                prefix = f'J_Bip_{side}_'
                aim(rig,posed,prefix+'UpperArm',prefix+'LowerArm',char_dir(axes,*directions[0]),weight)
                aim(rig,posed,prefix+'LowerArm',prefix+'Hand',char_dir(axes,*directions[1]),weight)
            look = -.15 if name=='Switch' else -.48 if name in ('Wash','Observe') else -.30
            desired = char_dir(axes,1,0,look)
            turn(rig,posed,'J_Bip_C_Neck',axes[1],
                 signed(rig,posed,'J_Bip_C_Neck','J_Adj_L_FaceEye',axes[1],desired)*9*weight)
            if name in ('Wash','Observe','ReachLow'):
                turn(rig,posed,'J_Bip_C_Chest',axes[1],
                     signed(rig,posed,'J_Bip_C_Chest','J_Bip_C_Head',axes[1],axes[0])*8.5*weight)
            frames.append(blend_pose(neutral,posed,1.0))
        sequence = bake(base+'AS_House_'+name+'_'+code,idle,rig,frames,'House interaction '+name)
        new_montage(base+'AM_House_'+name+'_'+code,[sequence],['Action'])
u.log('IC_HOUSE_INTERACTION_MONTAGES 12')
