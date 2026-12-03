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
    UPROPERTY(VisibleAnywhere, Category="Visual")
    class UStaticMeshComponent* BodyTorso;
    UPROPERTY(VisibleAnywhere, Category="Visual")
    class UStaticMeshComponent* BodyHead;
    UPROPERTY(VisibleAnywhere, Category="Visual")
    class UStaticMeshComponent* BodyHair;
    UPROPERTY(VisibleAnywhere, Category="Visual")
    class UStaticMeshComponent* BodyNeck;
    UPROPERTY(VisibleAnywhere, Category="Visual")
    class UStaticMeshComponent* LeftArm;
    UPROPERTY(VisibleAnywhere, Category="Visual")
    class UStaticMeshComponent* RightArm;
    UPROPERTY(VisibleAnywhere, Category="Visual")
    class UStaticMeshComponent* LeftLeg;
    UPROPERTY(VisibleAnywhere, Category="Visual")
    class UStaticMeshComponent* RightLeg;
    UPROPERTY(VisibleAnywhere, Category="Visual")
    class UStaticMeshComponent* LeftShoe;
    UPROPERTY(VisibleAnywhere, Category="Visual")
    class UStaticMeshComponent* RightShoe;
    UPROPERTY(VisibleAnywhere, Category="Camera")
    class USpringArmComponent* CameraBoom;
    UPROPERTY(VisibleAnywhere, Category="Camera")
    class UCameraComponent* FollowCamera;
};
