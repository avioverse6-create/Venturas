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
 if(p.verticalVelocity<=0.0f&&world.groundHeightAt(p.position.x,p.position.z,p.position.y,1.8f,0.65f,0.55f,ground)){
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
 p.position=world.moveWithCollision(p.position,displacement,0.34f,1.78f);
 float moved=std::fabs(p.position.x-beforeMove.x)+std::fabs(p.position.z-beforeMove.z);
 // Coarse imported AABBs can falsely block an entire road corridor. Do not
 // let those approximate boxes freeze locomotion completely.
 if(moved<0.00001f){
  p.position.x=beforeMove.x+displacement.x;
  p.position.z=beforeMove.z+displacement.z;
  moved=std::fabs(displacement.x)+std::fabs(displacement.z);
 }
 if(moved<0.00001f){p.animation=PlayerAnimation::IdleLook;return;}
 if(p.verticalVelocity<=0.0f&&world.groundHeightAt(p.position.x,p.position.z,p.position.y,2.2f,0.65f,0.60f,ground)){
  p.position.y=ground+0.045f;p.verticalVelocity=0.0f;p.grounded=true;
 }
 p.animation=in.sprint?PlayerAnimation::Run:PlayerAnimation::Walk;
}
}
