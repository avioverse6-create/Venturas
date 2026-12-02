# Run inside Unreal Editor with the Python Editor Script Plugin enabled.
# Only manifest rows explicitly marked downloaded=yes are eligible for import.
import csv
import os
import unreal

PROJECT_ROOT = os.path.abspath(unreal.Paths.project_dir())
ASSET_ROOT = os.path.join(PROJECT_ROOT, "assets", "gamerx")
SOURCE_DIR = os.path.join(ASSET_ROOT, "raw")
MANIFEST = os.path.join(PROJECT_ROOT, "assets", "texture-manifest.csv")
DESTINATION = "/Game/Venturas/Textures/GamerX"

if not os.path.isdir(SOURCE_DIR):
    raise RuntimeError("GamerX raw texture folder not found: " + SOURCE_DIR)
if not os.path.isfile(MANIFEST):
    raise RuntimeError("Texture manifest not found: " + MANIFEST)

with open(MANIFEST, "r", newline="", encoding="utf-8-sig") as handle:
    rows = list(csv.DictReader(handle))

required_columns = {"texture_name", "source_page", "downloaded"}
if not rows or not required_columns.issubset(set(rows[0].keys())):
    raise RuntimeError("Manifest is empty or missing required columns: " + ", ".join(sorted(required_columns)))

png_by_stem = {}
for filename in os.listdir(SOURCE_DIR):
    full_path = os.path.join(SOURCE_DIR, filename)
    if os.path.isfile(full_path) and filename.lower().endswith(".png"):
        stem = os.path.splitext(filename)[0].casefold()
        png_by_stem.setdefault(stem, []).append(full_path)

approved = [row for row in rows if row.get("downloaded", "").strip().lower() == "yes"]
if not approved:
    raise RuntimeError(
        "No manifest rows are approved (downloaded=yes). Download original GamerX PNGs, "
        "verify them, then update the matching manifest rows."
    )

selected_files = []
missing = []
duplicates = []
for row in approved:
    texture_name = row.get("texture_name", "").strip()
    matches = png_by_stem.get(texture_name.casefold(), [])
    if not texture_name or not row.get("source_page", "").strip():
        raise RuntimeError("Approved manifest row is missing texture_name or source_page: " + repr(row))
    if len(matches) == 0:
        missing.append(texture_name)
    elif len(matches) > 1:
        duplicates.append(texture_name)
    else:
        selected_files.append(matches[0])

if missing or duplicates:
    details = []
    if missing:
        details.append("Missing PNGs: " + ", ".join(missing))
    if duplicates:
        details.append("Duplicate PNG filenames: " + ", ".join(duplicates))
    raise RuntimeError("GamerX manifest validation failed. " + " | ".join(details))

untracked = sorted(
    os.path.basename(paths[0]) for stem, paths in png_by_stem.items()
    if stem not in {row["texture_name"].strip().casefold() for row in approved}
)
if untracked:
    unreal.log_warning("PNG files not marked downloaded=yes in manifest (will NOT import): " + ", ".join(untracked))

tasks = []
for filename in sorted(selected_files):
    task = unreal.AssetImportTask()
    task.filename = filename
    task.destination_path = DESTINATION
    task.automated = True
    task.replace_existing = True
    task.save = True
    tasks.append(task)

unreal.AssetToolsHelpers.get_asset_tools().import_asset_tasks(tasks)

imported = []
for task in tasks:
    for object_path in task.get_editor_property("imported_object_paths"):
        asset = unreal.load_asset(object_path)
        if isinstance(asset, unreal.Texture2D):
            asset.set_editor_property("mip_gen_settings", unreal.TextureMipGenSettings.TMGS_FROM_TEXTURE_GROUP)
            asset.set_editor_property("lod_group", unreal.TextureGroup.TEXTUREGROUP_WORLD)
            asset.set_editor_property("filter", unreal.TextureFilter.TF_DEFAULT)
            asset.set_editor_property("never_stream", False)
            asset.set_editor_property("srgb", True)
            asset.set_editor_property("compression_settings", unreal.TextureCompressionSettings.TC_DEFAULT)
            asset.set_editor_property("compress_without_alpha", False)
            unreal.EditorAssetLibrary.save_loaded_asset(asset)
            imported.append(object_path)

unreal.log("GamerX import finished. Approved PNGs: {} | Imported Texture2D assets: {}".format(len(selected_files), len(imported)))
for path in imported:
    unreal.log("GamerX texture: " + path)
if len(imported) != len(selected_files):
    raise RuntimeError("Some approved PNGs did not produce Texture2D assets. Check the import log.")
