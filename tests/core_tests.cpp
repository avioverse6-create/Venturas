#include "core/CollisionWorld.h"
#include "core/PlayerController.h"
#include "world/CityLayout.h"
#include "assets/SampTextureCatalog.h"
#include <string_view>
#include <cassert>
int main(){using namespace venturas;
 CollisionWorld c;c.addObstacle({{1,0,1},{3,5,3}});
 assert(c.overlaps({2,1,2},.3f));assert(!c.overlaps({5,1,5},.3f));
 PlayerState p;PlayerController pc;pc.update(p,{0,1,false},.05f,c);
 assert(p.animation==PlayerAnimation::Walk&&p.position.z>0);
 pc.update(p,{0,0,false},.05f,c);assert(p.animation==PlayerAnimation::IdleLook&&p.idleSeconds>0);
 CityLayout city;city.generateMediumDistrict();
 // The current target scene is deliberately an empty desert until original
 // SA-MP DFF/TXD house and tower assets are imported. No primitive substitutes.
 assert(city.elements().empty());
 assert(city.collision().obstacleCount()==2);return 0;
}
