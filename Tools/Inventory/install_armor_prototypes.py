"""Create editable balance tables and four example armor definitions in Unreal."""
import unreal

folder = '/Game/AnlightContent/Items/Armor'
source = unreal.Paths.convert_relative_path_to_full(unreal.Paths.project_dir() + 'SourceArt/Balance/Armor/')
unreal.EditorAssetLibrary.make_directory(folder)
tools = unreal.AssetToolsHelpers.get_asset_tools()


def table(name, row_struct, csv_file):
    path = folder + '/' + name
    asset = unreal.load_asset(path)
    if not asset:
        factory = unreal.DataTableFactory()
        factory.set_editor_property('struct', row_struct.static_struct())
        asset = tools.create_asset(name, folder, unreal.DataTable, factory)
    assert asset, path
    assert unreal.DataTableFunctionLibrary.fill_data_table_from_csv_file(asset, source + csv_file), path
    assert unreal.EditorAssetLibrary.save_loaded_asset(asset, False)
    return asset


materials = table('DT_PlateMaterials', unreal.PlateMaterialBalanceRow, 'PlateMaterials.csv')
classes = table('DT_PlateClasses', unreal.PlateClassBalanceRow, 'PlateClasses.csv')
assert len(unreal.DataTableFunctionLibrary.get_data_table_row_names(materials)) == 3
assert len(unreal.DataTableFunctionLibrary.get_data_table_row_names(classes)) == 6

cls = unreal.load_class(None, '/Script/Anlight.InventoryItemDefinition')
factory = unreal.DataAssetFactory()
factory.set_editor_property('data_asset_class', cls)
icon = unreal.load_asset('/Game/AnlightContent/UI/Inventory/EquipmentIcons/T_Equipment_Armor')
world = unreal.load_class(None, '/Script/Anlight.InventoryWorldItem')


def definition(name, item_id, title, category, weight, size):
    path = folder + '/' + name
    item = unreal.load_asset(path)
    if not item:
        item = tools.create_asset(name, folder, cls, factory)
    assert item, path
    item.modify()
    fields = {
        'item_id': item_id, 'display_name': title,
        'item_category': category, 'weight_grams': weight,
        'width': size[0], 'height': size[1], 'max_stack_size': 1,
        'inventory_icon': icon, 'world_item_class': world,
        'usage_type': unreal.ItemUsageType.NONE,
    }
    for key, value in fields.items():
        item.set_editor_property(key, value)
    return item


carrier = definition('DA_PlateCarrier_Test', 'PlateCarrier_Test', 'Плитник',
    unreal.InventoryItemCategory.PLATE_CARRIER, 3000, (3, 3))
carrier.set_editor_property('description', 'Плитник без встроенной баллистической защиты. Установите плиту в слот брони.')
assert unreal.EditorAssetLibrary.save_loaded_asset(carrier, False)

for name, material, weight in [
    ('Steel', unreal.ArmorPlateMaterial.STEEL, 5000),
    ('Ceramic', unreal.ArmorPlateMaterial.CERAMIC, 2500),
    ('Composite', unreal.ArmorPlateMaterial.COMPOSITE, 3500),
]:
    item = definition('DA_Plate_' + name, 'Plate_' + name, 'Плита ' + name,
        unreal.InventoryItemCategory.PLATE, weight, (2, 2))
    item.set_editor_property('description', 'Тестовая бронеплита. Класс защиты и прочность показаны ниже.')
    props = item.get_editor_property('plate_props')
    props.set_editor_property('material', material)
    props.set_editor_property('protection_class', unreal.ArmorProtectionClass.BR3)
    props.set_editor_property('material_balance', materials)
    props.set_editor_property('class_balance', classes)
    props.set_editor_property('damage_multiplier_override', -1.0)
    item.set_editor_property('plate_props', props)
    assert unreal.EditorAssetLibrary.save_loaded_asset(item, False)

unreal.log('ARMOR_PROTOTYPES_OK: two balance tables, one carrier, three plates')
