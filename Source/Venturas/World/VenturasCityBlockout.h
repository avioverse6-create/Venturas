#pragma once
#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "VenturasCityBlockout.generated.h"

UCLASS()
class VENTURAS_API AVenturasCityBlockout : public AActor
{
    GENERATED_BODY()
public:
    AVenturasCityBlockout();
    virtual void OnConstruction(const FTransform& Transform) override;
private:
    UPROPERTY()
    class USceneComponent* SceneRoot;
    UPROPERTY()
    class UHierarchicalInstancedStaticMeshComponent* Roads;
    UPROPERTY()
    class UHierarchicalInstancedStaticMeshComponent* Sidewalks;
    UPROPERTY()
    class UHierarchicalInstancedStaticMeshComponent* Buildings;
    UPROPERTY()
    class UHierarchicalInstancedStaticMeshComponent* BuildingStone;
    UPROPERTY()
    class UHierarchicalInstancedStaticMeshComponent* BuildingStucco;
    UPROPERTY()
    class UHierarchicalInstancedStaticMeshComponent* BuildingRoofs;
    UPROPERTY()
    class UHierarchicalInstancedStaticMeshComponent* BuildingWindows;
    UPROPERTY()
    class UHierarchicalInstancedStaticMeshComponent* TreeTrunks;
    UPROPERTY()
    class UHierarchicalInstancedStaticMeshComponent* TreeCrowns;
    UPROPERTY()
    class UHierarchicalInstancedStaticMeshComponent* GrassPatches;
    UPROPERTY()
    class UHierarchicalInstancedStaticMeshComponent* GroundBlend;
    UPROPERTY()
    class UHierarchicalInstancedStaticMeshComponent* GroundGrassAlt;
    UPROPERTY()
    class UHierarchicalInstancedStaticMeshComponent* PalmTrunks;
    UPROPERTY()
    class UHierarchicalInstancedStaticMeshComponent* Curbs;
    UPROPERTY()
    class UHierarchicalInstancedStaticMeshComponent* Planters;
    UPROPERTY()
    class UHierarchicalInstancedStaticMeshComponent* StreetBenches;
    UPROPERTY()
    class UDirectionalLightComponent* EveningSun;
    UPROPERTY()
    class USkyLightComponent* EveningSky;
    UPROPERTY()
    class UExponentialHeightFogComponent* EveningFog;

    void AddBox(class UHierarchicalInstancedStaticMeshComponent* Component,
                FVector Center, FVector Size, bool bCollision,
                FRotator Rotation = FRotator::ZeroRotator);
    void AddBuilding(FVector Center, FVector Size, int32 FacadeStyle);
};
