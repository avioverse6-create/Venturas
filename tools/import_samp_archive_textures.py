# Run inside Unreal Editor with the Python Editor Script Plugin enabled.
# Imports only PNGs listed in the validation report produced by the archive downloader.
# These assets are Prineside/SA originals, separate from the GamerX source folder.
import csv
import hashlib
import os
import unreal

ROOT = os.path.abspath(unreal.Paths.project_dir())
SOURCE_DIR = os.path.join(ROOT, "assets", "samp", "raw")
REPORT = os.path.join(ROOT, "assets", "samp-texture-validation.csv")
DESTINATION = "/Game/Venturas/Textures/SAArchive"

if not os.path.isdir(SOURCE_DIR):
    raise RuntimeError("SA archive PNG folder not found: " + SOURCE_DIR)
if not os.path.isfile(REPORT):
    raise RuntimeError("Validation report not found: " + REPORT)

with open(REPORT, "r", newline="", encoding="utf-8-sig") as f:
    rows = list(csv.DictReader(f))
if not rows:
    raise RuntimeError("No validated SA archive textures are listed.")

selected = []
for row in rows:
    name = row["texture_name"].strip()
    path = os.path.join(SOURCE_DIR, name + ".png")
    if not os.path.isfile(path):
        raise RuntimeError("Validated PNG missing from repository: " + path)
    with open(path, "rb") as f:
        digest = hashlib.sha256(f.read()).hexdigest()
    if digest.lower() != row["sha256"].strip().lower():
        raise RuntimeError("SHA-256 mismatch for " + name)
    selected.append(path)

tasks = []
for path in sorted(selected):
    task = unreal.AssetImportTask()
    task.filename = path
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

unreal.log("SA archive texture import: {} validated PNGs, {} Texture2D assets.".format(len(selected), len(imported)))
for path in imported:
    unreal.log("SA archive texture: " + path)
if len(imported) != len(selected):
    raise RuntimeError("Some validated SA archive PNGs did not import.")
