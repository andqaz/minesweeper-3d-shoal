"""Создаёт материалы сеток Shoal в редакторе Unreal по цветам вершин."""
import unreal as u
tools = u.AssetToolsHelpers.get_asset_tools()
lib = u.MaterialEditingLibrary
for name, rough in [('M_Shoal', .48), ('M_Sea', .16)]:
    m = tools.create_asset(name, '/Game', u.Material, u.MaterialFactoryNew())
    if not m:
        continue
    m.set_editor_property('two_sided', True)
    def node(kind, x, y):
        """Размещает узел в графе текущего материала."""
        return lib.create_material_expression(m, kind, x, y)
    color = node(u.MaterialExpressionVertexColor, -650, 0)
    gloss = node(u.MaterialExpressionConstant, -220, 300)
    gloss.set_editor_property('r', rough)
    scale = node(u.MaterialExpressionMultiply, -420, 160)
    scale.set_editor_property('const_b', 8.)
    glow = node(u.MaterialExpressionMultiply, -220, 80)
    lib.connect_material_expressions(color, 'A', scale, 'A')
    lib.connect_material_expressions(color, '', glow, 'A')
    lib.connect_material_expressions(scale, '', glow, 'B')
    lib.connect_material_property(color, '', u.MaterialProperty.MP_BASE_COLOR)
    lib.connect_material_property(gloss, '', u.MaterialProperty.MP_ROUGHNESS)
    lib.connect_material_property(glow, '', u.MaterialProperty.MP_EMISSIVE_COLOR)
    lib.recompile_material(m)
    u.EditorAssetLibrary.save_loaded_asset(m)
