"""Create the NPC directory WBP and insert its tab without rebuilding the game menu."""
from pathlib import Path
import shutil
import unreal as u

root = Path(u.Paths.convert_relative_path_to_full(u.Paths.project_dir()))
backup = Path(r'K:\CLASS\WBP_수채화별빛_전체시안_20261208\UI_텍스처_제작원본\이전_WBP_백업')
backup.mkdir(parents=True, exist_ok=True)
folder = '/Game/IsekaiClass/UI/Widget'
menu_file = root / 'Content/IsekaiClass/UI/Widget/WBP_IC_GameMenu.uasset'
prior_menu = backup / 'WBP_IC_GameMenu.before-npc-tab.uasset'
if not prior_menu.exists():
    shutil.copy2(menu_file, prior_menu)

path = folder + '/WBP_IC_NPCDirectory'
widget = u.load_asset(path)
if not widget:
    factory = u.WidgetBlueprintFactory()
    factory.set_editor_property('parent_class', u.ICNPCDirectoryWidget)
    widget = u.AssetToolsHelpers.get_asset_tools().create_asset(
        'WBP_IC_NPCDirectory', folder, u.WidgetBlueprint, factory)
else:
    prior_widget = backup / 'WBP_IC_NPCDirectory.before-rebuild.uasset'
    widget_file = root / 'Content/IsekaiClass/UI/Widget/WBP_IC_NPCDirectory.uasset'
    if widget_file.exists() and not prior_widget.exists():
        shutil.copy2(widget_file, prior_widget)
assert widget and u.ICBlueprintMaintenanceLibrary.build_frontend_widget(widget, 'NPCDirectory')
u.BlueprintEditorLibrary.compile_blueprint(widget)
required = {'RegionChoice', 'BTN_RegionPrev', 'BTN_RegionNext', 'BTN_NPCPrev', 'BTN_NPCNext',
            'BTN_Card0', 'BTN_Card1', 'BTN_Card2', 'IMG_Portrait', 'TXT_Name', 'TXT_Job',
            'TXT_Affinity', 'BTN_Skill', 'IMG_Skill', 'TXT_Skill', 'GiftList', 'TransferModal', 'IMG_TransferSkill',
            'BTN_Confirm', 'BTN_Cancel'}
names = {str(name) for name in u.ICBlueprintMaintenanceLibrary.get_frontend_widget_names(widget)}
assert required <= names, sorted(required - names)
assert u.EditorAssetLibrary.save_loaded_asset(widget, only_if_is_dirty=False)

menu = u.load_asset(folder + '/WBP_IC_GameMenu')
assert menu and u.ICNPCDirectoryWidget.ensure_menu_tab(menu)
u.BlueprintEditorLibrary.compile_blueprint(menu)
names = {str(name) for name in u.ICBlueprintMaintenanceLibrary.get_frontend_widget_names(menu)}
assert {'TAB_NPC', 'Page_NPC', 'NPCContent', 'CodexContent', 'PartyContent', 'InventoryContent',
        'QuestContent', 'MenuPages', 'MenuTabs'} <= names
assert u.EditorAssetLibrary.save_loaded_asset(menu, only_if_is_dirty=False)
u.log('IC_NPC_DIRECTORY_WBP_SAVED')
