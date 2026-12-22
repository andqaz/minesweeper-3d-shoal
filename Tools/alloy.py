"""Создаёт в Unreal материал металлических миниатюр с подсветкой стекла и отражением неба."""

import unreal as u

lib = u.MaterialEditingLibrary
name = "M_Alloy"
path = "/Game/" + name
if u.EditorAssetLibrary.does_asset_exist(path):
    material = u.load_asset(path)
    lib.delete_all_material_expressions(material)
else:
    material = u.AssetToolsHelpers.get_asset_tools().create_asset(
        name, "/Game", u.Material, u.MaterialFactoryNew()
    )
material.set_editor_property("two_sided", True)


def node(kind, x, y):
    """Размещает узел в графе игрового материала."""
    return lib.create_material_expression(
        material, getattr(u, "MaterialExpression" + kind), x, y
    )


color = node("VertexColor", -920, 0)
shine = node("Custom", -450, 190)
shine.set_editor_property(
    "code",
    """
float3 n=normalize(NormalIn);
float3 view=normalize(ViewIn);
float3 sky=reflect(-view,n);
float edge=pow(1.-saturate(abs(dot(n,view))),3.);
float glint=pow(saturate(dot(sky,normalize(float3(.55,-.35,.75)))),18.);
float strip=exp(-75.*pow(abs(sky.z-.32),2.));
float3 env=lerp(float3(.048,.024,.012),float3(.12,.21,.34),smoothstep(-.15,.8,sky.z));
float3 metal=Tint*(.23+env*1.65)+(.16*edge+.18*strip+.64*glint)*(.19+Tint);
// Потёртости закреплены на поверхности модели, фильтрация гасит шум при отдалении.
float2 cell=floor(Coords*float2(36.,128.));
float3 h=frac(cell.xyx*float3(.11369,.13787,.09987));
h+=dot(h,h.yzx+19.19);
float grain=frac((h.x+h.y)*h.z);
float visibility=1.-smoothstep(.004,.026,length(fwidth(Coords)));
float wear=step(.875,grain)*visibility;
metal=metal*(.87+.21*grain*visibility)+float3(.085,.068,.051)*wear;
return lerp(metal,Tint*(1.6+.45*sin(Clock*5.)),smoothstep(.18,.52,Glow));
""",
)
shine.set_editor_property("output_type", u.CustomMaterialOutputType.CMOT_FLOAT3)
ports = {
    "Coords": (node("TextureCoordinate", -920, 685), ""),
    "Tint": (color, ""),
    "Glow": (color, "A"),
    "NormalIn": (node("PixelNormalWS", -920, 180), ""),
    "ViewIn": (node("CameraVectorWS", -920, 360), ""),
    "Clock": (node("Time", -920, 540), ""),
}
inputs = []
for label in ports:
    slot = u.CustomInput()
    slot.set_editor_property("input_name", label)
    inputs.append(slot)
shine.set_editor_property("inputs", inputs)
for label, (source, pin) in ports.items():
    assert lib.connect_material_expressions(source, pin, shine, label)
for y, prop, value in [
    (20, u.MaterialProperty.MP_ROUGHNESS, 0.32),
    (115, u.MaterialProperty.MP_METALLIC, 0.47),
]:
    constant = node("Constant", -205, y)
    constant.set_editor_property("r", value)
    lib.connect_material_property(constant, "", prop)
lib.connect_material_property(color, "", u.MaterialProperty.MP_BASE_COLOR)
lib.connect_material_property(shine, "", u.MaterialProperty.MP_EMISSIVE_COLOR)
lib.recompile_material(material)
u.EditorAssetLibrary.save_loaded_asset(material)
