#include "core/CollisionWorld.h"
#include "core/PlayerController.h"
#include "world/CityLayout.h"
#include "assets/SampTextureCatalog.h"
#include <cassert>
#include <cmath>

int main(){
 using namespace venturas;
 CollisionWorld obstacles;
 obstacles.addObstacle({{1,0,1},{3,5,3}});
 assert(obstacles.overlaps({2,1,2},.3f));
 assert(!obstacles.overlaps({5,1,5},.3f));

 // Spawn selection must use elevation as well as horizontal proximity. A
 // bridge deck and a lower street can overlap in XZ; choose the deck nearest
 // the requested spawn height instead of whichever AABB was inserted first.
 CollisionWorld stackedRoads;
 stackedRoads.addGroundSurface({{0,8.0f,0},{10,8.5f,10}});
 stackedRoads.addGroundSurface({{0,19.0f,0},{10,19.5f,10}});
 Vec3 selectedGround{};
 assert(stackedRoads.nearestGroundPoint({5,20.0f,5},250.0f,selectedGround));
 assert(std::fabs(selectedGround.y-19.5f)<0.001f);

 // A spawn marker can be outside the imported map's 250 m local search
 // radius. It must still resolve to a road instead of leaving the player
 // airborne and suppressing the character renderer.
 CollisionWorld distantRoad;
 distantRoad.addGroundSurface({{1000,0,1000},{1020,0.2f,1020}});
 Vec3 fallbackGround{};
 assert(distantRoad.nearestGroundPoint({0,169.7f,0},250.0f,fallbackGround));
 assert(fallbackGround.x>=1000.0f&&fallbackGround.x<=1020.0f);
 assert(fallbackGround.y==0.2f);

 // Imported road AABBs can be several metres thick. The runtime must use
 // their upper face as the walkable plane instead of rejecting the surface.
 CollisionWorld ground;
 ground.addGroundSurface({{0,4.0f,0},{10,8.5f,10}});
 PlayerState p;
 p.position={5,20,5};
 PlayerController pc;
 pc.update(p,{0,1,false,false},.05f,ground);
 assert(p.spawnResolved&&p.grounded);
 assert(std::fabs(p.position.y-8.545f)<0.01f);
 assert(p.animation==PlayerAnimation::Walk&&p.position.z>5.0f);
 pc.update(p,{0,0,false,false},.05f,ground);
 assert(p.animation==PlayerAnimation::IdleLook&&p.idleSeconds>0);

 // A jump is an edge-triggered impulse and must not be snapped back to the
 // road while its upward velocity is positive.
 const float beforeJump=p.position.y;
 pc.update(p,{0,0,false,true},.05f,ground);
 assert(!p.grounded&&p.verticalVelocity>0.0f);
 pc.update(p,{0,0,false,true},.05f,ground);
 assert(p.position.y>beforeJump);

 CityLayout city;
 city.generateMediumDistrict();
 assert(city.elements().empty());
 assert(city.collision().obstacleCount()==0);
 return 0;
}
