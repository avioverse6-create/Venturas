#include "VenturasCharacter.h"
#include "Camera/CameraComponent.h"
#include "GameFramework/SpringArmComponent.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "Components/CapsuleComponent.h"
#include "Components/StaticMeshComponent.h"
#include "UObject/ConstructorHelpers.h"
#include "Materials/MaterialInterface.h"
#include "Materials/Material.h"
#include "Materials/MaterialInstanceDynamic.h"

AVenturasCharacter::AVenturasCharacter()
{
    PrimaryActorTick.bCanEverTick = false;
    GetCapsuleComponent()->InitCapsuleSize(42.0f, 92.0f);
    bUseControllerRotationPitch = false;
    bUseControllerRotationYaw = false;
    bUseControllerRotationRoll = false;
    GetCharacterMovement()->bOrientRotationToMovement = true;
    GetCharacterMovement()->RotationRate = FRotator(0.0f, 540.0f, 0.0f);
    GetCharacterMovement()->MaxWalkSpeed = 360.0f;
    GetCharacterMovement()->BrakingDecelerationWalking = 1800.0f;

    // A complete, lightweight third-person character silhouette built from engine meshes.
    // Components are attached to the capsule so the model follows movement without extra assets.
    ConstructorHelpers::FObjectFinder<UStaticMesh> SphereMesh(TEXT("/Engine/BasicShapes/Sphere.Sphere"));
    ConstructorHelpers::FObjectFinder<UStaticMesh> CubeMesh(TEXT("/Engine/BasicShapes/Cube.Cube"));
    ConstructorHelpers::FObjectFinder<UStaticMesh> CylinderMesh(TEXT("/Engine/BasicShapes/Cylinder.Cylinder"));
    ConstructorHelpers::FObjectFinder<UMaterialInterface> BasicMaterial(TEXT("/Engine/BasicShapes/BasicShapeMaterial.BasicShapeMaterial"));
    UMaterialInterface* BaseMaterial = BasicMaterial.Succeeded() ? BasicMaterial.Object : UMaterial::GetDefaultMaterial(MD_Surface);

    auto MakePart = [this, BaseMaterial](const TCHAR* Name, UStaticMesh* Mesh,
                                         FVector Location, FVector Scale,
                                         FLinearColor Tint, FRotator Rotation = FRotator::ZeroRotator)
    {
        UStaticMeshComponent* Part = CreateDefaultSubobject<UStaticMeshComponent>(Name);
        Part->SetupAttachment(GetCapsuleComponent());
        if (Mesh) Part->SetStaticMesh(Mesh);
        Part->SetRelativeLocation(Location);
        Part->SetRelativeRotation(Rotation);
        Part->SetRelativeScale3D(Scale);
        Part->SetCollisionEnabled(ECollisionEnabled::NoCollision);
        Part->SetGenerateOverlapEvents(false);
        if (BaseMaterial)
        {
            if (UMaterialInstanceDynamic* DynamicMaterial = Part->CreateAndSetMaterialInstanceDynamic(0))
                DynamicMaterial->SetVectorParameterValue(TEXT("Color"), Tint);
        }
        return Part;
    };

    UStaticMesh* Sphere = SphereMesh.Succeeded() ? SphereMesh.Object : nullptr;
    UStaticMesh* Cube = CubeMesh.Succeeded() ? CubeMesh.Object : nullptr;
    UStaticMesh* Cylinder = CylinderMesh.Succeeded() ? CylinderMesh.Object : nullptr;

    BodyTorso = MakePart(TEXT("CharacterTorso"), Cube, FVector(0, 0, 8),
                         FVector(0.30f, 0.22f, 0.48f), FLinearColor(0.12f, 0.20f, 0.28f));
    BodyHead = MakePart(TEXT("CharacterHead"), Sphere, FVector(0, 0, 65),
                        FVector(0.34f, 0.30f, 0.36f), FLinearColor(0.70f, 0.48f, 0.34f));
    BodyHair = MakePart(TEXT("CharacterHair"), Sphere, FVector(-2, 0, 78),
                        FVector(0.35f, 0.31f, 0.20f), FLinearColor(0.055f, 0.035f, 0.025f));
    BodyNeck = MakePart(TEXT("CharacterNeck"), Cylinder, FVector(0, 0, 43),
                        FVector(0.10f, 0.10f, 0.12f), FLinearColor(0.62f, 0.40f, 0.29f));
    LeftArm = MakePart(TEXT("CharacterLeftArm"), Cylinder, FVector(0, -25, 12),
                       FVector(0.105f, 0.105f, 0.30f), FLinearColor(0.62f, 0.40f, 0.29f),
                       FRotator(0, 0, -12));
    RightArm = MakePart(TEXT("CharacterRightArm"), Cylinder, FVector(0, 25, 12),
                        FVector(0.105f, 0.105f, 0.30f), FLinearColor(0.62f, 0.40f, 0.29f),
                        FRotator(0, 0, 12));
    LeftLeg = MakePart(TEXT("CharacterLeftLeg"), Cylinder, FVector(0, -11, -48),
                       FVector(0.115f, 0.115f, 0.34f), FLinearColor(0.08f, 0.10f, 0.15f));
    RightLeg = MakePart(TEXT("CharacterRightLeg"), Cylinder, FVector(0, 11, -48),
                        FVector(0.115f, 0.115f, 0.34f), FLinearColor(0.08f, 0.10f, 0.15f));
    LeftShoe = MakePart(TEXT("CharacterLeftShoe"), Cube, FVector(13, -11, -82),
                        FVector(0.19f, 0.13f, 0.075f), FLinearColor(0.025f, 0.025f, 0.03f));
    RightShoe = MakePart(TEXT("CharacterRightShoe"), Cube, FVector(13, 11, -82),
                         FVector(0.19f, 0.13f, 0.075f), FLinearColor(0.025f, 0.025f, 0.03f));
    CameraBoom = CreateDefaultSubobject<USpringArmComponent>(TEXT("CameraBoom"));
    CameraBoom->SetupAttachment(RootComponent);
    CameraBoom->TargetArmLength = 420.0f;
    CameraBoom->bUsePawnControlRotation = true;
    CameraBoom->SetRelativeLocation(FVector(0, 0, 65));
    FollowCamera = CreateDefaultSubobject<UCameraComponent>(TEXT("FollowCamera"));
    FollowCamera->SetupAttachment(CameraBoom, USpringArmComponent::SocketName);
    FollowCamera->bUsePawnControlRotation = false;
}
void AVenturasCharacter::SetupPlayerInputComponent(UInputComponent* Input)
{
    Super::SetupPlayerInputComponent(Input);
    Input->BindAxis("MoveForward", this, &AVenturasCharacter::MoveForward);
    Input->BindAxis("MoveRight", this, &AVenturasCharacter::MoveRight);
    Input->BindAxis("Turn", this, &AVenturasCharacter::Turn);
    Input->BindAxis("LookUp", this, &AVenturasCharacter::LookUp);
}
void AVenturasCharacter::MoveForward(float Value)
{
    if (Controller && FMath::Abs(Value) > KINDA_SMALL_NUMBER) {
        const FRotator Yaw(0, Controller->GetControlRotation().Yaw, 0);
        AddMovementInput(FRotationMatrix(Yaw).GetUnitAxis(EAxis::X), Value);
    }
}
void AVenturasCharacter::MoveRight(float Value)
{
    if (Controller && FMath::Abs(Value) > KINDA_SMALL_NUMBER) {
        const FRotator Yaw(0, Controller->GetControlRotation().Yaw, 0);
        AddMovementInput(FRotationMatrix(Yaw).GetUnitAxis(EAxis::Y), Value);
    }
}
void AVenturasCharacter::Turn(float Value) { AddControllerYawInput(Value); }
void AVenturasCharacter::LookUp(float Value) { AddControllerPitchInput(Value); }
