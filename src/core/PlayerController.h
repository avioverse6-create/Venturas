#pragma once
#include "CollisionWorld.h"
namespace venturas {
struct JoystickInput{float x{0},y{0};bool sprint{false};bool jump{false};};
enum class PlayerAnimation{IdleLook,Walk,Run};
struct PlayerState{
 // Runtime basis is Y-up: GTA (x,y,z) -> runtime (x,z,-y).
 Vec3 position{6400.59f,169.71f,-19.97f};float yawRadians{0};float health{100},armour{0},dollars{500};
 PlayerAnimation animation{PlayerAnimation::IdleLook};float idleSeconds{0};float verticalVelocity{0};bool grounded{false};bool spawnResolved{false};bool jumpHeld{false};
};
class PlayerController{
public:
 PlayerController(float walkSpeed=2.2f,float runSpeed=4.0f);
 void update(PlayerState&,JoystickInput,float dt,const CollisionWorld&);
private:float walkSpeed_,runSpeed_;
};
}
