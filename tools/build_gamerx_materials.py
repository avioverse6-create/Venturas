# Run after tools/import_gamerx_textures.py inside Unreal Editor.
# Builds one simple, mobile-friendly opaque material per verified GamerX PNG.
# No placeholder or non-GamerX texture is ever assigned.
import csv
import os
import unreal

ROOT = os.path.abspath(unreal.Paths.project_dir())
MANIFEST = os.path.join(ROOT, "assets", "texture-manifest.csv")
TEXTURE_ROOT = "/Game/Venturas/Textures/GamerX"
MATERIAL_ROOT = "/Game/Venturas/Materials/GamerX"

def safe_name(value):
    return "".join(c if c.isalnum() or c == "_" else "_" for c in value)

with open(MANIFEST, "r", newline="", encoding="utf-8-sig") as f:
    rows = list(csv.DictReader(f))

approved = [r for r in rows if r.get("downloaded", "").strip().lower() == "yes"]
if not approved:
    raise RuntimeError("No verified GamerX textures. Run validate_gamerx_intake.py after downloading originals.")

asset_tools = unreal.AssetToolsHelpers.get_asset_tools()
unreal.EditorAssetLibrary.make_directory(MATERIAL_ROOT)
created = []
missing = []

for row in approved:
    name = row["texture_name"].strip()
    texture_path = TEXTURE_ROOT + "/" + name + "." + name
    texture = unreal.load_asset(texture_path)
    if not texture:
        missing.append(name)
        continue

    material_name = "M_GX_" + safe_name(name)
    material_path = MATERIAL_ROOT + "/" + material_name
    material = unreal.load_asset(material_path)
    if not material:
        material = asset_tools.create_asset(
            material_name, MATERIAL_ROOT, unreal.Material, unreal.MaterialFactoryNew()
        )
    if not material:
        unreal.log_error("Could not create material: " + material_path)
        continue

    # Rebuild graph deterministically. Explicit UV tiling prevents a small GTA
    # surface texture from being stretched across an entire building/ground slab.
    unreal.MaterialEditingLibrary.delete_all_material_expressions(material)
    uv = unreal.MaterialEditingLibrary.create_material_expression(
        material, unreal.MaterialExpressionTextureCoordinate, -640, 40
    )
    slot = row.get("material_slot", "").strip().lower()
    tiling = 3.0 if slot in ("building_wall", "building_concrete", "roof", "terrain_ground", "terrain_grass") else 1.5
    uv.set_editor_property("u_tiling", tiling)
    uv.set_editor_property("v_tiling", tiling)
    sample = unreal.MaterialEditingLibrary.create_material_expression(
        material, unreal.MaterialExpressionTextureSampleParameter2D, -320, 0
    )
    sample.set_editor_property("parameter_name", "GamerXTexture")
    sample.set_editor_property("texture", texture)
    unreal.MaterialEditingLibrary.connect_material_expressions(uv, "", sample, "UVs")
    unreal.MaterialEditingLibrary.connect_material_property(
        sample, "RGB", unreal.MaterialProperty.MP_BASE_COLOR
    )
    has_alpha = row.get("alpha_status", "").strip().lower() == "present"
    material.set_editor_property(
        "blend_mode",
        unreal.BlendMode.BLEND_MASKED if has_alpha else unreal.BlendMode.BLEND_OPAQUE
    )
    material.set_editor_property("two_sided", has_alpha)
    if has_alpha:
        material.set_editor_property("opacity_mask_clip_value", 0.333)
        unreal.MaterialEditingLibrary.connect_material_property(
            sample, "A", unreal.MaterialProperty.MP_OPACITY_MASK
        )
    unreal.MaterialEditingLibrary.recompile_material(material)
    unreal.EditorAssetLibrary.save_loaded_asset(material)
    created.append((name, row.get("material_slot", ""), material_path))

if missing:
    unreal.log_error("Imported texture assets missing: " + ", ".join(missing))

# Produce a deterministic material-to-slot report for the world integration pass.
report_path = os.path.join(ROOT, "Saved", "GamerXMaterialMap.csv")
os.makedirs(os.path.dirname(report_path), exist_ok=True)
with open(report_path, "w", newline="", encoding="utf-8") as f:
    writer = csv.writer(f)
    writer.writerow(["texture_name", "material_slot", "material_asset"])
    writer.writerows(created)

unreal.log("GamerX material build: {} created/updated, {} missing.".format(len(created), len(missing)))
unreal.log("Material map: " + report_path)
if missing:
    raise RuntimeError("Some approved textures are not imported. Run the texture importer first.")
