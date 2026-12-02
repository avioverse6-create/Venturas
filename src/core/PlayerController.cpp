#include "PlayerController.h"
#include <algorithm>
#include <cmath>
namespace venturas {
PlayerController::PlayerController(float w,float r):walkSpeed_(w),runSpeed_(r){}
void PlayerController::update(PlayerState&p,JoystickInput in,float dt,const CollisionWorld&world){
 dt=std::clamp(dt,0.0f,0.05f);in.x=std::clamp(in.x,-1.0f,1.0f);in.y=std::clamp(in.y,-1.0f,1.0f);
 Vec3 dir=normalizedOrZero({in.x,0,in.y});
 if(dir.lengthSquared()<0.001f){p.idleSeconds+=dt;p.animation=PlayerAnimation::IdleLook;return;}
 p.idleSeconds=0;p.yawRadians=std::atan2(dir.x,dir.z);
 p.position=world.moveWithCollision(p.position,dir*((in.sprint?runSpeed_:walkSpeed_)*dt),0.35f);
 p.animation=in.sprint?PlayerAnimation::Run:PlayerAnimation::Walk;
}
}
