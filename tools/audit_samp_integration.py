#!/usr/bin/env python3
"""Static audit for the SA texture intake and city-blockout material wiring.

This does not replace an Unreal Editor import/build or an in-engine visual test.
"""
import csv
import os
import re
import sys

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
MANIFEST = os.path.join(ROOT, "assets", "samp-texture-manifest.csv")
VALIDATION = os.path.join(ROOT, "assets", "samp-texture-validation.csv")
CPP = os.path.join(ROOT, "Source", "Venturas", "World", "VenturasCityBlockout.cpp")
MATERIAL_BUILDER = os.path.join(ROOT, "tools", "build_samp_archive_materials.py")
RAW = os.path.join(ROOT, "assets", "samp", "raw")

def read_csv(path):
    with open(path, newline="", encoding="utf-8-sig") as handle:
        return list(csv.DictReader(handle))

def main():  # Re-audited after the verified Vegas road and sidewalk PNGs were imported.
    errors = []
    manifest = read_csv(MANIFEST)
    validated = read_csv(VALIDATION)
    with open(CPP, encoding="utf-8") as handle:
        cpp = handle.read()
    with open(MATERIAL_BUILDER, encoding="utf-8") as handle:
        builder = handle.read()

    names = [row["texture_name"].strip() for row in manifest]
    if len(names) != len(set(names)):
        errors.append("Duplicate texture_name entries in manifest.")

    validated_names = {row["texture_name"].strip() for row in validated}
    mapped_names = set(re.findall(r"M_SA_([A-Za-z0-9_]+)", cpp))
    required_component_materials = {
        "Roads": "M_SA_road1256",
        "Sidewalks": "M_SA_vegaspavement2_256",
        "Buildings": "M_SA_brickred",
        "BuildingStone": "M_SA_sw_wallbrick_06",
        "BuildingStucco": "M_SA_venbuildwh_law2",
        "BuildingRoofs": "M_SA_genroof02_128",
        "BuildingWindows": "M_SA_badhousewallb01_256",
        "TreeTrunks": "M_SA_sm_bark_light",
        "TreeCrowns": "M_SA_newtreeleaves128",
        "GrassPatches": "M_SA_des_dirtgrassmixbmp",
        "GroundBlend": "M_SA_des_dirt2blend",
        "GroundGrassAlt": "M_SA_des_dirtgrassmixc",
        "PalmTrunks": "M_SA_vegaspalm01_128",
        "Curbs": "M_SA_comptwall23",
        "Planters": "M_SA_sw_wallbrick_06",
        "StreetBenches": "M_SA_sw_wallbrick_06",
    }
    for component, material in required_component_materials.items():
        if component not in cpp or material not in cpp:
            errors.append("Missing SA material assignment for component: " + component)
    missing_validation = sorted(set(names) - validated_names)
    if missing_validation:
        errors.append("Manifest textures absent from validation report: " + ", ".join(missing_validation))

    missing_files = sorted(name for name in names
                           if not os.path.isfile(os.path.join(RAW, name + ".png")))
    if missing_files:
        errors.append("Manifest textures absent from assets/samp/raw: " + ", ".join(missing_files))

    if 'row["texture_name"]' not in builder or 'row["material_slot"]' not in builder:
        errors.append("Material builder is missing manifest texture/material-slot handling.")

    by_name = {row["texture_name"].strip(): row for row in manifest}
    wired = sorted(set(names) & mapped_names)
    unwired = sorted(set(names) - mapped_names)

    print("SA archive integration audit")
    print("Manifest entries: {}".format(len(names)))
    print("Validated entries: {}".format(len(validated_names)))
    print("PNG files present: {}".format(len(names) - len(missing_files)))
    print("Texture materials referenced by city blockout: {}/{}".format(len(wired), len(names)))
    if unwired:
        print("Not currently referenced by city blockout: " + ", ".join(unwired))
    for name in wired:
        print("[WIRED] {} ({})".format(name, by_name[name]["material_slot"]))
    for error in errors:
        print("[ERROR] " + error, file=sys.stderr)
    if errors:
        return 1
    print("Static audit passed. Unreal asset generation and in-engine appearance remain unverified.")
    return 0

if __name__ == "__main__":
    sys.exit(main())
