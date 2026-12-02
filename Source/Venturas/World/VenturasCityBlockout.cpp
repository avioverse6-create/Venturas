#include "VenturasCityBlockout.h"
#include "Components/SceneComponent.h"
#include "Components/HierarchicalInstancedStaticMeshComponent.h"
#include "UObject/ConstructorHelpers.h"

AVenturasCityBlockout::AVenturasCityBlockout()
{
    PrimaryActorTick.bCanEverTick = false;
    SceneRoot = CreateDefaultSubobject<USceneComponent>(TEXT("Root"));
    SetRootComponent(SceneRoot);

    auto MakeHISM = [this](const TCHAR* Name, const TCHAR* MeshPath) {
        auto* C = CreateDefaultSubobject<UHierarchicalInstancedStaticMeshComponent>(Name);
        C->SetupAttachment(SceneRoot);
        static ConstructorHelpers::FObjectFinder<UStaticMesh> Mesh(MeshPath);
        if (Mesh.Succeeded()) C->SetStaticMesh(Mesh.Object);
        C->SetMobility(EComponentMobility::Static);
        C->SetCollisionEnabled(ECollisionEnabled::QueryAndPhysics);
        C->SetCollisionObjectType(ECC_WorldStatic);
        C->SetCollisionResponseToAllChannels(ECR_Block);
        return C;
    };
    Roads = MakeHISM(TEXT("RoadInstances"), TEXT("/Engine/BasicShapes/Cube.Cube"));
    Sidewalks = MakeHISM(TEXT("SidewalkInstances"), TEXT("/Engine/BasicShapes/Cube.Cube"));
    Buildings = MakeHISM(TEXT("BuildingInstances"), TEXT("/Engine/BasicShapes/Cube.Cube"));
    TreeTrunks = MakeHISM(TEXT("TreeTrunkInstances"), TEXT("/Engine/BasicShapes/Cylinder.Cylinder"));
    TreeCrowns = MakeHISM(TEXT("TreeCrownInstances"), TEXT("/Engine/BasicShapes/Sphere.Sphere"));
    GrassPatches = MakeHISM(TEXT("GrassInstances"), TEXT("/Engine/BasicShapes/Cube.Cube"));
    Roads->SetCollisionEnabled(ECollisionEnabled::NoCollision);
    Sidewalks->SetCollisionEnabled(ECollisionEnabled::QueryAndPhysics);
    Buildings->SetCollisionEnabled(ECollisionEnabled::QueryAndPhysics);
    TreeTrunks->SetCollisionEnabled(ECollisionEnabled::QueryAndPhysics);
    TreeCrowns->SetCollisionEnabled(ECollisionEnabled::NoCollision);
    GrassPatches->SetCollisionEnabled(ECollisionEnabled::NoCollision);
}

void AVenturasCityBlockout::AddBox(UHierarchicalInstancedStaticMeshComponent* C,
                                   FVector Center, FVector Size, bool bCollision)
{
    if (!C) return;
    C->AddInstance(FTransform(FRotator::ZeroRotator, Center, Size / 100.0f));
    C->SetCollisionEnabled(bCollision ? ECollisionEnabled::QueryAndPhysics : ECollisionEnabled::NoCollision);
}

void AVenturasCityBlockout::OnConstruction(const FTransform& Transform)
{
    Super::OnConstruction(Transform);
    Roads->ClearInstances(); Sidewalks->ClearInstances(); Buildings->ClearInstances();
    TreeTrunks->ClearInstances(); TreeCrowns->ClearInstances(); GrassPatches->ClearInstances();

    constexpr float Block = 2800.0f;
    constexpr int NX = 4, NZ = 3;
    const float DistrictWidth = NX * Block;
    const float DistrictDepth = NZ * Block;

    for (int X = 0; X <= NX; ++X) {
        const float PX = X * Block;
        AddBox(Roads, FVector(PX, 0, DistrictDepth * .5f), FVector(820, 18, DistrictDepth + 900), false);
        AddBox(Sidewalks, FVector(PX - 520, 12, DistrictDepth * .5f), FVector(220, 24, DistrictDepth + 900), true);
        AddBox(Sidewalks, FVector(PX + 520, 12, DistrictDepth * .5f), FVector(220, 24, DistrictDepth + 900), true);
    }
    for (int Z = 0; Z <= NZ; ++Z) {
        const float PZ = Z * Block;
        AddBox(Roads, FVector(DistrictWidth * .5f, 0, PZ), FVector(DistrictWidth + 900, 18, 820), false);
        AddBox(Sidewalks, FVector(DistrictWidth * .5f, 12, PZ - 520), FVector(DistrictWidth + 900, 24, 220), true);
        AddBox(Sidewalks, FVector(DistrictWidth * .5f, 12, PZ + 520), FVector(DistrictWidth + 900, 24, 220), true);
    }

    for (int X = 0; X < NX; ++X) for (int Z = 0; Z < NZ; ++Z) {
        const FVector C(X * Block + Block * .5f, 0, Z * Block + Block * .5f);
        AddBox(Buildings, C + FVector(0, 520, 0), FVector(1500, 1040, 1750), true);
        AddBox(GrassPatches, C + FVector(1000, 8, 0), FVector(700, 16, 1100), false);
        AddBox(TreeTrunks, C + FVector(1000, 180, 400), FVector(110, 360, 110), true);
        AddBox(TreeCrowns, C + FVector(1000, 560, 400), FVector(520, 600, 520), false);
    }
}
