#include "VenturasGameMode.h"
#include "Player/VenturasCharacter.h"
#include "Player/VenturasPlayerController.h"
#include "World/VenturasCityBlockout.h"
#include "UI/VenturasHUD.h"
#include "Engine/World.h"
#include "GameFramework/PlayerController.h"

AVenturasGameMode::AVenturasGameMode()
{
    DefaultPawnClass = AVenturasCharacter::StaticClass();
    PlayerControllerClass = AVenturasPlayerController::StaticClass();
    HUDClass = AVenturasHUD::StaticClass();
}

void AVenturasGameMode::StartPlay()
{
    Super::StartPlay();
    UWorld* World = GetWorld();
    if (!World) return;

    // The city blockout owns the sunset directional light, sky fill and warm haze.
    World->SpawnActor<AVenturasCityBlockout>(
        AVenturasCityBlockout::StaticClass(), FVector::ZeroVector, FRotator::ZeroRotator);

    // Explicit fallback spawn so the prototype does not depend on a hand-placed PlayerStart.
    if (APlayerController* PC = World->GetFirstPlayerController()) {
        if (!PC->GetPawn()) {
            AVenturasCharacter* Pawn = World->SpawnActor<AVenturasCharacter>(
                AVenturasCharacter::StaticClass(), FVector(0, 1000, 150), FRotator(0, 90, 0));
            if (Pawn) PC->Possess(Pawn);
        }
    }
}
