"""Import the approved green cross / purple skull HUD icons, preserving alpha.
Run using UnrealEditor-Cmd <project> -run=pythonscript -script=<this file>.
Only assets under UI/Status are changed; gameplay definition tables are untouched.
"""
from pathlib import Path
import unreal as u

root = Path(u.Paths.convert_relative_path_to_full(u.Paths.project_dir()))
destination = '/Game/IsekaiClass/UI/Status'
for name in ('T_UI_Buff_Cross', 'T_UI_Debuff_Skull'):
    source = root / 'Content/IsekaiClass/UI/Status/Source' / (name + '.png')
    assert source.is_file(), source
    task = u.AssetImportTask()
    task.set_editor_property('filename', str(source))
    task.set_editor_property('destination_path', destination)
    task.set_editor_property('destination_name', name)
    task.set_editor_property('automated', True)
    task.set_editor_property('replace_existing', True)
    task.set_editor_property('save', False)
    u.AssetToolsHelpers.get_asset_tools().import_asset_tasks([task])
    texture = u.load_asset(destination + '/' + name)
    assert isinstance(texture, u.Texture2D), name
    texture.set_editor_property('lod_group', u.TextureGroup.TEXTUREGROUP_UI)
    texture.set_editor_property('compression_settings', u.TextureCompressionSettings.TC_EDITOR_ICON)
    texture.set_editor_property('compression_no_alpha', False)
    texture.set_editor_property('mip_gen_settings', u.TextureMipGenSettings.TMGS_NO_MIPMAPS)
    texture.set_editor_property('srgb', True)
    texture.set_editor_property('never_stream', True)
    texture.set_editor_property('address_x', u.TextureAddress.TA_CLAMP)
    texture.set_editor_property('address_y', u.TextureAddress.TA_CLAMP)
    assert u.EditorAssetLibrary.save_loaded_asset(texture, False)
    u.log('IC_STATUS_ICON_IMPORTED: ' + texture.get_path_name())
