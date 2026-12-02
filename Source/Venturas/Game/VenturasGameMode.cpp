#include "VenturasGameMode.h"
#include "Player/VenturasCharacter.h"
#include "World/VenturasCityBlockout.h"
#include "Engine/World.h"
#include "Engine/DirectionalLight.h"
#include "Engine/SkyLight.h"
#include "Components/DirectionalLightComponent.h"
#include "Components/SkyLightComponent.h"

AVenturasGameMode::AVenturasGameMode()
{
    DefaultPawnClass = AVenturasCharacter::StaticClass();
}
void AVenturasGameMode::StartPlay()
{
    Super::StartPlay();
    if (!GetWorld()) return;
    GetWorld()->SpawnActor<AVenturasCityBlockout>(AVenturasCityBlockout::StaticClass(), FVector::ZeroVector, FRotator::ZeroRotator);
}
