#include "VenturasHUD.h"
#include "Player/VenturasCharacter.h"\n#include "Player/VenturasPlayerController.h"
#include "Engine/Canvas.h"
#include "Engine/Font.h"
#include "Engine/Engine.h"
#include "GameFramework/PlayerController.h"

namespace
{
    void DrawRing(UCanvas* Canvas, const FVector2D& Center, float Radius,
                  const FLinearColor& Color, int32 Segments = 40, float Thickness = 2.0f)
    {
        if (!Canvas || Segments < 3) return;
        const float Step = 2.0f * PI / static_cast<float>(Segments);
        for (int32 Index = 0; Index < Segments; ++Index) {
            const float A0 = Step * Index;
            const float A1 = Step * (Index + 1);
            Canvas->DrawLine(Center.X + FMath::Cos(A0) * Radius,
                             Center.Y + FMath::Sin(A0) * Radius,
                             Center.X + FMath::Cos(A1) * Radius,
                             Center.Y + FMath::Sin(A1) * Radius,
                             Color, Thickness);
        }
    }
}

void AVenturasHUD::DrawHUD()
{
    Super::DrawHUD();
    if (!Canvas) return;

    const float ViewW = Canvas->SizeX;
    const float ViewH = Canvas->SizeY;
    const float Scale = FMath::Clamp(ViewW / 900.0f, 0.72f, 1.15f);
    const float X = 24.0f * Scale, Y = 24.0f * Scale, Map = 142.0f * Scale;
    auto Tile = [this](float PX, float PY, float W, float H, FLinearColor Color) {
        Canvas->DrawRect(Color, PX, PY, W, H);
    };

    // Compact GTA-style minimap placeholder.
    Tile(X, Y, Map, Map, FLinearColor(0.72f, 0.76f, 0.72f, 0.94f));
    Tile(X + Map * 0.45f, Y, 10.0f * Scale, Map, FLinearColor(0.24f, 0.26f, 0.25f, 1));
    Tile(X, Y + Map * 0.52f, Map, 10.0f * Scale, FLinearColor(0.24f, 0.26f, 0.25f, 1));
    Tile(X + Map * 0.5f - 3, Y + Map * 0.5f - 3, 6, 6, FLinearColor(0.92f, 0.16f, 0.12f, 1));

    AVenturasCharacter* Player = nullptr;
    if (PlayerOwner) Player = Cast<AVenturasCharacter>(PlayerOwner->GetPawn());
    const float Health = Player ? FMath::Clamp(Player->Health / 100.0f, 0.0f, 1.0f) : 1.0f;
    const float Armour = Player ? FMath::Clamp(Player->Armour / 100.0f, 0.0f, 1.0f) : 0.62f;
    const int64 CashValue = Player ? Player->Cash : 500;

    const float BarY = Y + Map + 9.0f * Scale;
    const float BarW = Map;
    Tile(X, BarY, BarW, 7.0f * Scale, FLinearColor(0.05f, 0.05f, 0.05f, 0.9f));
    Tile(X, BarY, BarW * Health, 7.0f * Scale, FLinearColor(0.82f, 0.18f, 0.16f, 1));
    Tile(X, BarY + 10.0f * Scale, BarW, 7.0f * Scale, FLinearColor(0.05f, 0.05f, 0.05f, 0.9f));
    Tile(X, BarY + 10.0f * Scale, BarW * Armour, 7.0f * Scale, FLinearColor(0.22f, 0.48f, 0.78f, 1));

    if (GEngine) {
        FCanvasTextItem CashText(FVector2D(X, BarY + 23.0f * Scale),
            FText::FromString(FString::Printf(TEXT("$%lld"), CashValue)),
            GEngine->GetSmallFont(), FLinearColor(0.35f, 1.0f, 0.42f, 1));
        CashText.Scale = FVector2D(Scale, Scale);
        CashText.EnableShadow(FLinearColor::Black);
        Canvas->DrawItem(CashText);
    }

    // Visual virtual-stick guide; touch input is handled by AVenturasPlayerController.
    FVector2D StickCenter(112.0f * Scale, ViewH - 112.0f * Scale);
    FVector2D StickKnob = StickCenter;
    if (const AVenturasPlayerController* TouchPC = Cast<AVenturasPlayerController>(PlayerOwner)) {
        if (TouchPC->IsMoveTouchActive()) {
            StickCenter = TouchPC->GetMoveTouchOrigin();
            FVector2D Offset = TouchPC->GetMoveTouchPosition() - StickCenter;
            const float MaxRadius = 54.0f * Scale;
            if (Offset.Size() > MaxRadius) Offset = Offset.GetSafeNormal() * MaxRadius;
            StickKnob = StickCenter + Offset;
        }
    }
    DrawRing(Canvas, StickCenter, 54.0f * Scale, FLinearColor(1, 1, 1, 0.48f), 48, 2.0f);
    DrawRing(Canvas, StickKnob, 22.0f * Scale, FLinearColor(1, 1, 1, 0.78f), 32, 2.0f);
    Tile(StickKnob.X - 2.0f * Scale, StickKnob.Y - 2.0f * Scale,
         4.0f * Scale, 4.0f * Scale, FLinearColor(1, 1, 1, 0.82f));

    // Camera/action affordance on the right, purely visual at this stage.
    const FVector2D ActionCenter(ViewW - 92.0f * Scale, ViewH - 104.0f * Scale);
    DrawRing(Canvas, ActionCenter, 29.0f * Scale, FLinearColor(1, 1, 1, 0.42f), 40, 2.0f);
}
