"""Run in UE 5.7 Python commandlet. Only scoped WBP additions and new backpack assets.
The original inventory Canvas, slots, graphs, fonts and colors are preserved.
"""
import unreal

PATH = '/Game/AnlightContent/UI/WBP_Inventory'
bp = unreal.load_asset(PATH)
assert bp
bp.modify()
prefix = bp.get_path_name() + ':WidgetTree.'
main = unreal.find_object(None, prefix + 'CanvasPanel_185')
tree = main.get_outer()


def find(name):
    obj = unreal.find_object(None, prefix + name)
    assert obj, name
    obj.modify()
    return obj


def make(cls, name):
    obj = unreal.find_object(None, prefix + name) or unreal.new_object(cls, outer=tree, name=name)
    assert isinstance(obj, cls), name
    obj.modify()
    return obj


def detach(obj):
    if obj.get_parent():
        obj.get_parent().remove_child(obj)


def color(value):
    def channel(v):
        c = int(v, 16) / 255
        return c / 12.92 if c <= .04045 else ((c + .055) / 1.055) ** 2.4
    return unreal.LinearColor(channel(value[:2]), channel(value[2:4]), channel(value[4:]), 1)


def boxslot(obj, fill=False, padding=(0, 0, 0, 0)):
    slot = obj.get_editor_property('slot')
    slot.set_padding(unreal.Margin(*padding))
    slot.set_horizontal_alignment(unreal.HorizontalAlignment.H_ALIGN_FILL)
    slot.set_vertical_alignment(unreal.VerticalAlignment.V_ALIGN_FILL)
    slot.set_size(unreal.SlateChildSize(value=1, size_rule=unreal.SlateSizeRule.FILL if fill else unreal.SlateSizeRule.AUTOMATIC))


def text(name, value, size):
    obj = make(unreal.TextBlock, name)
    obj.set_text(value)
    font = find('description').get_editor_property('font')
    font.size = size
    obj.set_font(font)
    obj.set_color_and_opacity(unreal.SlateColor(specified_color=color('D9DDE1')))
    return obj


def button(name, label, value):
    obj = make(unreal.Button, name)
    obj.set_style(find('DetailsDropOne').get_editor_property('widget_style'))
    obj.set_content(text(label, value, 13))
    return obj


# A single scale-to-fit wrapper keeps both windows on smaller screens. The bag
# is an Auto-size sibling: Collapsed removes its width, restoring the old layout.
outer = main  # Keep the existing WidgetTree root and all Blueprint references.
main = make(unreal.CanvasPanel, 'MainInventoryCanvas')
for child in list(outer.get_all_children()):
    if child.get_name() in ('InventoryWindowsFit', 'ContextMenu'):
        continue
    old_slot = child.get_editor_property('slot')
    layout = old_slot.get_editor_property('layout_data')
    z = old_slot.get_z_order()
    auto = old_slot.get_auto_size()
    detach(child)
    new_slot = main.add_child_to_canvas(child)
    new_slot.set_editor_property('layout_data', layout)
    new_slot.set_z_order(z)
    new_slot.set_auto_size(auto)
fit = make(unreal.ScaleBox, 'InventoryWindowsFit')
row = make(unreal.HorizontalBox, 'InventoryWindowsRow')
main_frame = make(unreal.SizeBox, 'MainInventoryFrame')
panel = make(unreal.Border, 'BackpackPanel')
for obj in (fit, row, main_frame, panel):
    detach(obj)
outer.clear_children()
row.clear_children()
fit.set_stretch(unreal.Stretch.SCALE_TO_FIT)
fit.set_stretch_direction(unreal.StretchDirection.DOWN_ONLY)
fit.set_content(row)
slot = outer.add_child_to_canvas(fit)
slot.set_anchors(unreal.Anchors(minimum=unreal.Vector2D(0, 0), maximum=unreal.Vector2D(1, 1)))
slot.set_offsets(unreal.Margin(24, 24, 24, 24))
detach(main)
main_frame.set_width_override(1500)
main_frame.set_height_override(800)
main_frame.set_content(main)
row.add_child_to_horizontal_box(panel)
boxslot(panel, padding=(0, 0, 16, 0))
row.add_child_to_horizontal_box(main_frame)
boxslot(main_frame)

