"""Save the ten-slot inventory pages and their inline detail panel."""
from pathlib import Path
import unreal as u

tools=u.AssetToolsHelpers.get_asset_tools()
folder='/Game/IsekaiClass/UI/Widget'
root=Path(u.Paths.convert_relative_path_to_full(u.Paths.project_dir()))
strings=u.load_asset('/Game/IsekaiClass/Data/DataTable/StringTables/ST_IC_UI')
assert u.ICBlueprintMaintenanceLibrary.import_ui_strings(strings,str(root/'Data/StringTables/ST_IC_UI.csv'))
assert u.EditorAssetLibrary.save_loaded_asset(strings,only_if_is_dirty=False)
for name,parent,kind in (
    ('WBP_IC_InventoryItemPopup',u.ICInventoryItemPopupWidget,'InventoryItemPopup'),
    ('WBP_IC_InventoryMenu',u.ICInventoryMenuWidget,'InventoryMenu'),
):
    bp=u.load_asset(folder+'/'+name)
    if not bp:
        factory=u.WidgetBlueprintFactory();factory.set_editor_property('parent_class',parent)
        bp=tools.create_asset(name,folder,u.WidgetBlueprint,factory)
    assert u.ICBlueprintMaintenanceLibrary.build_frontend_widget(bp,kind)
    u.BlueprintEditorLibrary.compile_blueprint(bp)
    assert u.EditorAssetLibrary.save_loaded_asset(bp,only_if_is_dirty=False)
    names={str(n) for n in u.ICBlueprintMaintenanceLibrary.get_frontend_widget_names(bp)}
    if kind=='InventoryMenu':
        assert {'TAB_All','TAB_Use','TAB_Weapons','Member0','Equipment3','ItemGrid','VisibleSlot9',
                'QuickSlot0','QuickChoice3','QuickPicker','ItemConfirm','BTN_SortItems'}<=names
        assert not {'TAB_Normal','TAB_Quest','BTN_FilterItems','TXT_CharacterName'}&names
    if kind=='InventoryItemPopup':
        assert {'TXT_Name','TXT_Description','TXT_DetailQuantity','BTN_Quick','BTN_Trash'}<=names and 'IMG_Item' not in names
u.log('IC_INVENTORY_MENU_SETUP_OK')
