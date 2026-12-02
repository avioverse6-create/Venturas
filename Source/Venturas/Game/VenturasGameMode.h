#pragma once
#include "CoreMinimal.h"
#include "GameFramework/GameModeBase.h"
#include "VenturasGameMode.generated.h"
UCLASS()
class VENTURAS_API AVenturasGameMode : public AGameModeBase
{
    GENERATED_BODY()
public:
    AVenturasGameMode();
    virtual void StartPlay() override;
};
