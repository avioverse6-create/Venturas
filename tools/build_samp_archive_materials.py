# Run inside Unreal Editor after import_samp_archive_textures.py.
# Creates one material per validated SA archive texture. City blockout components
# consume these assets from /Game/Venturas/Materials/SAArchive.
import csv
import os
import unreal

ROOT = os.path.abspath(unreal.Paths.project_dir())
REPORT = os.path.join(ROOT, "assets", "samp-texture-validation.csv")
TEXTURE_ROOT = "/Game/Venturas/Textures/SAArchive"
MATERIAL_ROOT = "/Game/Venturas/Materials/SAArchive"

def safe_name(value):
    return "".join(c if c.isalnum() or c == "_" else "_" for c in value)

with open(REPORT, "r", newline="", encoding="utf-8-sig") as f:
    rows = list(csv.DictReader(f))
if not rows:
    raise RuntimeError("No validated SA archive textures are listed.")

tools = unreal.AssetToolsHelpers.get_asset_tools()
unreal.EditorAssetLibrary.make_directory(MATERIAL_ROOT)
created = []
missing = []

for row in rows:
    name = row["texture_name"].strip()
    texture = unreal.load_asset(TEXTURE_ROOT + "/" + name + "." + name)
    if not texture:
        missing.append(name)
        continue

    material_name = "M_SA_" + safe_name(name)
    material_path = MATERIAL_ROOT + "/" + material_name
    material = unreal.load_asset(material_path)
    if not material:
        material = tools.create_asset(
            material_name, MATERIAL_ROOT, unreal.Material, unreal.MaterialFactoryNew()
        )
    if not material:
        unreal.log_error("Could not create material: " + material_path)
        continue

    unreal.MaterialEditingLibrary.delete_all_material_expressions(material)
    uv = unreal.MaterialEditingLibrary.create_material_expression(
        material, unreal.MaterialExpressionTextureCoordinate, -640, 40
    )
    slot = row.get("material_slot", "").strip().lower()
    if slot == "building_window_atlas":
        tiling = 1.0
    elif slot in ("building_roof", "tree_foliage"):
        tiling = 1.0
    elif slot in ("building_wall", "building_concrete", "roof", "terrain_ground", "terrain_grass", "tree_bark"):
        tiling = 3.0
    elif slot == "road_surface":
        tiling = 5.0
    else:
        tiling = 1.5
    uv.set_editor_property("u_tiling", tiling)
    uv.set_editor_property("v_tiling", tiling)
    sample = unreal.MaterialEditingLibrary.create_material_expression(
        material, unreal.MaterialExpressionTextureSampleParameter2D, -320, 0
    )
    sample.set_editor_property("parameter_name", "SATexture")
    sample.set_editor_property("texture", texture)
    unreal.MaterialEditingLibrary.connect_material_expressions(uv, "", sample, "UVs")
    unreal.MaterialEditingLibrary.connect_material_property(
        sample, "RGB", unreal.MaterialProperty.MP_BASE_COLOR
    )

    if slot == "tree_foliage":
        # Preserve the source TXD alpha channel for cutout leaves.
        material.set_editor_property("blend_mode", unreal.BlendMode.BLEND_MASKED)
        material.set_editor_property("two_sided", True)
        material.set_editor_property("opacity_mask_clip_value", 0.32)
        unreal.MaterialEditingLibrary.connect_material_property(
            sample, "A", unreal.MaterialProperty.MP_OPACITY_MASK
        )
    else:
        material.set_editor_property("blend_mode", unreal.BlendMode.BLEND_OPAQUE)
        material.set_editor_property("two_sided", slot == "tree_bark")
    unreal.MaterialEditingLibrary.recompile_material(material)
    unreal.EditorAssetLibrary.save_loaded_asset(material)
    created.append((name, slot, material_path))

if missing:
    unreal.log_error("Missing imported SA archive textures: " + ", ".join(missing))

report_path = os.path.join(ROOT, "Saved", "SAArchiveMaterialMap.csv")
os.makedirs(os.path.dirname(report_path), exist_ok=True)
with open(report_path, "w", newline="", encoding="utf-8") as f:
    writer = csv.writer(f)
    writer.writerow(["texture_name", "material_slot", "material_asset"])
    writer.writerows(created)

unreal.log("SA archive material build: {} materials, {} missing textures.".format(len(created), len(missing)))
unreal.log("Material map: " + report_path)
if missing:
    raise RuntimeError("Import missing SA archive textures before building materials.")
