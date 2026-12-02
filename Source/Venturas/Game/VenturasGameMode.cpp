#include "VenturasGameMode.h"
#include "Player/VenturasCharacter.h"
#include "World/VenturasCityBlockout.h"
#include "UI/VenturasHUD.h"
#include "Engine/World.h"
#include "Engine/PlayerStart.h"
#include "Engine/DirectionalLight.h"
#include "Engine/SkyLight.h"
#include "Engine/ExponentialHeightFog.h"
#include "Components/DirectionalLightComponent.h"
#include "Components/SkyLightComponent.h"
#include "Components/ExponentialHeightFogComponent.h"

AVenturasGameMode::AVenturasGameMode()
{
    DefaultPawnClass = AVenturasCharacter::StaticClass();
    HUDClass = AVenturasHUD::StaticClass();
}
void AVenturasGameMode::StartPlay()
{
    Super::StartPlay();
    UWorld* World = GetWorld();
    if (!World) return;

    World->SpawnActor<AVenturasCityBlockout>(AVenturasCityBlockout::StaticClass(),
        FVector::ZeroVector, FRotator::ZeroRotator);

    // Spawn point on a clear block near the first intersection.
    World->SpawnActor<APlayerStart>(APlayerStart::StaticClass(),
        FVector(1150, 1150, 130), FRotator(0, 135, 0));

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
        Fog->GetComponent()->FogInscatteringColor = FColor(48, 57, 78);
    }
}
