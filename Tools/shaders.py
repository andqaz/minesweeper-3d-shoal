"""Собирает материалы Unreal из общего подмножества GLSL и HLSL для Shoal."""

import re
import sys
from pathlib import Path

import unreal as u

root = Path(u.Paths.project_dir()).resolve() / "Web"
lib = u.MaterialEditingLibrary


def source(name):
    """Оборачивает функции в локальную структуру для узла Custom."""
    code = "\n".join(
        (
            (root.parent / "Tools/native" if file == "steppe" else root)
            / (file + ".glsl")
        ).read_text(encoding="utf8")
        for file in (
            ("noise", "surfaces", name) if name == "panel" else ("noise", name)
        )
    )
    for before, after in {
        "vec2": "float2",
        "vec3": "float3",
        "vec4": "float4",
        "mix": "lerp",
        "fract": "frac",
    }.items():
        code = re.sub(r"\b" + before + r"\b", after, code)
    eye = ",normalize(Eye.yxz)" if name in ("ocean", "panel") else ""
    return (
        "struct Surface {\n"
        + code
        + "\n};\nSurface s; return s.shade(Coords,Clock,Pigment,Level"
        + eye
        + ");"
    )


def build(name):
    """Сохраняет граф материала, включая маску прозрачности дыма."""
    asset = "M_" + name
    path = "/Game/" + asset
    if u.EditorAssetLibrary.does_asset_exist(path):
        m = u.load_asset(path)
        lib.delete_all_material_expressions(m)
    else:
        m = u.AssetToolsHelpers.get_asset_tools().create_asset(
            asset, "/Game", u.Material, u.MaterialFactoryNew()
        )
    m.set_editor_property("two_sided", True)
    smoke = name == "plume"
    if smoke:
        m.set_editor_property("blend_mode", u.BlendMode.BLEND_TRANSLUCENT)
        m.set_editor_property("shading_model", u.MaterialShadingModel.MSM_UNLIT)

    def node(kind, x, y):
        return lib.create_material_expression(
            m, getattr(u, "MaterialExpression" + kind), x, y
        )

    shader = node("Custom", -640, -50)
    shader.set_editor_property("code", source(name))
    shader.set_editor_property("output_type", u.CustomMaterialOutputType.CMOT_FLOAT4)
    names = ("Coords", "Clock", "Pigment", "Level")
    reflective = name in ("ocean", "panel")
    if reflective:
        names += ("Eye",)
    inputs = []
    for label in names:
        slot = u.CustomInput()
        slot.set_editor_property("input_name", label)
        inputs.append(slot)
    shader.set_editor_property("inputs", inputs)
    color = node("VertexColor", -1000, 200)
    for label, src, pin in zip(
        names,
        [
            node("TextureCoordinate", -1000, -300),
            node("Time", -1000, -100),
            color,
            color,
        ],
        ["", "", "", "A"],
    ):
        assert lib.connect_material_expressions(src, pin, shader, label), label
    if reflective:
        camera = node("CameraVectorWS", -1000, 440)
        assert lib.connect_material_expressions(camera, "", shader, "Eye")
    rgb = node("ComponentMask", -420, 0)
    for k in "rgb":
        rgb.set_editor_property(k, True)
    lib.connect_material_expressions(shader, "", rgb, "")
    if smoke:
        alpha = node("ComponentMask", -420, 200)
        for k in "rgba":
            alpha.set_editor_property(k, k == "a")
        lib.connect_material_expressions(shader, "", alpha, "")
        lib.connect_material_property(alpha, "", u.MaterialProperty.MP_OPACITY)
        emission = rgb
    else:
        lib.connect_material_property(rgb, "", u.MaterialProperty.MP_BASE_COLOR)
        rough = node("Constant", -100, 260)
        rough.set_editor_property(
            "r", 0.87 if name == "steppe" else 0.28 if name == "panel" else 0.19
        )
        lib.connect_material_property(rough, "", u.MaterialProperty.MP_ROUGHNESS)
        emission = node("Multiply", -180, 100)
        emission.set_editor_property(
            "const_b", 0.34 if name == "steppe" else 0.24 if name == "panel" else 0.48
        )
        lib.connect_material_expressions(rgb, "", emission, "A")
    lib.connect_material_property(emission, "", u.MaterialProperty.MP_EMISSIVE_COLOR)
    lib.recompile_material(m)
    u.EditorAssetLibrary.save_loaded_asset(m)


for material in (
    ("steppe",)
    if "--steppe" in sys.argv
    else ("ocean", "panel", "plume", "cloth", "steppe")
):
    build(material)
