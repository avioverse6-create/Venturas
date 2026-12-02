#include "VenturasHUD.h"
#include "Engine/Canvas.h"
#include "Engine/Font.h"
#include "Engine/Engine.h"

void AVenturasHUD::DrawHUD()
{
    Super::DrawHUD();
    if (!Canvas) return;

    const float X = 28.0f, Y = 26.0f, Map = 154.0f;
    auto Tile = [this](float PX, float PY, float W, float H, FLinearColor Color) {
        FCanvasTileItem Item(FVector2D(PX, PY), FVector2D(W, H), Color);
        Item.BlendMode = SE_BLEND_Translucent;
        Canvas->DrawItem(Item);
    };

    // Compact top-left minimap placeholder; replace with a rendered world capture later.
    Tile(X, Y, Map, Map, FLinearColor(0.78f, 0.82f, 0.80f, 0.92f));
    Tile(X + 69, Y, 12, Map, FLinearColor(0.28f, 0.30f, 0.29f, 1));
    Tile(X, Y + 70, Map, 12, FLinearColor(0.28f, 0.30f, 0.29f, 1));
    Tile(X + 15, Y + 35, 48, 5, FLinearColor(0.36f, 0.38f, 0.37f, 1));
    Tile(X + 96, Y + 112, 42, 5, FLinearColor(0.36f, 0.38f, 0.37f, 1));
    Tile(X + Map * .5f - 3, Y + Map * .5f - 3, 6, 6, FLinearColor(0.9f, 0.15f, 0.12f, 1));

    const float BarY = Y + Map + 10;
    Tile(X, BarY, Map, 7, FLinearColor(0.08f, 0.08f, 0.08f, 0.9f));
    Tile(X, BarY, Map, 7, FLinearColor(0.82f, 0.18f, 0.16f, 1));
    Tile(X, BarY + 11, Map, 7, FLinearColor(0.08f, 0.08f, 0.08f, 0.9f));
    Tile(X, BarY + 11, Map * .62f, 7, FLinearColor(0.22f, 0.48f, 0.78f, 1));

    if (GEngine) {
        FCanvasTextItem Cash(FVector2D(X, BarY + 25), FText::FromString(TEXT("$500")),
            GEngine->GetSmallFont(), FLinearColor(0.35f, 1.0f, 0.42f, 1));
        Cash.EnableShadow(FLinearColor::Black);
        Canvas->DrawItem(Cash);
    }
}
