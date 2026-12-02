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

    // Unreal uses X/Y for the ground plane and Z for height.
    constexpr float Block = 2800.0f;
    constexpr int NX = 4, NY = 3;
    const float DistrictWidth = NX * Block;
    const float DistrictDepth = NY * Block;

    for (int X = 0; X <= NX; ++X) {
        const float PX = X * Block;
        AddBox(Roads, FVector(PX, DistrictDepth * .5f, -9), FVector(820, DistrictDepth + 900, 18), false);
        AddBox(Sidewalks, FVector(PX - 520, DistrictDepth * .5f, 12), FVector(220, DistrictDepth + 900, 24), true);
        AddBox(Sidewalks, FVector(PX + 520, DistrictDepth * .5f, 12), FVector(220, DistrictDepth + 900, 24), true);
    }
    for (int Y = 0; Y <= NY; ++Y) {
        const float PY = Y * Block;
        AddBox(Roads, FVector(DistrictWidth * .5f, PY, -9), FVector(DistrictWidth + 900, 820, 18), false);
        AddBox(Sidewalks, FVector(DistrictWidth * .5f, PY - 520, 12), FVector(DistrictWidth + 900, 220, 24), true);
        AddBox(Sidewalks, FVector(DistrictWidth * .5f, PY + 520, 12), FVector(DistrictWidth + 900, 220, 24), true);
    }

    for (int X = 0; X < NX; ++X) for (int Y = 0; Y < NY; ++Y) {
        const FVector C(X * Block + Block * .5f, Y * Block + Block * .5f, 0);
        AddBox(Buildings, C + FVector(0, 0, 520), FVector(1500, 1750, 1040), true);
        AddBox(GrassPatches, C + FVector(1000, 0, 8), FVector(700, 1100, 16), false);
        AddBox(TreeTrunks, C + FVector(1000, 400, 180), FVector(110, 110, 360), true);
        AddBox(TreeCrowns, C + FVector(1000, 400, 560), FVector(520, 520, 600), false);
    }
}
