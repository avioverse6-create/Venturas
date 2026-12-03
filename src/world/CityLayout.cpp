#include "CityLayout.h"
namespace venturas {
void CityLayout::generateMediumDistrict(){
    // The imported VCS2OMP map supplies geometry and collision. Do not invent
    // a large flat support plane: it was in the wrong coordinate basis and
    // caused the player to walk/fall far below the actual map.
    elements_.clear();
    collision_ = CollisionWorld{};
}
}
