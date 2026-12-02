# Run inside Unreal Editor with the Python Editor Script Plugin enabled.
# Put original PNG downloads from GamerX.mp in assets/gamerx/raw/ before running.
import os
import unreal

PROJECT_ROOT = os.path.abspath(os.path.join(unreal.Paths.project_dir(), ".."))
SOURCE_DIR = os.path.join(PROJECT_ROOT, "assets", "gamerx", "raw")
DESTINATION = "/Game/Venturas/Textures/GamerX"

if not os.path.isdir(SOURCE_DIR):
    raise RuntimeError("GamerX raw texture folder not found: " + SOURCE_DIR)

png_files = sorted(
    os.path.join(SOURCE_DIR, name)
    for name in os.listdir(SOURCE_DIR)
    if name.lower().endswith(".png")
)

if not png_files:
    raise RuntimeError(
        "No PNG files found. Download the original PNGs from GamerX.mp texture pages "
        "and place them in assets/gamerx/raw/. No substitute textures are permitted."
    )

tasks = []
for filename in png_files:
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

unreal.log("GamerX import complete. Imported texture assets: {}".format(len(imported)))
for path in imported:
    unreal.log("GamerX texture: " + path)
