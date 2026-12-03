#pragma once
#include <string>
namespace venturas {
struct HudModel {
 float health{100.0f};
 float armour{0.0f};
 int dollars{500};
 int weaponId{0};
 int ammo{0};
 int clip{0};
 float sprint{100.0f};
 float breath{100.0f};
 float vehicleHealth{1000.0f};
 int wantedLevel{0};
 bool inVehicle{false};
 std::string district{"VENTURAS"};
 bool minimapVisible{true};
};
}
