#include "VenturasCityBlockout.h"
#include "Components/SceneComponent.h"
#include "Components/HierarchicalInstancedStaticMeshComponent.h"
#include "UObject/ConstructorHelpers.h"
#include "Materials/MaterialInterface.h"

AVenturasCityBlockout::AVenturasCityBlockout()
{
    PrimaryActorTick.bCanEverTick = false;
    SceneRoot = CreateDefaultSubobject<USceneComponent>(TEXT("Root"));
    SetRootComponent(SceneRoot);

    auto MakeHISM = [this](const TCHAR* Name, const TCHAR* MeshPath) {
        auto* C = CreateDefaultSubobject<UHierarchicalInstancedStaticMeshComponent>(Name);
        C->SetupAttachment(SceneRoot);
        ConstructorHelpers::FObjectFinder<UStaticMesh> Mesh(MeshPath);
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

    // Final materials are generated only from verified GamerX PNGs. Missing assets
    // are intentionally left unassigned; no engine or third-party texture fallback.
    auto ApplyGamerX = [](UHierarchicalInstancedStaticMeshComponent* Component,
                          const TCHAR* MaterialPath) {
        if (!Component) return;
        UMaterialInterface* Material = LoadObject<UMaterialInterface>(nullptr, MaterialPath);
        if (Material) Component->SetMaterial(0, Material);
    };
    ApplyGamerX(Buildings, TEXT("/Game/Venturas/Materials/GamerX/M_GX_brickred.M_GX_brickred"));
    ApplyGamerX(Sidewalks, TEXT("/Game/Venturas/Materials/GamerX/M_GX_concretenewb256.M_GX_concretenewb256"));
    ApplyGamerX(GrassPatches, TEXT("/Game/Venturas/Materials/GamerX/M_GX_des_dirtgrassmixbmp.M_GX_des_dirtgrassmixbmp"));
    ApplyGamerX(TreeTrunks, TEXT("/Game/Venturas/Materials/GamerX/M_GX_kbtree3_test.M_GX_kbtree3_test"));
    ApplyGamerX(TreeCrowns, TEXT("/Game/Venturas/Materials/GamerX/M_GX_vegaspalm01_128.M_GX_vegaspalm01_128"));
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
        const int Pattern = (X * 7 + Y * 11) % 4;

        // A small plaza/yard occupies the center of every block. Building footprints
        // vary per block so the district does not read as a repeated grid of cubes.
        AddBox(GrassPatches, C + FVector(0, 0, 7), FVector(920, 1120, 14), false);
        if (Pattern == 0) {
            AddBox(Buildings, C + FVector(-620, -280, 390), FVector(900, 1180, 780), true);
            AddBox(Buildings, C + FVector(520, 360, 610), FVector(760, 920, 1220), true);
            AddBox(Buildings, C + FVector(40, 850, 260), FVector(1120, 420, 520), true);
        } else if (Pattern == 1) {
            AddBox(Buildings, C + FVector(-300, 120, 720), FVector(1780, 1480, 1440), true);
            AddBox(Buildings, C + FVector(780, -760, 260), FVector(520, 520, 520), true);
        } else if (Pattern == 2) {
            AddBox(Buildings, C + FVector(-650, 420, 330), FVector(820, 980, 660), true);
            AddBox(Buildings, C + FVector(520, -360, 470), FVector(920, 760, 940), true);
        } else {
            AddBox(Buildings, C + FVector(0, -180, 520), FVector(1380, 1560, 1040), true);
        }

        // Two trees and a narrow planted strip give each block a readable edge.
        AddBox(GrassPatches, C + FVector(-1050, 0, 6), FVector(180, 1780, 12), false);
        for (int Tree = 0; Tree < 2; ++Tree) {
            const float TX = Tree == 0 ? 1050.0f : -1050.0f;
            const float TY = Tree == 0 ? -780.0f : 780.0f;
            AddBox(TreeTrunks, C + FVector(TX, TY, 175), FVector(95, 95, 350), true);
            AddBox(TreeCrowns, C + FVector(TX, TY, 545), FVector(430, 430, 520), false);
        }
    }
}
