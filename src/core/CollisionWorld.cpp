#include "CollisionWorld.h"
#include <algorithm>
namespace venturas {
void CollisionWorld::addObstacle(Aabb b){obstacles_.push_back(b);}
bool CollisionWorld::overlaps(const Vec3&p,float r)const{
 for(const auto&b:obstacles_){
  float x=std::clamp(p.x,b.min.x,b.max.x),z=std::clamp(p.z,b.min.z,b.max.z);
  float dx=p.x-x,dz=p.z-z;
  if(dx*dx+dz*dz<r*r&&p.y>=b.min.y-r&&p.y<=b.max.y+r)return true;
 }return false;
}
Vec3 CollisionWorld::moveWithCollision(Vec3 p,Vec3 d,float r)const{
 Vec3 q=p;q.x+=d.x;if(overlaps(q,r))q.x=p.x;
 q.z+=d.z;if(overlaps(q,r))q.z=p.z;
 q.y+=d.y;if(overlaps(q,r))q.y=p.y;
 return q;
}
}
