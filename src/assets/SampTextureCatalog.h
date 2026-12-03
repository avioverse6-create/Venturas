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
inline constexpr std::array<SampTextureAsset, 16> kSampTextureCatalog{{
    {"des_dirt2blend", "des_dirt2blend.png", "terrain_blend"},
    {"des_dirt2track", "des_dirt2track.png", "road_surface"},
    {"des_dirtgrassmixbmp", "des_dirtgrassmixbmp.png", "grass_ground"},
    {"des_dirtgrassmixc", "des_dirtgrassmixc.png", "grass_ground_alt"},
    {"brickred", "brickred.png", "building_brick"},
    {"comptwall23", "comptwall23.png", "sidewalk_concrete"},
    {"badhousewallb01_256", "badhousewallb01_256.png", "building_windows"},
    {"genroof02_128", "genroof02_128.png", "building_roof"},
    {"sw_wallbrick_06", "sw_wallbrick_06.png", "building_stone"},
    {"venbuildwh_law2", "venbuildwh_law2.png", "building_stucco"},
    {"newtreeleaves128", "newtreeleaves128.png", "tree_leaves"},
    {"sm_bark_light", "sm_bark_light.png", "tree_bark"},
    {"vegaspalm01_128", "vegaspalm01_128.png", "palm_bark"},
    {"road1256", "road1256.png", "road_surface"},
    {"vegaspavement2_256", "vegaspavement2_256.png", "sidewalk_surface"},
    {"des_rocky1", "des_rocky1.png", "mountain_rock"},
}};

constexpr const SampTextureAsset* findSampTexture(std::string_view name) {
    for (const auto& texture : kSampTextureCatalog) {
        if (texture.name == name) return &texture;
    }
    return nullptr;
}
}
