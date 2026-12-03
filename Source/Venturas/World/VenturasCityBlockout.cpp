#include "VenturasCityBlockout.h"
#include "Components/SceneComponent.h"
#include "Components/HierarchicalInstancedStaticMeshComponent.h"
#include "Components/DirectionalLightComponent.h"
#include "Components/SkyLightComponent.h"
#include "Components/ExponentialHeightFogComponent.h"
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
    Buildings = MakeHISM(TEXT("BrickBuildingInstances"), TEXT("/Engine/BasicShapes/Cube.Cube"));
    BuildingStone = MakeHISM(TEXT("StoneBuildingInstances"), TEXT("/Engine/BasicShapes/Cube.Cube"));
    BuildingStucco = MakeHISM(TEXT("StuccoBuildingInstances"), TEXT("/Engine/BasicShapes/Cube.Cube"));
    BuildingRoofs = MakeHISM(TEXT("HouseRoofInstances"), TEXT("/Engine/BasicShapes/Cube.Cube"));
    BuildingWindows = MakeHISM(TEXT("HouseWindowInstances"), TEXT("/Engine/BasicShapes/Cube.Cube"));
    TreeTrunks = MakeHISM(TEXT("TreeTrunkInstances"), TEXT("/Engine/BasicShapes/Cylinder.Cylinder"));
    TreeCrowns = MakeHISM(TEXT("TreeCrownInstances"), TEXT("/Engine/BasicShapes/Sphere.Sphere"));
    GrassPatches = MakeHISM(TEXT("GrassInstances"), TEXT("/Engine/BasicShapes/Cube.Cube"));
    GroundBlend = MakeHISM(TEXT("BlendedSoilInstances"), TEXT("/Engine/BasicShapes/Cube.Cube"));
    GroundGrassAlt = MakeHISM(TEXT("AlternateGrassInstances"), TEXT("/Engine/BasicShapes/Cube.Cube"));
    PalmTrunks = MakeHISM(TEXT("PalmTrunkInstances"), TEXT("/Engine/BasicShapes/Cylinder.Cylinder"));
    Curbs = MakeHISM(TEXT("CurbInstances"), TEXT("/Engine/BasicShapes/Cube.Cube"));
    Planters = MakeHISM(TEXT("StreetPlanterInstances"), TEXT("/Engine/BasicShapes/Cube.Cube"));
    StreetBenches = MakeHISM(TEXT("StreetBenchInstances"), TEXT("/Engine/BasicShapes/Cube.Cube"));

    Roads->SetCollisionEnabled(ECollisionEnabled::NoCollision);
    Sidewalks->SetCollisionEnabled(ECollisionEnabled::QueryAndPhysics);
    Buildings->SetCollisionEnabled(ECollisionEnabled::QueryAndPhysics);
    BuildingStone->SetCollisionEnabled(ECollisionEnabled::QueryAndPhysics);
    BuildingStucco->SetCollisionEnabled(ECollisionEnabled::QueryAndPhysics);
    BuildingRoofs->SetCollisionEnabled(ECollisionEnabled::NoCollision);
    BuildingWindows->SetCollisionEnabled(ECollisionEnabled::NoCollision);
    TreeTrunks->SetCollisionEnabled(ECollisionEnabled::QueryAndPhysics);
    TreeCrowns->SetCollisionEnabled(ECollisionEnabled::NoCollision);
    GrassPatches->SetCollisionEnabled(ECollisionEnabled::NoCollision);
    GroundBlend->SetCollisionEnabled(ECollisionEnabled::NoCollision);
    GroundGrassAlt->SetCollisionEnabled(ECollisionEnabled::NoCollision);
    PalmTrunks->SetCollisionEnabled(ECollisionEnabled::QueryAndPhysics);
    Curbs->SetCollisionEnabled(ECollisionEnabled::QueryAndPhysics);
    Planters->SetCollisionEnabled(ECollisionEnabled::QueryAndPhysics);
    StreetBenches->SetCollisionEnabled(ECollisionEnabled::NoCollision);

    auto ApplySAArchive = [](UHierarchicalInstancedStaticMeshComponent* Component,
                             const TCHAR* MaterialPath) {
        if (!Component) return;
        if (UMaterialInterface* Material = LoadObject<UMaterialInterface>(nullptr, MaterialPath))
            Component->SetMaterial(0, Material);
    };
    ApplySAArchive(Roads, TEXT("/Game/Venturas/Materials/SAArchive/M_SA_road1256.M_SA_road1256"));
    ApplySAArchive(Sidewalks, TEXT("/Game/Venturas/Materials/SAArchive/M_SA_vegaspavement2_256.M_SA_vegaspavement2_256"));
    ApplySAArchive(Buildings, TEXT("/Game/Venturas/Materials/SAArchive/M_SA_brickred.M_SA_brickred"));
    ApplySAArchive(BuildingStone, TEXT("/Game/Venturas/Materials/SAArchive/M_SA_sw_wallbrick_06.M_SA_sw_wallbrick_06"));
    ApplySAArchive(BuildingStucco, TEXT("/Game/Venturas/Materials/SAArchive/M_SA_venbuildwh_law2.M_SA_venbuildwh_law2"));
    ApplySAArchive(BuildingRoofs, TEXT("/Game/Venturas/Materials/SAArchive/M_SA_genroof02_128.M_SA_genroof02_128"));
    ApplySAArchive(BuildingWindows, TEXT("/Game/Venturas/Materials/SAArchive/M_SA_badhousewallb01_256.M_SA_badhousewallb01_256"));
    ApplySAArchive(GrassPatches, TEXT("/Game/Venturas/Materials/SAArchive/M_SA_des_dirtgrassmixbmp.M_SA_des_dirtgrassmixbmp"));
    ApplySAArchive(TreeTrunks, TEXT("/Game/Venturas/Materials/SAArchive/M_SA_sm_bark_light.M_SA_sm_bark_light"));
    ApplySAArchive(TreeCrowns, TEXT("/Game/Venturas/Materials/SAArchive/M_SA_newtreeleaves128.M_SA_newtreeleaves128"));
    ApplySAArchive(GroundBlend, TEXT("/Game/Venturas/Materials/SAArchive/M_SA_des_dirt2blend.M_SA_des_dirt2blend"));
    ApplySAArchive(GroundGrassAlt, TEXT("/Game/Venturas/Materials/SAArchive/M_SA_des_dirtgrassmixc.M_SA_des_dirtgrassmixc"));
    ApplySAArchive(PalmTrunks, TEXT("/Game/Venturas/Materials/SAArchive/M_SA_vegaspalm01_128.M_SA_vegaspalm01_128"));
    ApplySAArchive(Curbs, TEXT("/Game/Venturas/Materials/SAArchive/M_SA_comptwall23.M_SA_comptwall23"));
    ApplySAArchive(Planters, TEXT("/Game/Venturas/Materials/SAArchive/M_SA_sw_wallbrick_06.M_SA_sw_wallbrick_06"));
    ApplySAArchive(StreetBenches, TEXT("/Game/Venturas/Materials/SAArchive/M_SA_sw_wallbrick_06.M_SA_sw_wallbrick_06"));

    // Warm low-angle sun, subdued sky fill and amber horizon haze: evening scene preset.
    EveningSun = CreateDefaultSubobject<UDirectionalLightComponent>(TEXT("EveningSun"));
    EveningSun->SetupAttachment(SceneRoot);
    EveningSun->SetMobility(EComponentMobility::Movable);
    EveningSun->SetRelativeRotation(FRotator(-8.0f, -35.0f, 0.0f));
    EveningSun->SetLightColor(FLinearColor(1.0f, 0.57f, 0.34f));
    EveningSun->SetIntensity(8.0f);

    EveningSky = CreateDefaultSubobject<USkyLightComponent>(TEXT("EveningSky"));
    EveningSky->SetupAttachment(SceneRoot);
    EveningSky->SetMobility(EComponentMobility::Movable);
    EveningSky->SetIntensity(0.38f);

    EveningFog = CreateDefaultSubobject<UExponentialHeightFogComponent>(TEXT("EveningHaze"));
    EveningFog->SetupAttachment(SceneRoot);
    EveningFog->FogDensity = 0.012f;
    EveningFog->FogHeightFalloff = 0.18f;
    EveningFog->FogMaxOpacity = 0.32f;
    EveningFog->StartDistance = 500.0f;
    EveningFog->FogInscatteringColor = FLinearColor(0.62f, 0.31f, 0.20f);
}

