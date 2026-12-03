#include "PlayerController.h"
#include <algorithm>
#include <cmath>
namespace venturas {
PlayerController::PlayerController(float w,float r):walkSpeed_(w),runSpeed_(r){}
void PlayerController::update(PlayerState&p,JoystickInput in,float dt,const CollisionWorld&world){
 dt=std::clamp(dt,0.0f,0.05f);
 in.x=std::clamp(in.x,-1.0f,1.0f);in.y=std::clamp(in.y,-1.0f,1.0f);
 // Resolve the initial spawn against the imported world's approximate collision tops.
 float ground=0.0f;
 if(!p.spawnResolved&&world.groundHeightAt(p.position.x,p.position.z,p.position.y,1000.0f,8.0f,1.0f,ground)){
  p.position.y=ground+0.035f;p.verticalVelocity=0.0f;p.grounded=true;p.spawnResolved=true;
 }
 // Keep the capsule attached to nearby walkable surfaces; gravity takes over at ledges.
 if(p.spawnResolved&&world.groundHeightAt(p.position.x,p.position.z,p.position.y,0.85f,0.45f,0.42f,ground)){
  p.position.y=ground+0.035f;p.verticalVelocity=0.0f;p.grounded=true;
 }else{
  p.grounded=false;p.verticalVelocity=std::max(-45.0f,p.verticalVelocity-18.0f*dt);
  p.position.y+=p.verticalVelocity*dt;
 }
 Vec3 dir=normalizedOrZero({in.x,0,in.y});
 if(dir.lengthSquared()<0.001f){p.idleSeconds+=dt;p.animation=PlayerAnimation::IdleLook;return;}
 p.idleSeconds=0.0f;p.yawRadians=std::atan2(dir.x,dir.z);
 const float speed=in.sprint?runSpeed_:walkSpeed_;
 const Vec3 next=world.moveWithCollision(p.position,dir*(speed*dt),0.35f,1.75f);
 p.position=next;
 if(world.groundHeightAt(p.position.x,p.position.z,p.position.y,0.85f,0.45f,0.42f,ground)){
  p.position.y=ground+0.035f;p.verticalVelocity=0.0f;p.grounded=true;
 }
 p.animation=in.sprint?PlayerAnimation::Run:PlayerAnimation::Walk;
}
}
