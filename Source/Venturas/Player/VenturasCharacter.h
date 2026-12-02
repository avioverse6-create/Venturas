#pragma once
#include "CoreMinimal.h"
#include "GameFramework/Character.h"
#include "VenturasCharacter.generated.h"

UCLASS()
class VENTURAS_API AVenturasCharacter : public ACharacter
{
    GENERATED_BODY()
public:
    AVenturasCharacter();

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Player Stats")
    float Health = 100.0f;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Player Stats")
    float Armour = 62.0f;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Player Stats")
    int64 Cash = 500;

protected:
    virtual void SetupPlayerInputComponent(UInputComponent* PlayerInputComponent) override;
    void MoveForward(float Value);
    void MoveRight(float Value);
    void Turn(float Value);
    void LookUp(float Value);
private:
    UPROPERTY(VisibleAnywhere, Category="Camera")
    class USpringArmComponent* CameraBoom;
    UPROPERTY(VisibleAnywhere, Category="Camera")
    class UCameraComponent* FollowCamera;
};
