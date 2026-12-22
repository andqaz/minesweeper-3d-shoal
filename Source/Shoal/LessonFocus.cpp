// Проецирует полупрозрачные рамки из Tools/focus.mjs на четыре угла клетки.
// Роль и положение задаёт урок, время сцены меняет только яркость цели.
#include "ShoalMode.h"
#include "Lesson.h"
#include "CanvasItem.h"
#include "Engine/Canvas.h"
#include "TextureResource.h"
#include "Engine/Texture2D.h"
#include "Kismet/KismetRenderingLibrary.h"

namespace
{
FCanvasUVTri FocusTriangle(const FVector2D *points, int second, FLinearColor color)
{
    const FVector2D uv[] = {{0, 0}, {1, 0}, {1, 1}, {0, 1}};
    FCanvasUVTri tri;
    tri.V0_Pos = points[0];
    tri.V1_Pos = points[second];
    tri.V2_Pos = points[second + 1];
    tri.V0_UV = uv[0];
    tri.V1_UV = uv[second];
    tri.V2_UV = uv[second + 1];
    tri.V0_Color = tri.V1_Color = tri.V2_Color = color;
    return tri;
}
} // namespace

void AShoalHUD::DrawLessonFocus()
{
    if (!TargetRing || !ClueRing)
    {
        const FString folder = FPaths::ProjectContentDir() / TEXT("Interface");
        TargetRing = UKismetRenderingLibrary::ImportFileAsTexture2D(this, folder / TEXT("focus.png"));
        ClueRing = UKismetRenderingLibrary::ImportFileAsTexture2D(this, folder / TEXT("neighbor.png"));
    }
    const float pulse = .5f - .5f * cos(Scene.time * 2 * PI / 1.65);
    // Сначала соседи, чтобы их ореолы не перекрывали подсказку и цель.
    for (int layer = 1; layer <= 3; ++layer)
    {
        TArray<FCanvasUVTri> faces;
        const bool target = layer == 3;
        const float radius = target ? 55.f : 57.4f;
        const float intensity = target ? .96f + .25f * pulse : 1.f;
        FLinearColor color(intensity, intensity, intensity, target ? .7f + .3f * pulse : layer == 2 ? .83f : .29f);
        for (int i = 0; i < 25; ++i)
        {
            if (Shoal::lessonRole(LessonIndex, i, Scene.field, !LessonMessage.IsEmpty()) != layer)
                continue;
            // Поочерёдно обходим соседей по часовой стрелке прямо на поле.
            const int clue = Shoal::Lesson[LessonIndex].clue;
            if (layer == 1 && clue >= 0)
            {
                const int dx = i % 5 - clue % 5, dy = i / 5 - clue / 5;
                const double order = FMath::Fmod(atan2(double(dx), double(-dy)) + 2 * PI, 2 * PI) / (2 * PI);
                const double age = Scene.time - LessonSince - .46 - order * .54;
                if (age < 0)
                    continue;
                const auto &cell = Scene.field.cells[i];
                color.A = (!cell.open ? .68f : .22f) + float(.24 * exp(-age * 8));
            }
            FVector center = Scene.center(i);
            center.Z = 9;
            FVector2D corners[4];
            bool visible = true;
            for (int k = 0; k < 4; ++k)
            {
                FVector v = center + FVector(k < 2 ? radius : -radius, k == 0 || k == 3 ? radius : -radius, 0);
                visible &= PlayerOwner->ProjectWorldLocationToScreen(v, corners[k]);
            }
            if (!visible)
                continue;
            faces.Add(FocusTriangle(corners, 1, color));
            faces.Add(FocusTriangle(corners, 2, color));
        }
        auto *texture = target ? TargetRing.Get() : ClueRing.Get();
        if (texture && texture->GetResource() && faces.Num())
        {
            // K2_DrawTriangle использует непрозрачный режим и закрывает центр клетки.
            FCanvasTriangleItem ring(faces, texture->GetResource());
            ring.BlendMode = SE_BLEND_Translucent;
            Canvas->DrawItem(ring);
        }
    }
}
