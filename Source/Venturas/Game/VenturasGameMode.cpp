#include "VenturasGameMode.h"
#include "Player/VenturasCharacter.h"\n#include "Player/VenturasPlayerController.h"
#include "World/VenturasCityBlockout.h"
#include "UI/VenturasHUD.h"
#include "Engine/World.h"
#include "GameFramework/PlayerController.h"
#include "Engine/DirectionalLight.h"
#include "Engine/SkyLight.h"
#include "Engine/ExponentialHeightFog.h"
#include "Components/DirectionalLightComponent.h"
#include "Components/SkyLightComponent.h"
#include "Components/ExponentialHeightFogComponent.h"

AVenturasGameMode::AVenturasGameMode()
{
    DefaultPawnClass = AVenturasCharacter::StaticClass();\n    PlayerControllerClass = AVenturasPlayerController::StaticClass();
    HUDClass = AVenturasHUD::StaticClass();
}
void AVenturasGameMode::StartPlay()
{
    Super::StartPlay();
    UWorld* World = GetWorld();
    if (!World) return;

    World->SpawnActor<AVenturasCityBlockout>(AVenturasCityBlockout::StaticClass(),
        FVector::ZeroVector, FRotator::ZeroRotator);

    // Explicit fallback spawn so the prototype does not depend on a hand-placed PlayerStart.
    if (APlayerController* PC = World->GetFirstPlayerController()) {
        if (!PC->GetPawn()) {
            AVenturasCharacter* Pawn = World->SpawnActor<AVenturasCharacter>(
                AVenturasCharacter::StaticClass(), FVector(0, 1000, 150), FRotator(0, 90, 0));
            if (Pawn) PC->Possess(Pawn);
        }
    }

    ADirectionalLight* Sun = World->SpawnActor<ADirectionalLight>(
        ADirectionalLight::StaticClass(), FVector(0, 0, 900), FRotator(-12, -35, 0));
    if (Sun) {
        Sun->GetLightComponent()->SetIntensity(3.0f);
        Sun->GetLightComponent()->SetLightColor(FLinearColor(1.0f, 0.68f, 0.46f));
    }
    ASkyLight* Sky = World->SpawnActor<ASkyLight>(ASkyLight::StaticClass());
    if (Sky) {
        Sky->GetLightComponent()->SetIntensity(0.35f);
        Sky->GetLightComponent()->bRealTimeCapture = true;
    }
    AExponentialHeightFog* Fog = World->SpawnActor<AExponentialHeightFog>(
        AExponentialHeightFog::StaticClass());
    if (Fog) {
        Fog->GetComponent()->FogDensity = 0.008f;
        Fog->GetComponent()->FogInscatteringColor = FLinearColor(0.08f, 0.10f, 0.16f);
    }
}