void AVenturasCityBlockout::AddBox(UHierarchicalInstancedStaticMeshComponent* C,
                                   FVector Center, FVector Size, bool bCollision, FRotator Rotation)
{
    if (!C) return;
    C->AddInstance(FTransform(Rotation, Center, Size / 100.0f));
    C->SetCollisionEnabled(bCollision ? ECollisionEnabled::QueryAndPhysics : ECollisionEnabled::NoCollision);
}

void AVenturasCityBlockout::AddBuilding(FVector Center, FVector Size, int32 FacadeStyle)
{
    UHierarchicalInstancedStaticMeshComponent* Facade =
        FacadeStyle == 1 ? BuildingStone : (FacadeStyle == 2 ? BuildingStucco : Buildings);
    AddBox(Facade, Center, Size, true);
    AddBox(BuildingRoofs,
           Center + FVector(0.0f, 0.0f, Size.Z * 0.5f + 9.0f),
           FVector(Size.X + 28.0f, Size.Y + 28.0f, 18.0f), false);

    const float FrontY = Center.Y - Size.Y * 0.5f - 8.0f;
    const float HalfWidth = Size.X * 0.5f;
    const int32 FloorCount = FMath::Clamp(FMath::FloorToInt(Size.Z / 300.0f), 1, 5);
    const int32 WindowColumns = Size.X > 1050.0f ? 3 : 2;
    const float WindowWidth = FMath::Clamp(Size.X / (WindowColumns * 3.2f), 105.0f, 220.0f);
    const float WindowHeight = FMath::Clamp(Size.Z / (FloorCount * 3.4f), 105.0f, 175.0f);

    // Repeated window bays, lintels and floor bands create a readable multi-storey facade.
    for (int32 Floor = 0; Floor < FloorCount; ++Floor)
    {
        const float Z = Center.Z - Size.Z * 0.5f + 155.0f +
                        Floor * (Size.Z - 220.0f) / FMath::Max(1, FloorCount - 1);
        for (int32 Column = 0; Column < WindowColumns; ++Column)
        {
            const float X = Center.X - HalfWidth * 0.58f +
                            Column * (Size.X * 1.16f / FMath::Max(1, WindowColumns - 1));
            AddBox(BuildingWindows, FVector(X, FrontY, Z),
                   FVector(WindowWidth, 12.0f, WindowHeight), false);
            AddBox(BuildingStone, FVector(X, FrontY - 7.0f, Z + WindowHeight * 0.5f + 9.0f),
                   FVector(WindowWidth + 26.0f, 24.0f, 18.0f), false);
            AddBox(BuildingStone, FVector(X - WindowWidth * 0.5f - 7.0f, FrontY - 7.0f, Z),
                   FVector(14.0f, 24.0f, WindowHeight + 24.0f), false);
            AddBox(BuildingStone, FVector(X + WindowWidth * 0.5f + 7.0f, FrontY - 7.0f, Z),
                   FVector(14.0f, 24.0f, WindowHeight + 24.0f), false);
        }
        if (Floor < FloorCount - 1)
        {
            const float BandZ = Center.Z - Size.Z * 0.5f + 285.0f +
                                Floor * (Size.Z - 220.0f) / FMath::Max(1, FloorCount - 1);
            AddBox(BuildingStone, FVector(Center.X, FrontY - 12.0f, BandZ),
                   FVector(Size.X + 28.0f, 28.0f, 22.0f), false);
        }
    }

    // Corner pilasters and a raised parapet give the building a finished silhouette.
    for (float Side : {-1.0f, 1.0f})
    {
        AddBox(BuildingStone, FVector(Center.X + Side * (HalfWidth - 28.0f), FrontY - 8.0f, Center.Z),
               FVector(42.0f, 26.0f, Size.Z), false);
    }
    const float RoofZ = Center.Z + Size.Z * 0.5f + 30.0f;
    AddBox(BuildingStone, FVector(Center.X, Center.Y - Size.Y * 0.5f, RoofZ),
           FVector(Size.X + 40.0f, 38.0f, 60.0f), false);
    AddBox(BuildingStone, FVector(Center.X, Center.Y + Size.Y * 0.5f, RoofZ),
           FVector(Size.X + 40.0f, 38.0f, 60.0f), false);
    AddBox(BuildingStone, FVector(Center.X - HalfWidth, Center.Y, RoofZ),
           FVector(38.0f, Size.Y, 60.0f), false);
    AddBox(BuildingStone, FVector(Center.X + HalfWidth, Center.Y, RoofZ),
           FVector(38.0f, Size.Y, 60.0f), false);

    // Ground-floor shopfront glazing and a distinct doorway.
    const float ShopZ = Center.Z - Size.Z * 0.5f + 115.0f;
    AddBox(BuildingWindows, FVector(Center.X - Size.X * 0.22f, FrontY - 3.0f, ShopZ),
           FVector(Size.X * 0.28f, 14.0f, 175.0f), false);
    AddBox(BuildingWindows, FVector(Center.X + Size.X * 0.22f, FrontY - 3.0f, ShopZ),
           FVector(Size.X * 0.28f, 14.0f, 175.0f), false);

    // Side elevations receive their own window rhythm so buildings read as 3D assets.
    const int32 SideWindowRows = FMath::Max(1, FloorCount - 1);
    for (int32 Row = 0; Row < SideWindowRows; ++Row)
    {
        const float Z = Center.Z - Size.Z * 0.5f + 260.0f + Row * 300.0f;
        for (float Side : {-1.0f, 1.0f})
        {
            for (int32 Bay = 0; Bay < 2; ++Bay)
            {
                const float Y = Center.Y - Size.Y * 0.25f + Bay * Size.Y * 0.5f;
                AddBox(BuildingWindows,
                       FVector(Center.X + Side * (HalfWidth + 7.0f), Y, Z),
                       FVector(12.0f, WindowWidth, WindowHeight), false);
                AddBox(BuildingStone,
                       FVector(Center.X + Side * (HalfWidth + 14.0f), Y, Z + WindowHeight * 0.5f + 8.0f),
                       FVector(24.0f, WindowWidth + 22.0f, 16.0f), false);
            }
        }
    }

    // Rooftop access room and ventilation housings complete the roof silhouette.
    AddBox(BuildingStone,
           FVector(Center.X + Size.X * 0.22f, Center.Y + Size.Y * 0.12f,
                   Center.Z + Size.Z * 0.5f + 105.0f),
           FVector(FMath::Clamp(Size.X * 0.24f, 220.0f, 420.0f),
                   FMath::Clamp(Size.Y * 0.22f, 220.0f, 420.0f), 150.0f), false);
    AddBox(BuildingRoofs,
           FVector(Center.X - Size.X * 0.22f, Center.Y + Size.Y * 0.16f,
                   Center.Z + Size.Z * 0.5f + 42.0f),
           FVector(170.0f, 120.0f, 55.0f), false);

    const float DoorWidth = FMath::Clamp(Size.X * 0.16f, 110.0f, 190.0f);

    // Give each facade family a distinct roofline and street-level identity.
    if (FacadeStyle == 0)
    {
        // Low-rise commercial buildings: sloped canopy beams and a deep shop awning.
        AddBox(BuildingStone, FVector(Center.X, FrontY - 92.0f, ShopZ + 118.0f),
               FVector(Size.X * 0.88f, 190.0f, 24.0f), false, FRotator(0.0f, 0.0f, 4.0f));
        AddBox(BuildingStone, FVector(Center.X, FrontY - 178.0f, ShopZ + 68.0f),
               FVector(Size.X * 0.88f, 18.0f, 110.0f), false);
        AddBox(BuildingStone, FVector(Center.X - Size.X * 0.43f, FrontY - 100.0f, ShopZ + 58.0f),
               FVector(20.0f, 180.0f, 120.0f), false);
        AddBox(BuildingStone, FVector(Center.X + Size.X * 0.43f, FrontY - 100.0f, ShopZ + 58.0f),
               FVector(20.0f, 180.0f, 120.0f), false);
        // Raised roof sign panel, kept blank for later project branding.
        AddBox(BuildingStone, FVector(Center.X, FrontY - 18.0f, Center.Z + Size.Z * 0.5f - 115.0f),
               FVector(Size.X * 0.62f, 32.0f, 95.0f), false);
    }
    else if (FacadeStyle == 1)
    {
        // Masonry mid-rise: rooftop elevator/stair core and corner roof piers.
        AddBox(BuildingStone, FVector(Center.X, Center.Y, Center.Z + Size.Z * 0.5f + 150.0f),
               FVector(Size.X * 0.30f, Size.Y * 0.28f, 240.0f), false);
        for (float Side : {-1.0f, 1.0f})
        {
            AddBox(BuildingStone,
                   FVector(Center.X + Side * (HalfWidth - 75.0f), Center.Y, RoofZ + 75.0f),
                   FVector(100.0f, 100.0f, 150.0f), false);
        }
    }
    else
    {
        // Stucco residential block: projecting shade hoods over the ground-floor windows.
        for (float Side : {-1.0f, 1.0f})
        {
            AddBox(BuildingStone,
                   FVector(Center.X + Side * Size.X * 0.22f, FrontY - 48.0f, ShopZ + 112.0f),
                   FVector(Size.X * 0.30f, 105.0f, 18.0f), false);
        }
        // Recessed-looking entrance canopy and side supports.
        AddBox(BuildingStone, FVector(Center.X, FrontY - 72.0f, ShopZ + 215.0f),
               FVector(DoorWidth + 150.0f, 150.0f, 24.0f), false);
        AddBox(BuildingStone, FVector(Center.X - DoorWidth * 0.5f - 45.0f, FrontY - 72.0f, ShopZ + 105.0f),
               FVector(22.0f, 22.0f, 210.0f), false);
        AddBox(BuildingStone, FVector(Center.X + DoorWidth * 0.5f + 45.0f, FrontY - 72.0f, ShopZ + 105.0f),
               FVector(22.0f, 22.0f, 210.0f), false);
    }

    // Add stacked street-facing balconies to give the blockout facades real depth.
    // The stone archive material is reused for concrete balcony slabs and rails.
    const int32 BalconyFloorCount = FMath::Clamp(FMath::FloorToInt(Size.Z / 360.0f), 1, 4);
    const float BalconyY = Center.Y - Size.Y * 0.5f - 72.0f;
    const float BalconyWidth = FMath::Clamp(Size.X * 0.42f, 260.0f, 620.0f);
    for (int32 Floor = 0; Floor < BalconyFloorCount; ++Floor)
    {
        const float Z = Center.Z - Size.Z * 0.5f + 210.0f + Floor * 310.0f;
        AddBox(BuildingStone,
               FVector(Center.X, BalconyY, Z),
               FVector(BalconyWidth, 150.0f, 22.0f), false);
        AddBox(BuildingStone,
               FVector(Center.X, BalconyY - 70.0f, Z + 58.0f),
               FVector(BalconyWidth, 18.0f, 12.0f), false);
        AddBox(BuildingStone,
               FVector(Center.X - BalconyWidth * 0.5f + 9.0f, BalconyY, Z + 38.0f),
               FVector(18.0f, 130.0f, 76.0f), false);
        AddBox(BuildingStone,
               FVector(Center.X + BalconyWidth * 0.5f - 9.0f, BalconyY, Z + 38.0f),
               FVector(18.0f, 130.0f, 76.0f), false);
    }

    // A visible entrance surround anchors each facade at street level.
    AddBox(BuildingStone,
           FVector(Center.X, FrontY - 2.0f, Center.Z - Size.Z * 0.5f + 105.0f),
           FVector(DoorWidth + 34.0f, 18.0f, 220.0f), false);
}

