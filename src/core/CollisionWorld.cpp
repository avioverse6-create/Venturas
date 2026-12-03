#include "CollisionWorld.h"
#include <algorithm>
#include <cmath>
namespace venturas {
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
 auto test=[&](std::size_t index){const auto&b=obstacles_[index];if(x+radius<b.min.x||x-radius>b.max.x||z+radius<b.min.z||z-radius>b.max.z)return;
  const float thickness=b.max.y-b.min.y;
  // Walkable support candidates are thin horizontal surfaces, not building walls or roofs.
  if(thickness>2.0f)return;
  const float top=b.max.y;if(top>referenceY+maxRise||top<referenceY-maxDrop)return;
  if(!found||top>best){best=top;found=true;}};
 const int minX=static_cast<int>(std::floor((x-radius)/kCellSize)),maxX=static_cast<int>(std::floor((x+radius)/kCellSize));
 const int minZ=static_cast<int>(std::floor((z-radius)/kCellSize)),maxZ=static_cast<int>(std::floor((z+radius)/kCellSize));
 for(std::size_t index:largeObstacles_)test(index);
 for(int cx=minX;cx<=maxX;++cx)for(int cz=minZ;cz<=maxZ;++cz){auto it=cells_.find(cellKey(cx,cz));if(it!=cells_.end())for(std::size_t index:it->second)test(index);}
 if(found)groundY=best;return found;
}
Vec3 CollisionWorld::moveWithCollision(Vec3 p,Vec3 d,float r,float height)const{
 Vec3 q=p;q.x+=d.x;if(overlaps(q,r,height))q.x=p.x;
 q.z+=d.z;if(overlaps(q,r,height))q.z=p.z;
 q.y+=d.y;if(overlaps(q,r,height))q.y=p.y;
 return q;
}
}
