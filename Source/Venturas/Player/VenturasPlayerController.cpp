#include "VenturasPlayerController.h"
#include "GameFramework/Character.h"
#include "GameFramework/Pawn.h"
#include "GameFramework/PlayerInput.h"
#include "Engine/Engine.h"
#include "Engine/GameViewportClient.h"

AVenturasPlayerController::AVenturasPlayerController()
{
    bShowMouseCursor = false;
    bEnableTouchEvents = true;
    bEnableClickEvents = false;
    bEnableMouseOverEvents = false;
}

void AVenturasPlayerController::PlayerTick(float DeltaTime)\n{\n    Super::PlayerTick(DeltaTime);\n    if (MoveFinger != INDEX_NONE) ApplyJoystick(CurrentMovePosition);\n}\n\nvoid AVenturasPlayerController::SetupInputComponent()
{
    Super::SetupInputComponent();
    if (!InputComponent) return;
    InputComponent->BindTouch(IE_Pressed, this, &AVenturasPlayerController::TouchPressed);
    InputComponent->BindTouch(IE_Repeat, this, &AVenturasPlayerController::TouchMoved);
    InputComponent->BindTouch(IE_Released, this, &AVenturasPlayerController::TouchReleased);
}

void AVenturasPlayerController::TouchPressed(ETouchIndex::Type Finger, FVector Location)
{
    int32 Width = 0, Height = 0;
    GetViewportSize(Width, Height);
    if (Width <= 0 || Height <= 0) return;
    const int32 FingerId = static_cast<int32>(Finger);
    const FVector2D Position(Location.X, Location.Y);
    if (Position.X < Width * 0.5f && MoveFinger == INDEX_NONE) {
        MoveFinger = FingerId;
        MoveOrigin = Position;
        ApplyJoystick(Position);
    } else if (Position.X >= Width * 0.5f && LookFinger == INDEX_NONE) {
        LookFinger = FingerId;
        LastLookPosition = Position;
    }
}

void AVenturasPlayerController::TouchMoved(ETouchIndex::Type Finger, FVector Location)
{
    const int32 FingerId = static_cast<int32>(Finger);
    const FVector2D Position(Location.X, Location.Y);
    if (FingerId == MoveFinger) {
        ApplyJoystick(Position);
    } else if (FingerId == LookFinger) {
        const FVector2D Delta = Position - LastLookPosition;
        AddYawInput(Delta.X * LookSensitivity);
        AddPitchInput(-Delta.Y * LookSensitivity);
        LastLookPosition = Position;
    }
}

void AVenturasPlayerController::TouchReleased(ETouchIndex::Type Finger, FVector Location)
{
    const int32 FingerId = static_cast<int32>(Finger);
    if (FingerId == MoveFinger) { MoveFinger = INDEX_NONE; CurrentMovePosition = MoveOrigin; }
    if (FingerId == LookFinger) LookFinger = INDEX_NONE;
}

void AVenturasPlayerController::ApplyJoystick(const FVector2D& ScreenPosition)
{
    APawn* ControlledPawn = GetPawn();
    if (!ControlledPawn) return;
    FVector2D Stick = (ScreenPosition - MoveOrigin) / JoystickRadius;
    Stick.X = FMath::Clamp(Stick.X, -1.0f, 1.0f);
    Stick.Y = FMath::Clamp(Stick.Y, -1.0f, 1.0f);
    if (Stick.SizeSquared() < 0.025f) return;
    const FRotator YawRotation(0.0f, GetControlRotation().Yaw, 0.0f);
    const FVector Forward = FRotationMatrix(YawRotation).GetUnitAxis(EAxis::X);
    const FVector Right = FRotationMatrix(YawRotation).GetUnitAxis(EAxis::Y);
    ControlledPawn->AddMovementInput(Forward, -Stick.Y);
    ControlledPawn->AddMovementInput(Right, Stick.X);
}
