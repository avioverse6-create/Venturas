#pragma once
#include "Vec3.h"
#include <vector>
namespace venturas {
struct Aabb{Vec3 min,max;};
class CollisionWorld{
public:
 void addObstacle(Aabb box);
 bool overlaps(const Vec3& point,float radius)const;
 Vec3 moveWithCollision(Vec3 position,Vec3 delta,float radius)const;
 std::size_t obstacleCount()const{return obstacles_.size();}
private: std::vector<Aabb> obstacles_;
};
}
