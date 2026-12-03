#include "CollisionWorld.h"
#include <algorithm>
#include <cmath>
namespace venturas {
void CollisionWorld::addGroundSurface(Aabb b){
 if(b.min.x>b.max.x)std::swap(b.min.x,b.max.x);
 if(b.min.y>b.max.y)std::swap(b.min.y,b.max.y);
 if(b.min.z>b.max.z)std::swap(b.min.z,b.max.z);
 // The importer stores the complete road-model AABB. Its vertical thickness
 // is not the walkable height: the top face is the road support plane. Keeping
 // the full AABB here rejected broad road meshes and left the player with no
 // nearby spawn surface (the nearest accepted surface could be hundreds of
 // metres away).
 const float top=b.max.y;
 if(!std::isfinite(top))return;
 b.min.y=top;
 b.max.y=top;
 groundSurfaces_.push_back(b);
}
bool CollisionWorld::nearestGroundPoint(const Vec3& reference,float maxDistance,Vec3& groundPoint)const{
 const float maxD2=maxDistance*maxDistance;float best=maxD2;bool found=false;
 for(const auto&b:groundSurfaces_){
  const float mx=std::min(0.6f,(b.max.x-b.min.x)*0.20f),mz=std::min(0.6f,(b.max.z-b.min.z)*0.20f);
  const float x=std::clamp(reference.x,b.min.x+mx,b.max.x-mx);
  const float z=std::clamp(reference.z,b.min.z+mz,b.max.z-mz);
  const float dx=x-reference.x,dy=b.max.y-reference.y,dz=z-reference.z;
  // Compare the full 3D distance. The old XZ-only search could choose a
  // nearby elevated bridge/roof-like road segment even when a lower road
  // surface was much closer to the player's actual spawn height.
  const float d2=dx*dx+dy*dy+dz*dz;
  if(std::isfinite(d2)&&d2<best){best=d2;groundPoint={x,b.max.y,z};found=true;}
 }
 // If the authored spawn is outside the imported map's local search radius,
 // still place the player on the nearest imported road instead of leaving the
 // camera at the raw spawn altitude with no character rendered.
 if(!found){
  float nearest=INFINITY;
  for(const auto&b:groundSurfaces_){
   const float mx=std::min(0.6f,(b.max.x-b.min.x)*0.20f),mz=std::min(0.6f,(b.max.z-b.min.z)*0.20f);
   const float x=std::clamp(reference.x,b.min.x+mx,b.max.x-mx);
   const float z=std::clamp(reference.z,b.min.z+mz,b.max.z-mz);
   const float dx=x-reference.x,dy=b.max.y-reference.y,dz=z-reference.z;
   const float d2=dx*dx+dy*dy+dz*dz;
   if(std::isfinite(d2)&&d2<nearest){nearest=d2;groundPoint={x,b.max.y,z};found=true;}
  }
 }
 return found;
}
void CollisionWorld::addObstacle(Aabb b){
 if(b.min.x>b.max.x)std::swap(b.min.x,b.max.x);
 if(b.min.y>b.max.y)std::swap(b.min.y,b.max.y);
 if(b.min.z>b.max.z)std::swap(b.min.z,b.max.z);
 const std::size_t index=obstacles_.size();obstacles_.push_back(b);queryMarks_.push_back(0);
 const int minX=static_cast<int>(std::floor(b.min.x/kCellSize)),maxX=static_cast<int>(std::floor(b.max.x/kCellSize));
 const int minZ=static_cast<int>(std::floor(b.min.z/kCellSize)),maxZ=static_cast<int>(std::floor(b.max.z/kCellSize));
 const int64_t cellCount=static_cast<int64_t>(maxX-minX+1)*(maxZ-minZ+1);
 if(cellCount>256){largeObstacles_.push_back(index);return;}
 for(int x=minX;x<=maxX;++x)for(int z=minZ;z<=maxZ;++z)cells_[cellKey(x,z)].push_back(index);
}
bool CollisionWorld::overlaps(const Vec3&p,float r,float height)const{
 if(++queryGeneration_==0){std::fill(queryMarks_.begin(),queryMarks_.end(),0);queryGeneration_=1;}
 auto test=[&](std::size_t index){
  if(queryMarks_[index]==queryGeneration_)return false;
  queryMarks_[index]=queryGeneration_;
  const auto&b=obstacles_[index];
  const float x=std::clamp(p.x,b.min.x,b.max.x),z=std::clamp(p.z,b.min.z,b.max.z);
  const float dx=p.x-x,dz=p.z-z;
  return dx*dx+dz*dz<r*r&&p.y<b.max.y&&p.y+height>b.min.y;
 };
 for(std::size_t index:largeObstacles_)if(test(index))return true;
 const int minX=static_cast<int>(std::floor((p.x-r)/kCellSize)),maxX=static_cast<int>(std::floor((p.x+r)/kCellSize));
 const int minZ=static_cast<int>(std::floor((p.z-r)/kCellSize)),maxZ=static_cast<int>(std::floor((p.z+r)/kCellSize));
 for(int x=minX;x<=maxX;++x)for(int z=minZ;z<=maxZ;++z){
  auto found=cells_.find(cellKey(x,z));if(found==cells_.end())continue;
  for(std::size_t index:found->second)if(test(index))return true;
 }
 return false;
}
bool CollisionWorld::groundHeightAt(float x,float z,float referenceY,float maxDrop,float maxRise,float radius,float&groundY)const{
 if(!std::isfinite(x)||!std::isfinite(z)||!std::isfinite(referenceY)||maxDrop<0.0f||maxRise<0.0f)return false;
 float best=-INFINITY;bool found=false;
 for(const auto&b:groundSurfaces_){
  if(x+radius<b.min.x||x-radius>b.max.x||z+radius<b.min.z||z-radius>b.max.z)continue;
  const float top=b.max.y;
  if(top>referenceY+maxRise||top<referenceY-maxDrop)continue;
  if(!found||top>best){best=top;found=true;}
 }
 if(found)groundY=best;
 return found;
}
Vec3 CollisionWorld::moveWithCollision(Vec3 p,Vec3 d,float r,float height)const{
 Vec3 q=p;q.x+=d.x;if(overlaps(q,r,height))q.x=p.x;
 q.z+=d.z;if(overlaps(q,r,height))q.z=p.z;
 q.y+=d.y;if(overlaps(q,r,height))q.y=p.y;
 return q;
}
}
