#pragma once
#include <string>
namespace venturas {
struct HudModel {
 float health{100.0f};
 float armour{0.0f};
 int dollars{500};
 std::string district{"VENTURAS"};
 bool minimapVisible{true};
};
}
