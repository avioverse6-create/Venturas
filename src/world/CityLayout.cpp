#include "CityLayout.h"
namespace venturas {
void CityLayout::generateMediumDistrict(){
 elements_.clear();constexpr float b=28.0f;constexpr int nx=4,nz=3;
 for(int x=0;x<=nx;++x){float px=x*b;
  elements_.push_back({CityElementType::Road,{px,0,42},{8,.1f,112},"road1256"});
  elements_.push_back({CityElementType::Sidewalk,{px-5,.08f,42},{2,.16f,112},"vegaspavement2_256"});
  elements_.push_back({CityElementType::Sidewalk,{px+5,.08f,42},{2,.16f,112},"vegaspavement2_256"});
 }
 for(int z=0;z<=nz;++z){float pz=z*b;
  elements_.push_back({CityElementType::Road,{42,.025f,pz},{120,.1f,8},"road1256"});
  elements_.push_back({CityElementType::Sidewalk,{42,.105f,pz-5},{120,.16f,2},"vegaspavement2_256"});
  elements_.push_back({CityElementType::Sidewalk,{42,.105f,pz+5},{120,.16f,2},"vegaspavement2_256"});
 }
 constexpr const char* walls[]{"brickred","venbuildwh_law2","sw_wallbrick_06"};
 for(int x=0;x<nx;++x)for(int z=0;z<nz;++z){
  float cx=x*b+b*.5f,cz=z*b+b*.5f;
  const char* wall=walls[(x+z)%3];
  elements_.push_back({CityElementType::BuildingLot,{cx,0,cz},{14,8,16},wall});
  elements_.push_back({CityElementType::BuildingRoof,{cx,8.05f,cz},{14.2f,.15f,16.2f},"genroof02_128"});
  elements_.push_back({CityElementType::BuildingWindows,{cx,4.2f,cz-8.08f},{8,3.2f,.08f},"badhousewallb01_256"});
  elements_.push_back({CityElementType::Grass,{cx+9,.02f,cz},{5,.04f,14},"des_dirtgrassmixbmp"});
  elements_.push_back({CityElementType::TreeTrunk,{cx+9,0.02f,cz+4},{.65f,4.8f,.65f},"sm_bark_light"});
  elements_.push_back({CityElementType::TreeCanopy,{cx+9,4.65f,cz+4},{3.6f,3.4f,3.6f},"newtreeleaves128"});
  elements_.push_back({CityElementType::PalmTrunk,{cx-9,0.02f,cz+4},{.8f,6.4f,.8f},"sm_bark_light"});
  elements_.push_back({CityElementType::TreeCanopy,{cx-9,6.05f,cz+4},{8.0f,3.8f,8.0f},"vegaspalm01_128"});
  elements_.push_back({CityElementType::Grass,{cx-9,.02f,cz+4},{4,.04f,5},"des_dirtgrassmixc"});
  collision_.addObstacle({{cx-7,0,cz-8},{cx+7,16,cz+8}});
 }
}
}
