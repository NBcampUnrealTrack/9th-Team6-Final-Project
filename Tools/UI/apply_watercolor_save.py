"""Import the layered save-screen textures and update the two existing widgets."""

from datetime import datetime
from pathlib import Path
import shutil

import unreal as u


PROJECT = Path(u.Paths.convert_relative_path_to_full(u.Paths.project_dir()))
WORK = Path(r'K:\CLASS\WBP_수채화별빛_전체시안_20261208\저장슬롯_시안적용_20261209')
TEXTURES = WORK / 'Textures'
GAME = '/Game/IsekaiClass/'
SAVE_ART = GAME + 'UI/Textures/Watercolor/Save'
WIDGETS = GAME + 'UI/Widget/'
STRINGS = GAME + 'Data/DataTable/StringTables/ST_IC_UI'
LAYERS = ('Scenery', 'Logo', 'Ribbon', 'Frame', 'SelectedFrame', 'Footer', 'SideFooter', 'Flowers',
          'RegionBadge', 'SlotBadge', 'AutoBadge', 'AutoWordmark', 'Shadow', 'Empty', 'Continue', 'Back', 'BackArrow')
REGIONS = tuple(f'R{number:02d}' for number in range(1, 18))


def save(asset):
    assert u.EditorAssetLibrary.save_loaded_asset(asset, only_if_is_dirty=False), asset.get_path_name()


def main():
    art = {name: (TEXTURES / f'{name}.png', SAVE_ART) for name in LAYERS}
    art.update({region: (TEXTURES / 'Regions' / f'{region}.png', SAVE_ART + '/Regions') for region in REGIONS})
    for source, _ in art.values():
        assert source.is_file(), source

    backup = WORK / 'Backup' / datetime.now().strftime('%Y%m%d_%H%M%S_%f')
    assets = [STRINGS, WIDGETS + 'WBP_IC_SaveLoad', WIDGETS + 'WBP_IC_SaveSlot']
    assets.extend(f'{dest}/T_IC_Save_{name}' for name, (_, dest) in art.items())
    for asset in assets:
        relative = Path(asset.removeprefix('/Game/') + '.uasset')
        original = PROJECT / 'Content' / relative
        if original.is_file():
            target = backup / relative
            target.parent.mkdir(parents=True, exist_ok=True)
            shutil.copy2(original, target)

    tasks = {}
    for name, (source, target) in art.items():
        task = u.AssetImportTask()
        task.filename = str(source)
        task.destination_path = target
        task.destination_name = 'T_IC_Save_' + name
        task.automated = True
        task.replace_existing = True
        task.save = False
        tasks[name] = task
    u.AssetToolsHelpers.get_asset_tools().import_asset_tasks(list(tasks.values()))

    imported = {}
    for name, task in tasks.items():
        assert task.imported_object_paths, name
        texture = u.load_asset(task.imported_object_paths[0])
        assert isinstance(texture, u.Texture2D), name
        texture.set_editor_properties(dict(
            lod_group=u.TextureGroup.TEXTUREGROUP_UI,
            compression_settings=u.TextureCompressionSettings.TC_EDITOR_ICON,
            compression_no_alpha=name == 'Scenery', srgb=True,
            mip_gen_settings=u.TextureMipGenSettings.TMGS_NO_MIPMAPS,
            address_x=u.TextureAddress.TA_CLAMP, address_y=u.TextureAddress.TA_CLAMP))
        save(texture)
        imported[name] = texture

    strings = u.load_asset(STRINGS)
    assert strings and u.ICBlueprintMaintenanceLibrary.import_ui_strings(strings, str(PROJECT / 'Data/StringTables/ST_IC_UI.csv'))
    save(strings)

    widgets = (
        ('SaveSlot', {'IC_SaveSlot_Button', 'SaveCardLayout', 'SaveCardCenterFace', 'SaveCardSideFace',
                      'SaveCardRegionNameFit', 'SaveCardAutoWordmark'}),
        ('SaveLoad', {'IC_SaveLoad_CardDeck', 'SaveDeckLeft', 'SaveDeckCenter', 'SaveDeckRight',
                      'IC_SaveLoad_Load', 'IC_SaveLoad_Save', 'IC_SaveLoad_Close'}),
    )
    for kind, required in widgets:
        widget = u.load_asset(WIDGETS + 'WBP_IC_' + kind)
        assert widget and u.ICBlueprintMaintenanceLibrary.build_frontend_widget(widget, kind), kind
        u.BlueprintEditorLibrary.compile_blueprint(widget)
        names = {str(name) for name in u.ICBlueprintMaintenanceLibrary.get_frontend_widget_names(widget)}
        assert required <= names, sorted(required - names)
        if kind == 'SaveLoad':
            defaults = u.get_default_object(widget.generated_class())
            defaults.modify()
            defaults.set_editor_property('region_thumbnails', {u.Name(region): imported[region] for region in REGIONS})
            assert len(defaults.get_editor_property('region_thumbnails')) == len(REGIONS)
            assert defaults.get_editor_property('slot_widget_class') and defaults.get_editor_property('confirm_widget_class')
        save(widget)

    u.log(f'IC_WATERCOLOR_SAVE_APPLIED: {len(LAYERS)} layers, {len(REGIONS)} regions; backup {backup}')


main()