void AVenturasCityBlockout::OnConstruction(const FTransform& Transform)
{
    Super::OnConstruction(Transform);

    auto ApplySAArchive = [](UHierarchicalInstancedStaticMeshComponent* Component,
                             const TCHAR* MaterialPath) {
        if (!Component) return;
        if (UMaterialInterface* Material = LoadObject<UMaterialInterface>(nullptr, MaterialPath))
            Component->SetMaterial(0, Material);
    };
    ApplySAArchive(Roads, TEXT("/Game/Venturas/Materials/SAArchive/M_SA_des_dirt2track.M_SA_des_dirt2track"));
    ApplySAArchive(Sidewalks, TEXT("/Game/Venturas/Materials/SAArchive/M_SA_comptwall23.M_SA_comptwall23"));
    ApplySAArchive(Buildings, TEXT("/Game/Venturas/Materials/SAArchive/M_SA_brickred.M_SA_brickred"));
    ApplySAArchive(BuildingStone, TEXT("/Game/Venturas/Materials/SAArchive/M_SA_sw_wallbrick_06.M_SA_sw_wallbrick_06"));
    ApplySAArchive(BuildingStucco, TEXT("/Game/Venturas/Materials/SAArchive/M_SA_venbuildwh_law2.M_SA_venbuildwh_law2"));
    ApplySAArchive(BuildingRoofs, TEXT("/Game/Venturas/Materials/SAArchive/M_SA_genroof02_128.M_SA_genroof02_128"));
    ApplySAArchive(BuildingWindows, TEXT("/Game/Venturas/Materials/SAArchive/M_SA_badhousewallb01_256.M_SA_badhousewallb01_256"));
    ApplySAArchive(GrassPatches, TEXT("/Game/Venturas/Materials/SAArchive/M_SA_des_dirtgrassmixbmp.M_SA_des_dirtgrassmixbmp"));
    ApplySAArchive(TreeTrunks, TEXT("/Game/Venturas/Materials/SAArchive/M_SA_sm_bark_light.M_SA_sm_bark_light"));
    ApplySAArchive(TreeCrowns, TEXT("/Game/Venturas/Materials/SAArchive/M_SA_newtreeleaves128.M_SA_newtreeleaves128"));
    ApplySAArchive(GroundBlend, TEXT("/Game/Venturas/Materials/SAArchive/M_SA_des_dirt2blend.M_SA_des_dirt2blend"));
    ApplySAArchive(GroundGrassAlt, TEXT("/Game/Venturas/Materials/SAArchive/M_SA_des_dirtgrassmixc.M_SA_des_dirtgrassmixc"));
    ApplySAArchive(PalmTrunks, TEXT("/Game/Venturas/Materials/SAArchive/M_SA_vegaspalm01_128.M_SA_vegaspalm01_128"));

    Roads->ClearInstances();
    Sidewalks->ClearInstances();
    Buildings->ClearInstances();
    BuildingStone->ClearInstances();
    BuildingStucco->ClearInstances();
    BuildingRoofs->ClearInstances();
    BuildingWindows->ClearInstances();
    TreeTrunks->ClearInstances();
    TreeCrowns->ClearInstances();
    GrassPatches->ClearInstances();
    GroundBlend->ClearInstances();
    GroundGrassAlt->ClearInstances();
    PalmTrunks->ClearInstances();
    Curbs->ClearInstances();
    Planters->ClearInstances();
    StreetBenches->ClearInstances();

    constexpr float Block = 2800.0f;
    constexpr int NX = 4, NY = 3;
    const float DistrictWidth = NX * Block;
    const float DistrictDepth = NY * Block;

    for (int X = 0; X <= NX; ++X) {
        const float PX = X * Block;
        AddBox(Roads, FVector(PX, DistrictDepth * 0.5f, -9), FVector(820, DistrictDepth + 900, 18), false);
        AddBox(Sidewalks, FVector(PX - 520, DistrictDepth * 0.5f, 12), FVector(220, DistrictDepth + 900, 24), true);
        AddBox(Sidewalks, FVector(PX + 520, DistrictDepth * 0.5f, 12), FVector(220, DistrictDepth + 900, 24), true);
        AddBox(Curbs, FVector(PX - 650, DistrictDepth * 0.5f, 24), FVector(42, DistrictDepth + 900, 32), true);
        AddBox(Curbs, FVector(PX + 650, DistrictDepth * 0.5f, 24), FVector(42, DistrictDepth + 900, 32), true);
    }
    for (int Y = 0; Y <= NY; ++Y) {
        const float PY = Y * Block;
        AddBox(Roads, FVector(DistrictWidth * 0.5f, PY, -9), FVector(DistrictWidth + 900, 820, 18), false);
        AddBox(Sidewalks, FVector(DistrictWidth * 0.5f, PY - 520, 12), FVector(DistrictWidth + 900, 220, 24), true);
        AddBox(Sidewalks, FVector(DistrictWidth * 0.5f, PY + 520, 12), FVector(DistrictWidth + 900, 220, 24), true);
        AddBox(Curbs, FVector(DistrictWidth * 0.5f, PY - 650, 24), FVector(DistrictWidth + 900, 42, 32), true);
        AddBox(Curbs, FVector(DistrictWidth * 0.5f, PY + 650, 24), FVector(DistrictWidth + 900, 42, 32), true);
    }

    for (int X = 0; X < NX; ++X) for (int Y = 0; Y < NY; ++Y) {
        const FVector C(X * Block + Block * 0.5f, Y * Block + Block * 0.5f, 0.0f);
        const int Pattern = (X * 7 + Y * 11) % 4;
        AddBox(GrassPatches, C + FVector(0, 0, 7), FVector(920, 1120, 14), false);
        // Layered SA terrain variants break up the repeated grass lots and expose all imported ground textures.
        AddBox(GroundBlend, C + FVector(760, 930, 5), FVector(560, 420, 10), false);
        AddBox(GroundGrassAlt, C + FVector(-720, -900, 5), FVector(520, 380, 10), false);

        if (Pattern == 0) {
            AddBuilding(C + FVector(-620, -280, 390), FVector(900, 1180, 780), 0);
            AddBuilding(C + FVector(520, 360, 610), FVector(760, 920, 1220), 1);
            AddBuilding(C + FVector(40, 850, 260), FVector(1120, 420, 520), 2);
        } else if (Pattern == 1) {
            AddBuilding(C + FVector(-300, 120, 720), FVector(1780, 1480, 1440), 2);
            AddBuilding(C + FVector(780, -760, 260), FVector(520, 520, 520), 0);
        } else if (Pattern == 2) {
            AddBuilding(C + FVector(-650, 420, 330), FVector(820, 980, 660), 1);
            AddBuilding(C + FVector(520, -360, 470), FVector(920, 760, 940), 0);
        } else {
            AddBuilding(C + FVector(0, -180, 520), FVector(1380, 1560, 1040), 2);
        }

        AddBox(GrassPatches, C + FVector(-1050, 0, 6), FVector(180, 1780, 12), false);
        // SA-textured street furniture and masonry planters around the public green strip.
        AddBox(Planters, C + FVector(-1050, -690, 62), FVector(190, 300, 110), true);
        AddBox(Planters, C + FVector(-1050, 690, 62), FVector(190, 300, 110), true);
        AddBox(StreetBenches, C + FVector(-780, 0, 78), FVector(280, 72, 28), false);
        AddBox(StreetBenches, C + FVector(-780, -42, 132), FVector(260, 22, 105), false);
        AddBox(StreetBenches, C + FVector(-780, 42, 132), FVector(260, 22, 105), false);
        for (int Tree = 0; Tree < 2; ++Tree) {
            const float TX = Tree == 0 ? 1050.0f : -1050.0f;
            const float TY = Tree == 0 ? -780.0f : 780.0f;
            if (Tree == 0) {
                AddBox(PalmTrunks, C + FVector(TX, TY, 205), FVector(62, 62, 410), true);
            } else {
                AddBox(TreeTrunks, C + FVector(TX, TY, 175), FVector(95, 95, 350), true);
            }
            // Cluster several alpha-cutout leaf volumes to avoid a single smooth sphere silhouette.
            AddBox(TreeCrowns, C + FVector(TX, TY, 545), FVector(390, 390, 440), false);
            AddBox(TreeCrowns, C + FVector(TX - 185, TY, 500), FVector(290, 300, 330), false);
            AddBox(TreeCrowns, C + FVector(TX + 175, TY + 35, 510), FVector(300, 290, 340), false);
            AddBox(TreeCrowns, C + FVector(TX, TY - 155, 585), FVector(300, 300, 350), false);
            // A taller, wider crown gives the palm-textured trunk a distinct skyline silhouette.
            if (Tree == 0) {
                AddBox(TreeCrowns, C + FVector(TX, TY, 790), FVector(520, 520, 230), false);
            }
        }
    }
}
