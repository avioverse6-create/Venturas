#pragma once
#include "CoreMinimal.h"
#include "GameFramework/HUD.h"
#include "VenturasHUD.generated.h"

UCLASS()
class VENTURAS_API AVenturasHUD : public AHUD
{
    GENERATED_BODY()
public:
    virtual void DrawHUD() override;
};
