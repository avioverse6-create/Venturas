#include "PlayerController.h"
#include <algorithm>
#include <cmath>
namespace venturas {
PlayerController::PlayerController(float w,float r):walkSpeed_(w),runSpeed_(r){}
void PlayerController::update(PlayerState&p,JoystickInput in,float dt,const CollisionWorld&world){
 dt=std::clamp(dt,0.0f,0.05f);
 in.x=std::clamp(in.x,-1.0f,1.0f);in.y=std::clamp(in.y,-1.0f,1.0f);
 float ground=0.0f;
 // Resolve spawn against imported world collision in runtime Y-up coordinates.
 if(!p.spawnResolved){
  Vec3 spawnGround{};
  if(!world.nearestGroundPoint(p.position,250.0f,spawnGround))return;
  p.position.x=spawnGround.x;p.position.z=spawnGround.z;p.position.y=spawnGround.y+0.045f;
  p.verticalVelocity=0.0f;p.grounded=true;p.spawnResolved=true;
 }
 // Snap to nearby walkable support; otherwise apply gravity instead of keeping a false airborne walk state.
 if(p.verticalVelocity<=0.0f&&world.groundHeightAt(p.position.x,p.position.z,p.position.y,30.0f,0.65f,0.55f,ground)){
  p.position.y=ground+0.045f;p.verticalVelocity=0.0f;p.grounded=true;
 }else{
  p.grounded=false;p.verticalVelocity=std::max(-30.0f,p.verticalVelocity-18.0f*dt);
  p.position.y+=p.verticalVelocity*dt;
 }
 const bool jumpPressed=in.jump&&!p.jumpHeld;
 p.jumpHeld=in.jump;
 if(jumpPressed&&p.grounded){p.verticalVelocity=6.2f;p.grounded=false;}
 Vec3 dir=normalizedOrZero({in.x,0,in.y});
 if(dir.lengthSquared()<0.001f){p.idleSeconds+=dt;p.animation=PlayerAnimation::IdleLook;return;}
 p.idleSeconds=0.0f;p.yawRadians=std::atan2(dir.x,dir.z);
 const float speed=in.sprint?runSpeed_:walkSpeed_;
 const Vec3 displacement=dir*(speed*dt);
 const Vec3 beforeMove=p.position;
 Vec3 candidate=world.moveWithCollision(beforeMove,displacement,0.34f,1.78f);
 const float moved=std::fabs(candidate.x-beforeMove.x)+std::fabs(candidate.z-beforeMove.z);
 if(moved<0.00001f){p.animation=PlayerAnimation::IdleLook;return;}

 // Do not bypass collision when an approximate obstacle blocks movement.
 // While grounded, also require a real imported support surface beneath the
 // candidate foot position. This prevents walking off a bridge/road edge and
 // then continuing with a false airborne locomotion state.
 if(p.grounded&&p.verticalVelocity<=0.0f){
  float candidateGround=0.0f;
  if(!world.groundHeightAt(candidate.x,candidate.z,beforeMove.y,0.65f,0.65f,0.34f,candidateGround)){
   p.animation=PlayerAnimation::IdleLook;
   return;
  }
  candidate.y=candidateGround+0.045f;
  candidateGround=0.0f;
  p.position=candidate;
  p.verticalVelocity=0.0f;
  p.grounded=true;
 }else{
  p.position=candidate;
 }
 p.animation=in.sprint?PlayerAnimation::Run:PlayerAnimation::Walk;
}
}
