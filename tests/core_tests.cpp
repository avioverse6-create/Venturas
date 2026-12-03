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
 CityLayout city;city.generateMediumDistrict();assert(city.elements().size()>60);
 int roads=0,mountains=0,branches=0,canopies=0;
 for(const auto&e:city.elements()){
  if(e.type==CityElementType::Road)++roads;
  if(e.type==CityElementType::Mountain)++mountains;
  if(e.type==CityElementType::TreeBranch)++branches;
  if(e.type==CityElementType::TreeCanopy)++canopies;
 }
 assert(roads>=50&&mountains==4&&branches>=80&&canopies>=40);
 assert(city.collision().obstacleCount()==12);return 0;
}
