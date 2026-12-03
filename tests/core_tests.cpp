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
