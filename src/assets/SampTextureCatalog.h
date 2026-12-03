#pragma once
#include <array>
#include <string_view>

namespace venturas {
struct SampTextureAsset {
    std::string_view name;
    std::string_view file;
    std::string_view materialSlot;
};

// These are the 13 original GTA:SA/SA-MP texture PNGs already stored in
// assets/samp/raw. The Android renderer loads each file and binds it by slot.
inline constexpr std::array<SampTextureAsset, 13> kSampTextureCatalog{{
    {"des_dirt2blend", "samp/des_dirt2blend.png", "terrain_blend"},
    {"des_dirt2track", "samp/des_dirt2track.png", "road_surface"},
    {"des_dirtgrassmixbmp", "samp/des_dirtgrassmixbmp.png", "grass_ground"},
    {"des_dirtgrassmixc", "samp/des_dirtgrassmixc.png", "grass_ground_alt"},
    {"brickred", "samp/brickred.png", "building_brick"},
    {"comptwall23", "samp/comptwall23.png", "sidewalk_concrete"},
    {"badhousewallb01_256", "samp/badhousewallb01_256.png", "building_windows"},
    {"genroof02_128", "samp/genroof02_128.png", "building_roof"},
    {"sw_wallbrick_06", "samp/sw_wallbrick_06.png", "building_stone"},
    {"venbuildwh_law2", "samp/venbuildwh_law2.png", "building_stucco"},
    {"newtreeleaves128", "samp/newtreeleaves128.png", "tree_leaves"},
    {"sm_bark_light", "samp/sm_bark_light.png", "tree_bark"},
    {"vegaspalm01_128", "samp/vegaspalm01_128.png", "palm_bark"},
}};

constexpr const SampTextureAsset* findSampTexture(std::string_view name) {
    for (const auto& texture : kSampTextureCatalog) {
        if (texture.name == name) return &texture;
    }
    return nullptr;
}
}
