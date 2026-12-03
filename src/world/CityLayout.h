#pragma once
#include "../core/CollisionWorld.h"
#include <string>
#include <vector>
namespace venturas {
enum class CityElementType{Road,Sidewalk,BuildingLot,BuildingRoof,BuildingWindows,TreeTrunk,TreeBranch,TreeCanopy,PalmTrunk,StreetLight,Grass,Mountain};
struct CityElement{CityElementType type;Vec3 center,size;std::string materialSlot;};
class CityLayout{
public:void generateMediumDistrict();const std::vector<CityElement>&elements()const{return elements_;}
 const CollisionWorld&collision()const{return collision_;}
 void addCollisionObstacle(Aabb box){collision_.addObstacle(box);}
 void addGroundSurface(Aabb box){collision_.addGroundSurface(box);}
private:std::vector<CityElement>elements_;CollisionWorld collision_;
};
}