# Keep popup in the outer coordinate space so RMB also works beside the main UI.
popup = find('ContextMenu')
detach(popup)
popup_slot = outer.add_child_to_canvas(popup)
popup_slot.set_size(unreal.Vector2D(230, 132))
popup_slot.set_z_order(100)
popup.set_visibility(unreal.SlateVisibility.COLLAPSED)

panel.set_brush_color(color('292C30'))
panel.set_padding(unreal.Margin(12, 12, 12, 12))
panel.set_visibility(unreal.SlateVisibility.VISIBLE)  # Visible in Designer; C++ hides until equipped.
frame = make(unreal.SizeBox, 'BackpackPanelFrame')
frame.set_width_override(288)
frame.set_height_override(776)
panel.set_content(frame)
column = make(unreal.VerticalBox, 'BackpackPanelColumn')
column.clear_children()
frame.set_content(column)
title = text('BackpackTitle', 'ББ-115 «Беркут»', 18)
title.set_auto_wrap_text(True)
column.add_child_to_vertical_box(title)
boxslot(title, padding=(0, 8, 0, 10))
capacity = text('BackpackCapacity', '4 × 6  •  0 / 24 ячеек', 13)
column.add_child_to_vertical_box(capacity)
boxslot(capacity, padding=(0, 0, 0, 12))
view = make(unreal.SizeBox, 'BackpackGridViewport')
view.set_width_override(288)
view.set_height_override(648)
view.set_clipping(unreal.WidgetClipping.CLIP_TO_BOUNDS_ALWAYS)
scroll = make(unreal.ScrollBox, 'BackpackGridScroll')
scroll.clear_children()
scroll.set_scroll_bar_visibility(unreal.SlateVisibility.COLLAPSED)
scroll.set_allow_overscroll(False)
scroll.set_consume_mouse_wheel(unreal.ConsumeMouseWheel.ALWAYS)
view.set_content(scroll)
content = make(unreal.SizeBox, 'BackpackGridContent')
content.set_width_override(288)
content.set_height_override(432)
grid = make(unreal.CanvasPanel, 'BackpackGrid')
content.set_content(grid)
scroll.add_child(content)
column.add_child_to_vertical_box(view)
boxslot(view)
unequip = button('BackpackUnequip', 'BackpackUnequipLabel', 'Снять рюкзак')
column.add_child_to_vertical_box(unequip)
boxslot(unequip, padding=(0, 12, 0, 0))

# The existing clothing slot receives the actual item icon, retaining its empty
# placeholder underneath. Both are still normal images in the WBP Designer.
overlay = find('BackpackOverlay')
# A centered auto-sized Overlay can collapse when its empty-slot image is hidden.
# Give the fitted equipped icon the real button area to work with.
overlay_slot = overlay.get_editor_property('slot')
overlay_slot.set_horizontal_alignment(unreal.HorizontalAlignment.H_ALIGN_FILL)
overlay_slot.set_vertical_alignment(unreal.VerticalAlignment.V_ALIGN_FILL)
overlay_slot.set_padding(unreal.Margin(0, 0, 0, 0))
equipped_fit = make(unreal.ScaleBox, 'BackpackEquippedFit')
detach(equipped_fit)
equipped_frame = make(unreal.SizeBox, 'BackpackEquippedFrame')
detach(equipped_frame)
equipped_frame.set_width_override(84)
equipped_frame.set_height_override(92)
equipped_frame.set_content(equipped_fit)
equipped_fit.set_stretch(unreal.Stretch.SCALE_TO_FIT)
equipped = make(unreal.Image, 'BackpackEquippedIcon')
# SetBrushFromTexture skips size updates when the resource is unchanged. Set an
# explicit brush so re-running installation also repairs a saved zero-size brush.
equipped.set_brush(unreal.WidgetLibrary.make_brush_from_texture(
    unreal.load_asset('/Game/InventorySystem/Textures/ItemIcons/T_Icon_Backpack_25L'), 128, 128))
equipped.set_visibility(unreal.SlateVisibility.COLLAPSED)
equipped_fit.set_content(equipped)
slot = overlay.add_child_to_overlay(equipped_frame)
slot.set_padding(unreal.Margin(0, 0, 0, 0))
slot.set_horizontal_alignment(unreal.HorizontalAlignment.H_ALIGN_CENTER)
slot.set_vertical_alignment(unreal.VerticalAlignment.V_ALIGN_CENTER)
find('Button_Backpack').set_tool_tip_text('Надеть выбранный рюкзак или снять надетый. Содержимое остаётся внутри.')

