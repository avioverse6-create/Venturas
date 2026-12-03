#include "CityLayout.h"
namespace venturas {
void CityLayout::generateMediumDistrict(){
    elements_.clear();
    collision_ = CollisionWorld{};
    // The imported VCS2OMP package contains placed models but no continuous terrain mesh.
    // Provide a broad, explicit spawn-area ground surface until terrain tiles are imported.
    constexpr float spawnX=6400.59f, spawnY=19.92f, spawnZ=169.71f, halfExtent=1200.0f;
    collision_.addObstacle({{spawnX-halfExtent,spawnY-0.12f,spawnZ-halfExtent},
                             {spawnX+halfExtent,spawnY,spawnZ+halfExtent}});
}
}
