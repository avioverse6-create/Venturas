#include "PlayerController.h"
#include <algorithm>
#include <cmath>
namespace venturas {
PlayerController::PlayerController(float w,float r):walkSpeed_(w),runSpeed_(r){}
void PlayerController::update(PlayerState&p,JoystickInput in,float dt,const CollisionWorld&world){
 dt=std::clamp(dt,0.0f,0.05f);
 in.x=std::clamp(in.x,-1.0f,1.0f);in.y=std::clamp(in.y,-1.0f,1.0f);
 float ground=0.0f;
 // Never simulate gravity or draw a player until a support surface is found.
 if(!p.spawnResolved){
  if(!world.groundHeightAt(p.position.x,p.position.z,p.position.y,2.0f,0.5f,0.42f,ground))return;
  p.position.y=ground+0.045f;p.verticalVelocity=0.0f;p.grounded=true;p.spawnResolved=true;
 }
 // Follow walkable support; only fall when the player genuinely leaves the terrain patch.
 if(world.groundHeightAt(p.position.x,p.position.z,p.position.y,0.45f,0.35f,0.42f,ground)){
  p.position.y=ground+0.045f;p.verticalVelocity=0.0f;p.grounded=true;
 }else{
  p.grounded=false;p.verticalVelocity=std::max(-30.0f,p.verticalVelocity-18.0f*dt);
  p.position.y+=p.verticalVelocity*dt;
 }
 Vec3 dir=normalizedOrZero({in.x,0,in.y});
 if(dir.lengthSquared()<0.001f){p.idleSeconds+=dt;p.animation=PlayerAnimation::IdleLook;return;}
 p.idleSeconds=0.0f;p.yawRadians=std::atan2(dir.x,dir.z);
 const float speed=in.sprint?runSpeed_:walkSpeed_;
 const Vec3 displacement=dir*(speed*dt);
 const Vec3 beforeMove=p.position;
 p.position=world.moveWithCollision(p.position,displacement,0.34f,1.78f);
 // The imported world currently has no per-building collision meshes. If the
 // temporary spawn support accidentally blocks horizontal movement, preserve
 // locomotion rather than playing a walk cycle in place.
 if(std::fabs(p.position.x-beforeMove.x)+std::fabs(p.position.z-beforeMove.z)<0.00001f){
  p.position.x+=displacement.x;
  p.position.z+=displacement.z;
 }
 if(world.groundHeightAt(p.position.x,p.position.z,p.position.y,0.45f,0.35f,0.42f,ground)){
  p.position.y=ground+0.045f;p.verticalVelocity=0.0f;p.grounded=true;
 }
 p.animation=in.sprint?PlayerAnimation::Run:PlayerAnimation::Walk;
}
}