# An explicit transfer action supplements dragging and Shift-click; it does not
# borrow space from the fixed grid or grow with the description text.
actions = find('DetailsActionsBox')
transfer = button('DetailsTransfer', 'DetailsTransferLabel', 'В надетый рюкзак →')
detach(transfer)
actions.add_child_to_vertical_box(transfer)
boxslot(transfer, fill=True, padding=(0, 8, 0, 0))
find('DetailsActionsFrame').set_height_override(126)
message = text('InventoryActionMessage', '', 13)
message.set_color_and_opacity(unreal.SlateColor(specified_color=color('D1BA8C')))
message.set_auto_wrap_text(True)
detach(message)
slot = main.add_child_to_canvas(message)
slot.set_anchors(unreal.Anchors(minimum=unreal.Vector2D(.5, .5), maximum=unreal.Vector2D(.5, .5)))
slot.set_position(unreal.Vector2D(-712, -334))
slot.set_size(unreal.Vector2D(960, 20))
slot.set_z_order(30)

# New inventory items reuse the already approved backpack icon. These are game
# balance presets, not claims about real-world BB-115 capacity or specifications.
asset_dir = '/Game/AnlightContent/Items/Backpacks'
unreal.EditorAssetLibrary.make_directory(asset_dir)
cls = unreal.load_class(None, '/Script/Anlight.InventoryItemDefinition')
factory = unreal.DataAssetFactory()
factory.set_editor_property('data_asset_class', cls)
icon = unreal.load_asset('/Game/InventorySystem/Textures/ItemIcons/T_Icon_Backpack_25L')
for name, title_value, rows, weight in [
    ('Compact', 'Компактный рюкзак', 4, 700),
    ('Berkut', 'ББ-115 «Беркут»', 6, 1200),
    ('Raid', 'Рейдовый рюкзак', 8, 1700),
]:
    path = asset_dir + '/DA_Backpack_' + name
    asset = unreal.load_asset(path) if unreal.EditorAssetLibrary.does_asset_exist(path) else None
    asset = asset or unreal.AssetToolsHelpers.get_asset_tools().create_asset('DA_Backpack_' + name, asset_dir, cls, factory)
    assert asset
    asset.modify()
    for prop, value in {
        'item_id': 'Backpack_' + name, 'display_name': title_value,
        'description': f'Отдельное хранилище на {4 * rows} ячеек. Наденьте в слот рюкзака. При снятии и выбрасывании содержимое остаётся внутри этого экземпляра.',
        'item_category': unreal.InventoryItemCategory.BACKPACK, 'inventory_icon': icon,
        'max_stack_size': 1, 'width': 2, 'height': 3, 'weight_grams': weight,
        'backpack_columns': 4, 'backpack_rows': rows,
        'world_item_class': unreal.load_class(None, '/Script/Anlight.InventoryWorldItem'),
    }.items():
        asset.set_editor_property(prop, value)
    assert unreal.EditorAssetLibrary.save_loaded_asset(asset, False)

# Label ensures these opt-in test items are also present in cooked builds.
label_path = asset_dir + '/PAL_Backpacks'
label = unreal.load_asset(label_path) if unreal.EditorAssetLibrary.does_asset_exist(label_path) else None
if not label:
    label_factory = unreal.DataAssetFactory()
    label_factory.set_editor_property('data_asset_class', unreal.PrimaryAssetLabel)
    label = unreal.AssetToolsHelpers.get_asset_tools().create_asset('PAL_Backpacks', asset_dir, unreal.PrimaryAssetLabel, label_factory)
label.set_editor_property('label_assets_in_my_directory', True)
rules = label.get_editor_property('rules')
rules.set_editor_property('cook_rule', unreal.PrimaryAssetCookRule.ALWAYS_COOK)
label.set_editor_property('rules', rules)
unreal.EditorAssetLibrary.save_loaded_asset(label, False)

unreal.BlueprintEditorLibrary.compile_blueprint(bp)
assert unreal.EditorAssetLibrary.save_loaded_asset(bp, False)
unreal.log('BACKPACK_INSTALL_OK: 3 presets, separate side panel, original layout preserved')
