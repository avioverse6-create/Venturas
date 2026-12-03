#include "CityLayout.h"
namespace venturas {
void CityLayout::generateMediumDistrict(){
    // Desert-only scene: the house and lookout tower are loaded from original
    // GTA SA DFF/TXD assets by the renderer. Keep procedural geometry empty.
    elements_.clear();
    // Matching coarse collision bounds keep the player outside the imported
    // static models while detailed per-mesh collision is not yet available.
    collision_.addObstacle({{10.5f,0.0f,16.0f},{21.5f,5.4f,28.0f}}); // house 3556
    collision_.addObstacle({{-22.5f,0.0f,25.5f},{-13.5f,17.2f,34.5f}}); // lookout tower 3279
}
}
