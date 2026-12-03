# Run this single file in Unreal Editor after enabling the Python Editor Script Plugin.
# It imports the 13 SHA-256-verified PNGs, builds their materials, then refreshes
# every placed AVenturasCityBlockout actor so the roads, houses, roofs, windows and tree foliage
# receive the generated material assets. Evening lighting is part of the actor.
import os
import unreal

ROOT = os.path.abspath(unreal.Paths.project_dir())
TOOLS = os.path.join(ROOT, "tools")

def run_editor_script(filename):
    path = os.path.join(TOOLS, filename)
    if not os.path.isfile(path):
        raise RuntimeError("Required script not found: " + path)
    with open(path, "r", encoding="utf-8-sig") as f:
        source = f.read()
    exec(compile(source, path, "exec"), globals(), globals())

run_editor_script("import_samp_archive_textures.py")
run_editor_script("build_samp_archive_materials.py")

required_materials = [
    "M_SA_des_dirt2track",
    "M_SA_comptwall23",
    "M_SA_brickred",
    "M_SA_sw_wallbrick_06",
    "M_SA_venbuildwh_law2",
    "M_SA_genroof02_128",
    "M_SA_badhousewallb01_256",
    "M_SA_des_dirtgrassmixbmp",
    "M_SA_newtreeleaves128",
    "M_SA_sm_bark_light",
    "M_SA_des_dirt2blend",
    "M_SA_des_dirtgrassmixc",
    "M_SA_vegaspalm01_128",
]
material_root = "/Game/Venturas/Materials/SAArchive/"
missing = [
    name for name in required_materials
    if not unreal.load_asset(material_root + name + "." + name)
]
if missing:
    raise RuntimeError("City material assets failed verification: " + ", ".join(missing))

subsystem = unreal.get_editor_subsystem(unreal.EditorActorSubsystem)
actors = subsystem.get_all_level_actors()
refreshed = 0
for actor in actors:
    if actor.get_class().get_name() == "VenturasCityBlockout":
        actor.rerun_construction_scripts()
        refreshed += 1

unreal.log("SA archive application complete: {} materials verified; {} city blockout actors refreshed.".format(
    len(required_materials), refreshed
))
if refreshed == 0:
    unreal.log_warning(
        "No VenturasCityBlockout actor is placed in the current level. "
        "Place AVenturasCityBlockout in the level, then run this script again."
    )
