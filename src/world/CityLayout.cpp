#include "CityLayout.h"
namespace venturas {
void CityLayout::generateMediumDistrict(){
    // Legacy procedural geometry and collision boxes are removed.
    // Do not generate substitute geometry while the VCS2OMP importer is incomplete.
    elements_.clear();
    collision_ = CollisionWorld{};
}
}
