/**
 * Реплика учебного режима Unreal. Следует за проекцией опорной клетки,
 * показывает расчёт по видимым флагам и резервирует область для ввода.
 */
#include "ShoalMode.h"
#include "Lesson.h"
#include "Engine/Canvas.h"
#include "CanvasItem.h"

namespace
{
// Разрываем только между словами, чтобы сохранить соединения букв и диакритику.
int LessonBreak(const FString &line)
{
    if (line.Len() < 30)
        return INDEX_NONE;
    int middle = line.Len() / 2;
    for (int d = 0; d < middle / 2; ++d)
        for (int i : {middle - d, middle + d})
            if (FChar::IsWhitespace(line[i]))
                return i;
    return INDEX_NONE;
}
} // namespace

void AShoalHUD::LessonBubble()
{
    using namespace Shoal;
    const auto &step = Lesson[LessonIndex];
    const auto &field = Scene.field;
    const bool done = LessonIndex == LessonMoves, error = !LessonMessage.IsEmpty() && Scene.time < LessonUntil;
    const bool wide = W >= H * 1.52f, count = step.clue >= 0;
    const float age = float(Scene.time - LessonSince);
    LessonBounds = FBox2D(ForceInit);
    if (age < .36f)
        return;
    FVector2D focus(W / 2, H / 2);
    PlayerOwner->ProjectWorldLocationToScreen(Scene.center(count ? step.clue : 12), focus);
    const float side = count && step.clue % 5 > 2 ? 1.f : -1.f;
    const float enter = FMath::SmoothStep(.36f, .80f, age);
    const float s = Scale * (.8f + .2f * enter), half = (wide ? 164.f : 221.f) * s;
    const float height = (wide ? (count ? 110.f : 89.f) : 72.f) * s;
    const float margin = 14 * s;
    float x =
        FMath::Clamp(float(focus.X) + (wide ? side * (half + 204 * s) : 0.f), half + margin, W - half - margin);
    float y =
        wide ? FMath::Clamp(float(focus.Y) + (step.clue / 5 - 2) * 51 * s, height + 61 * s, H - height - 62 * s)
             : height + 58 * s;
    if (error)
        x += s * 4 * FMath::Sin(float(LessonUntil - Scene.time) * 42) *
             FMath::Clamp(float(LessonUntil - Scene.time - 2) * 4, 0.f, 1.f);
    LessonBounds = FBox2D(FVector2D(x - half, y - height), FVector2D(x + half, y + height));
    const FLinearColor outline(.004f, .019f, .03f), paper(1.f, .936f, .755f), gold(1, .57f, .08f);
    const FColor ink(12, 45, 57);
    Plate(x, y + 5 * s, half + 2 * s, height + 2 * s, 22 * s, FLinearColor(0, 0, 0, .38f));
    Plate(x, y, half, height, 21 * s, outline);
    Plate(x, y, half - 3 * s, height - 3 * s, 19 * s, paper);
    if (!done)
    {
        const FVector2D base = wide ? FVector2D(x - side * (half - 5 * s), y) : FVector2D(x, y + height - 5 * s);
        const FVector2D normal = wide ? FVector2D(0, 1) : FVector2D(1, 0);
        const FVector2D direction = (focus - base).GetSafeNormal();
        for (int layer = 0; layer < 2; ++layer)
        {
            const auto cross = normal * ((18 - 4 * layer) * s);
            FCanvasTriangleItem tail(base - cross, base + cross, base + direction * ((44 - 9 * layer) * s),
                                     GWhiteTexture);
            tail.SetColor(layer ? paper : outline);
            Canvas->DrawItem(tail);
        }
    }
    const float top = y - height;
    const float titleX = wide ? x : x - 66 * s;
    Plate(x - half + 49 * s, top + 29 * s, 33 * s, 14 * s, 7 * s, gold);
    Label(FString::Printf(TEXT("%d / %d"), FMath::Min(LessonIndex + 1, LessonMoves), LessonMoves),
          x - half + 49 * s, top + 29 * s, 17 * s, ink, 60 * s);
    Label(UTF8_TO_TCHAR(step.title), titleX + 35 * s, top + 29 * s, 23 * s, ink, 215 * s);
    const float unit = (2 * half - 34 * s) / LessonMoves;
    for (int i = 0; i < LessonMoves; ++i)
        DrawRect(i <= LessonIndex ? gold : FLinearColor(.73f, .71f, .58f), x - half + 17 * s + i * unit,
                 top + 49 * s, unit - 2 * s, 3 * s);
    if (count)
    {
        int flags = 0;
        for (int i = 0; i < 25; ++i)
            if (lessonRole(LessonIndex, i, field, false) == 1 && field.cells[i].flag)
                ++flags;
        int total = field.cells[step.clue].count;
        const float cx = wide ? x : x + 135 * s, cy = top + (wide ? 76 : 29) * s;
        for (int i = 0; i < 3; ++i)
        {
            if (age < .48f + i * .25f)
                break;
            float px = cx + (i - 1) * 56 * s;
            if (i)
                Label(i == 1 ? TEXT("−") : TEXT("="), px - 28 * s, cy, 19 * s, ink, 16 * s);
            Label(FString::FromInt(i == 0   ? total
                                   : i == 1 ? flags
                                            : total - flags),
                  px - 11 * s, cy, 22 * s, ink, 17 * s);
            Emblem(EmblemIndex(i == 1 ? TEXT("Флаг") : TEXT("MineCount")), px + 9 * s, cy, 20 * s);
        }
    }
    else if (!wide)
        Emblem(EmblemIndex(done ? TEXT("Итоги") : TEXT("Обучение")), x + 164 * s, top + 28 * s, 31 * s);
    auto caption = [&](const FString &key, float middle, float size, FColor color) {
        const FString line = Languages.Translate(key);
        int split = LessonBreak(line);
        const float limit = 2 * half - 43 * s;
        if (split == INDEX_NONE)
            Label(line, x, middle, size * s, color, limit);
        else
        {
            Label(line.Left(split), x, middle - size * .55f * s, size * s, color, limit);
            Label(line.Mid(split + 1), x, middle + size * .55f * s, size * s, color, limit);
        }
    };
    caption(UTF8_TO_TCHAR(step.reason), y + height - (wide ? 95 : 69) * s, wide ? 18 : 16, ink);
    const float action = y + height - (wide ? 40 : 28) * s;
    Plate(x, action, half - 13 * s, (wide ? 26 : 19) * s, 10 * s,
          error ? FLinearColor(.45f, .055f, .017f) : FLinearColor(.009f, .131f, .148f));
    caption(error ? LessonMessage : FString(UTF8_TO_TCHAR(step.instruction)), action, wide ? 17 : 15,
            FColor::White);
}
