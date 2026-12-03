#pragma once
#include "Vec3.h"
#include <cstdint>
#include <unordered_map>
#include <vector>
namespace venturas {
struct Aabb{Vec3 min,max;};
class CollisionWorld{
public:
 void addObstacle(Aabb box);
 void addGroundSurface(Aabb box);
 bool nearestGroundPoint(const Vec3& reference,float maxDistance,Vec3& groundPoint)const;
 bool overlaps(const Vec3& point,float radius,float height=1.75f)const;
 bool groundHeightAt(float x,float z,float referenceY,float maxDrop,float maxRise,float radius,float& groundY)const;
 Vec3 moveWithCollision(Vec3 position,Vec3 delta,float radius,float height=1.75f)const;
 std::size_t obstacleCount()const{return obstacles_.size();}
private:
 static constexpr float kCellSize=32.0f;
 static int64_t cellKey(int x,int z){return static_cast<int64_t>((static_cast<uint64_t>(static_cast<uint32_t>(x))<<32)|static_cast<uint32_t>(z));}
 std::vector<Aabb> obstacles_;
 std::vector<Aabb> groundSurfaces_;
 std::unordered_map<int64_t,std::vector<std::size_t>> cells_;
 std::vector<std::size_t> largeObstacles_;
 mutable std::vector<uint32_t> queryMarks_;
 mutable uint32_t queryGeneration_=0;
};
}
