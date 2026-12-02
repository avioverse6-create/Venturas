#pragma once
#include "CoreMinimal.h"
#include "GameFramework/PlayerController.h"
#include "VenturasPlayerController.generated.h"

UCLASS()
class VENTURAS_API AVenturasPlayerController : public APlayerController
{
    GENERATED_BODY()
public:
    AVenturasPlayerController();\n    bool IsMoveTouchActive() const { return MoveFinger != INDEX_NONE; }\n    FVector2D GetMoveTouchOrigin() const { return MoveOrigin; }\n    FVector2D GetMoveTouchPosition() const { return CurrentMovePosition; }
protected:
    virtual void SetupInputComponent() override;
    virtual void PlayerTick(float DeltaTime) override;
    void TouchPressed(ETouchIndex::Type Finger, FVector Location);
    void TouchMoved(ETouchIndex::Type Finger, FVector Location);
    void TouchReleased(ETouchIndex::Type Finger, FVector Location);
private:
    int32 MoveFinger = INDEX_NONE;
    int32 LookFinger = INDEX_NONE;
    FVector2D MoveOrigin = FVector2D::ZeroVector;
    FVector2D CurrentMovePosition = FVector2D::ZeroVector;
    FVector2D LastLookPosition = FVector2D::ZeroVector;
    float JoystickRadius = 92.0f;
    float LookSensitivity = 0.12f;
    void ApplyJoystick(const FVector2D& ScreenPosition);
};
