"""Replace only the shared inventory-header/empty-backpack-slot texture.

Run with UE PythonScript commandlet. Widget geometry and item icons are untouched.
The previous uasset must be backed up before running.
"""
import unreal

asset_dir = '/Game/AnlightContent/UI/Sprites/Icons/Inventory'
asset_path = asset_dir + '/bacpack_icon'
source = unreal.Paths.convert_relative_path_to_full(
    unreal.Paths.project_dir() + 'SourceArt/UI/EquipmentSlotIcons/T_Equipment_Backpack.png')
bp = unreal.load_asset('/Game/AnlightContent/UI/WBP_Inventory')
old = unreal.load_asset(asset_path)
assert bp and isinstance(old, unreal.Texture2D)
prefix = bp.get_path_name() + ':WidgetTree.'
for name in ('Image_749', 'BackpackIcon'):
    widget = unreal.find_object(None, prefix + name)
    assert widget.get_editor_property('brush').get_editor_property('resource_object') == old, name

task = unreal.AssetImportTask()
task.set_editor_property('filename', source)
task.set_editor_property('destination_path', asset_dir)
task.set_editor_property('destination_name', 'bacpack_icon')
task.set_editor_property('automated', True)
task.set_editor_property('replace_existing', True)
task.set_editor_property('replace_existing_settings', False)
task.set_editor_property('factory', unreal.TextureFactory())
task.set_editor_property('save', True)
unreal.AssetToolsHelpers.get_asset_tools().import_asset_tasks([task])
texture = unreal.load_asset(asset_path)
assert isinstance(texture, unreal.Texture2D)
texture.modify()
texture.set_editor_property('compression_settings', unreal.TextureCompressionSettings.TC_EDITOR_ICON)
texture.set_editor_property('lod_group', unreal.TextureGroup.TEXTUREGROUP_UI)
texture.set_editor_property('mip_gen_settings', unreal.TextureMipGenSettings.TMGS_NO_MIPMAPS)
texture.set_editor_property('max_texture_size', 256)
texture.set_editor_property('never_stream', True)
texture.set_editor_property('srgb', True)
assert unreal.EditorAssetLibrary.save_loaded_asset(texture, False)
for name in ('Image_749', 'BackpackIcon'):
    widget = unreal.find_object(None, prefix + name)
    assert widget.get_editor_property('brush').get_editor_property('resource_object') == texture
unreal.log('BACKPACK_UI_ICON_OK: header and empty slot use updated texture; WBP untouched')
