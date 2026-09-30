"""Read-only check that WBP_Inventory still exposes the armor-slot widgets."""
import unreal

bp = unreal.load_asset('/Game/AnlightContent/UI/WBP_Inventory')
assert bp, 'WBP_Inventory is missing'
prefix = bp.get_path_name() + ':WidgetTree.'
button = unreal.find_object(None, prefix + 'Button_453')
image = unreal.find_object(None, prefix + 'Image_894')
assert isinstance(button, unreal.Button), 'Armor-slot button was renamed or removed'
assert isinstance(image, unreal.Image), 'Armor-slot image was renamed or removed'
unreal.log('ARMOR_UI_OK: WBP_Inventory contains Button_453 and Image_894')
