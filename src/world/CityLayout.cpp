#include "CityLayout.h"
namespace venturas {
void CityLayout::generateMediumDistrict(){
 elements_.clear();
 // Small desert test area: no streets, sidewalks, city blocks or vegetation.
 // The renderer supplies the continuous sand plane beneath these props.
 // One compact single-storey house.
 elements_.push_back({CityElementType::BuildingLot,{-9.0f,2.0f,4.0f},{9.0f,4.0f,8.0f},"venbuildwh_law2"});
 elements_.push_back({CityElementType::BuildingRoof,{-9.0f,4.08f,4.0f},{9.6f,0.22f,8.6f},"genroof02_128"});
 elements_.push_back({CityElementType::BuildingWindows,{-9.0f,2.8f,-0.06f},{3.2f,2.0f,0.08f},"badhousewallb01_256"});
 // A simple metal-look desert watchtower assembled from narrow box sections.
 elements_.push_back({CityElementType::BuildingLot,{10.0f,6.0f,5.0f},{1.0f,12.0f,1.0f},"sw_wallbrick_06"});
 elements_.push_back({CityElementType::BuildingLot,{10.0f,10.8f,5.0f},{3.6f,0.28f,3.6f},"sw_wallbrick_06"});
 elements_.push_back({CityElementType::BuildingLot,{10.0f,11.8f,3.4f},{0.22f,2.0f,0.22f},"sw_wallbrick_06"});
 elements_.push_back({CityElementType::BuildingLot,{10.0f,11.8f,6.6f},{0.22f,2.0f,0.22f},"sw_wallbrick_06"});
 elements_.push_back({CityElementType::BuildingLot,{8.4f,11.8f,5.0f},{0.22f,2.0f,0.22f},"sw_wallbrick_06"});
 elements_.push_back({CityElementType::BuildingLot,{11.6f,11.8f,5.0f},{0.22f,2.0f,0.22f},"sw_wallbrick_06"});
 elements_.push_back({CityElementType::BuildingRoof,{10.0f,13.0f,5.0f},{4.2f,0.2f,4.2f},"genroof02_128"});
 collision_.addObstacle({{-13.5f,0.0f,0.0f},{-4.5f,8.0f,8.0f}});
 collision_.addObstacle({{9.2f,0.0f,4.2f},{10.8f,14.0f,5.8f}});
}
}
