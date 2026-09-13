"""Scoped merge of the reviewed remote WBP change, preserving inventory actions.
The remote removed DetailsActionsFrame; retain it for use/drop/transfer actions.
Carry over the removal of the sample rich text, and reserve room for cargo weight.
"""
import unreal

bp = unreal.load_asset('/Game/AnlightContent/UI/WBP_Inventory')
assert bp
bp.modify()
prefix = bp.get_path_name() + ':WidgetTree.'
rich = unreal.find_object(None, prefix + 'characteristicsRichText')
assert rich
rich.modify()
rich.set_text('')
viewport = unreal.find_object(None, prefix + 'BackpackGridViewport')
assert viewport
viewport.modify()
viewport.set_height_override(620)
unreal.BlueprintEditorLibrary.compile_blueprint(bp)
assert unreal.EditorAssetLibrary.save_loaded_asset(bp, False)
unreal.log('ROTATION_WBP_MERGE_OK')
