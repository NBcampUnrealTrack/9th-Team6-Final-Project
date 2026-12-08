"""Save the game screen layouts moved out of runtime widget construction."""
import unreal as u

folder = '/Game/IsekaiClass/UI/Widget'
library = u.ICBlueprintMaintenanceLibrary
tools = u.AssetToolsHelpers.get_asset_tools()

layouts = [
    ('WBP_IC_PartyPortrait', None, 'PartyPortrait', {'BTN_Select', 'IMG_Portrait', 'MemberCaption'}),
    ('WBP_IC_PartyMenu', None, 'PartyMenu', {'PartyTabs', 'PartyPageSwitcher', 'PartySkillHost', 'PartyTrackingHost', 'PartyPetHost', 'Member0'}),
    ('WBP_IC_PlayerHouse', None, 'PlayerHouse', {'HouseTools', 'HouseCatalog', 'HouseCatalogCard0', 'HouseCatalogCard5',
                                               'HouseCatalogIcon0', 'HouseCatalogIcon5', 'HouseCatalogNext', 'HouseCatalogPrevious'}),
    ('WBP_IC_AtlasMapView', u.ICAtlasMapView, 'AtlasMapView', {'AtlasMapLayout', 'AtlasMapCanvas', 'AtlasBackButton', 'AtlasBackLabel'}),
    ('WBP_IC_MapPlayerMarker', None, 'MapPlayerMarker', {'PlayerDirectionMarker'}),
    ('WBP_IC_MapActorMarker', u.UserWidget, 'MapActorMarker', {'BuildingMarker', 'NPCMarker', 'MonsterMarker'}),
    ('WBP_IC_MasteryRow', u.UserWidget, 'MasteryRow', {'MasteryName', 'MasteryProgress', 'MasteryDetail'}),
]

for name, parent, kind, required in layouts:
    path = f'{folder}/{name}'
    asset = u.load_asset(path) if u.EditorAssetLibrary.does_asset_exist(path) else None
    if asset is None:
        assert parent is not None, f'Missing existing asset {path}'
        factory = u.WidgetBlueprintFactory()
        factory.set_editor_property('parent_class', parent)
        asset = tools.create_asset(name, folder, u.WidgetBlueprint, factory)
    assert asset and library.build_frontend_widget(asset, kind), path
    if kind in {'PartyPortrait', 'PartyMenu', 'PlayerHouse'}:
        assert library.apply_frontend_theme(asset), path
        library.apply_story_font(asset)
    u.BlueprintEditorLibrary.compile_blueprint(asset)
    names = {str(name) for name in library.get_frontend_widget_names(asset)}
    assert required <= names, (path, required - names)
    assert u.EditorAssetLibrary.save_loaded_asset(asset, False), path
    u.log(f'IC_EDITABLE_WBP_READY {path}')
