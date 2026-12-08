"""Report existing Z mappings without modifying input assets or settings."""
import unreal as u

context = u.load_asset('/Game/IsekaiClass/Input/Contexts/IMC_Gameplay')
assert context, 'Gameplay input context was not found'
mappings = context.get_editor_property('default_key_mappings').get_editor_property('mappings')
found = [m.action.get_name() for m in mappings
         if str(m.key.get_editor_property('key_name')) == 'Z' and m.action]
u.log('IC_HUD_Z_MAPPING ' + (', '.join(found) if found else 'NONE'))
