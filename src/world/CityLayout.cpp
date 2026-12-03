#include "CityLayout.h"
#include <cmath>
namespace venturas {
void CityLayout::generateMediumDistrict(){
 elements_.clear();constexpr float b=28.0f;constexpr int nx=4,nz=3;
 // Build a road grid without overlapping coplanar rectangles: road segments stop at
 // each junction and a single square intersection tile fills the gap.
 constexpr float roadHalf=4.0f, curbHalf=5.0f;
 for(int ix=0;ix<=nx;++ix){
  const float px=ix*b;
  for(int iz=0;iz<nz;++iz){
   const float z0=iz*b+roadHalf,z1=(iz+1)*b-roadHalf;
   elements_.push_back({CityElementType::Road,{px,0.0f,(z0+z1)*.5f},{8,.08f,z1-z0},"road1256"});
  }
 }
 for(int iz=0;iz<=nz;++iz){
  const float pz=iz*b;
  for(int ix=0;ix<nx;++ix){
   const float x0=ix*b+roadHalf,x1=(ix+1)*b-roadHalf;
   elements_.push_back({CityElementType::Road,{(x0+x1)*.5f,0.0f,pz},{x1-x0,.08f,8},"road1256"});
  }
 }
 for(int ix=0;ix<=nx;++ix)for(int iz=0;iz<=nz;++iz){
  elements_.push_back({CityElementType::Road,{ix*b,0.0f,iz*b},{8,.081f,8},"road1256"});
 }
 // Sidewalk segments are split at junctions as well, so they never z-fight.
 for(int ix=0;ix<=nx;++ix){
  const float px=ix*b;
  for(int iz=0;iz<nz;++iz){
   const float z0=iz*b+roadHalf,z1=(iz+1)*b-roadHalf;
   for(float side:{-1.0f,1.0f})
    elements_.push_back({CityElementType::Sidewalk,{px+side*curbHalf,.075f,(z0+z1)*.5f},{2,.12f,z1-z0},"vegaspavement2_256"});
  }
 }
 for(int iz=0;iz<=nz;++iz){
  const float pz=iz*b;
  for(int ix=0;ix<nx;++ix){
   const float x0=ix*b+roadHalf,x1=(ix+1)*b-roadHalf;
   for(float side:{-1.0f,1.0f})
    elements_.push_back({CityElementType::Sidewalk,{(x0+x1)*.5f,.075f,pz+side*curbHalf},{x1-x0,.12f,2},"vegaspavement2_256"});
  }
 }
 constexpr const char* walls[]{"brickred","venbuildwh_law2","sw_wallbrick_06"};
 auto addTree=[&](float x,float z,int kind,float scale){
  const float h=(kind==3?7.2f:(kind==1?7.8f:5.0f))*scale;
  const float trunk=(kind==3?0.34f:0.42f)*scale;
  elements_.push_back({kind==3?CityElementType::PalmTrunk:CityElementType::TreeTrunk,{x,0.02f,z},{trunk,h,trunk},"sm_bark_light"});
  if(kind==0){ // broadleaf: irregular lateral branches and separated leaf clusters
   for(int k=0;k<5;++k){float a=k*1.256637f+0.23f;float sy=(k%2?0.7f:1.15f)*scale;
    float dx=std::cos(a)*1.45f*scale,dz=std::sin(a)*1.45f*scale;
    elements_.push_back({CityElementType::TreeBranch,{x, h*.52f+sy*.15f,z},{dx,sy,dz},"sm_bark_light"});
    elements_.push_back({CityElementType::TreeCanopy,{x+dx,h*.72f+sy,z+dz},{1.65f*scale,1.8f*scale,1.65f*scale},"newtreeleaves128"});
   }
   elements_.push_back({CityElementType::TreeCanopy,{x,h*.78f,z},{2.15f*scale,2.1f*scale,2.15f*scale},"newtreeleaves128"});
  }else if(kind==1){ // conifer: tiered branches and compact foliage layers
   for(int tier=0;tier<4;++tier){float yy=h*(0.38f+tier*.14f),rad=(2.0f-tier*.32f)*scale;
    for(int k=0;k<4;++k){float a=k*1.5707963f+tier*.35f,dx=std::cos(a)*rad,dz=std::sin(a)*rad;
     elements_.push_back({CityElementType::TreeBranch,{x,yy,z},{dx,.55f*scale,dz},"sm_bark_light"});
     // Every conifer branch terminates in its own foliage cluster, not bare wood.
     elements_.push_back({CityElementType::TreeCanopy,{x+dx,yy+.62f*scale,z+dz},{1.05f*scale,1.18f*scale,1.05f*scale},"newtreeleaves128"});
    }
    elements_.push_back({CityElementType::TreeCanopy,{x,yy+.65f*scale,z},{rad*1.35f,1.55f*scale,rad*1.35f},"newtreeleaves128"});
   }
  }else if(kind==2){ // desert mesquite: asymmetrical forked crown
   for(int k=0;k<3;++k){float a=k*2.0943951f+0.4f,dx=std::cos(a)*2.1f*scale,dz=std::sin(a)*2.1f*scale;
    elements_.push_back({CityElementType::TreeBranch,{x,h*.62f,z},{dx,1.25f*scale,dz},"sm_bark_light"});
    elements_.push_back({CityElementType::TreeCanopy,{x+dx,h*.88f+0.5f*scale,z+dz},{1.55f*scale,1.35f*scale,1.55f*scale},"newtreeleaves128"});
   }
  }else{ // palm: several long, radial fronds from the crown
   for(int k=0;k<7;++k){float a=k*0.8975979f,dx=std::cos(a)*2.5f*scale,dz=std::sin(a)*2.5f*scale;
    elements_.push_back({CityElementType::TreeBranch,{x,h*.91f,z},{dx,.35f*scale,dz},"sm_bark_light"});
    elements_.push_back({CityElementType::TreeCanopy,{x+dx*.55f,h*.91f+0.45f*scale,z+dz*.55f},{2.6f*scale,1.15f*scale,1.0f*scale},"vegaspalm01_128"});
   }
  }
 };
 for(int x=0;x<nx;++x)for(int z=0;z<nz;++z){
  float cx=x*b+b*.5f,cz=z*b+b*.5f;
  const char* wall=walls[(x+z)%3];
  elements_.push_back({CityElementType::BuildingLot,{cx,0,cz},{14,8,16},wall});
  elements_.push_back({CityElementType::BuildingRoof,{cx,8.05f,cz},{14.2f,.15f,16.2f},"genroof02_128"});
  elements_.push_back({CityElementType::BuildingWindows,{cx,4.2f,cz-8.08f},{8,3.2f,.08f},"badhousewallb01_256"});
  elements_.push_back({CityElementType::Grass,{cx+9,.02f,cz},{5,.04f,14},"des_dirtgrassmixbmp"});
  const int kind=(x*3+z*5)%4;
  addTree(cx+9,cz+4,kind,0.82f+0.09f*((x+z)%3));
  addTree(cx-9,cz+4,(kind+1)%4,0.88f+0.07f*((x+2*z)%3));
  addTree(cx+8,cz-5,(kind+2)%4,0.68f+0.06f*((x+z)%3));
  if((x+z)%2!=0)addTree(cx-8,cz-5,(kind+3)%4,0.62f+0.05f*((2*x+z)%3));
  collision_.addObstacle({{cx-7,0,cz-8},{cx+7,16,cz+8}});
 }
 // Distant irregular mountain ranges around the playable district. Geometry is
 // generated as a height field by the renderer, not as billboard circles.
 elements_.push_back({CityElementType::Mountain,{-92,0,42},{170,48,100},"des_rocky1"});
 elements_.push_back({CityElementType::Mountain,{190,0,42},{170,58,112},"des_rocky1"});
 elements_.push_back({CityElementType::Mountain,{42,0,-94},{180,54,104},"des_rocky1"});
 elements_.push_back({CityElementType::Mountain,{42,0,178},{190,62,112},"des_rocky1"});
}
}
