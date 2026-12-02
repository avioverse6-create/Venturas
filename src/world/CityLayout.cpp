#include "CityLayout.h"
namespace venturas {
void CityLayout::generateMediumDistrict(){
 elements_.clear();constexpr float b=28.0f;constexpr int nx=4,nz=3;
 for(int x=0;x<=nx;++x){float px=x*b;
  elements_.push_back({CityElementType::Road,{px,0,42},{8,.1f,112},"road_asphalt"});
  elements_.push_back({CityElementType::Sidewalk,{px-5,.08f,42},{2,.16f,112},"sidewalk_concrete"});
  elements_.push_back({CityElementType::Sidewalk,{px+5,.08f,42},{2,.16f,112},"sidewalk_concrete"});
 }
 for(int z=0;z<=nz;++z){float pz=z*b;
  elements_.push_back({CityElementType::Road,{42,0,pz},{120,.1f,8},"road_asphalt"});
  elements_.push_back({CityElementType::Sidewalk,{42,.08f,pz-5},{120,.16f,2},"sidewalk_concrete"});
  elements_.push_back({CityElementType::Sidewalk,{42,.08f,pz+5},{120,.16f,2},"sidewalk_concrete"});
 }
 for(int x=0;x<nx;++x)for(int z=0;z<nz;++z){
  float cx=x*b+b*.5f,cz=z*b+b*.5f;
  elements_.push_back({CityElementType::BuildingLot,{cx,0,cz},{14,8,16},"building_wall"});
  elements_.push_back({CityElementType::Grass,{cx+9,.02f,cz},{5,.04f,14},"grass"});
  elements_.push_back({CityElementType::Tree,{cx+9,0,cz+4},{2,6,2},"tree_bark_foliage"});
  collision_.addObstacle({{cx-7,0,cz-8},{cx+7,16,cz+8}});
 }
}
}
