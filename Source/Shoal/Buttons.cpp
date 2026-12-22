// Кнопки меню с латунным кантом, подсветкой фокуса и анимацией нажатия.
#include "ShoalMode.h"
#include "Kismet/GameplayStatics.h"
#include "Sound/SoundWave.h"

void AShoalHUD::Plate(float x, float y, float half, float height, float bevel, FLinearColor color)
{
    // Горизонтальные полосы дают ровные скошенные углы при любом масштабе Canvas.
    DrawRect(color, x - half, y - height + bevel, 2 * half, 2 * (height - bevel));
    int n = FMath::Max(1, FMath::CeilToInt(bevel));
    float dy = bevel / n;
    for (int i = 0; i < n; i++)
    {
        float inset = (i + .5) * dy;
        for (int sign : {-1, 1})
            DrawRect(color, x - half + inset, y + sign * (height - bevel + inset) - dy * .5, 2 * (half - inset),
                     dy);
    }
}
void AShoalHUD::Panel(float x, float y, float half, float height)
{
    float s = Scale;
    Plate(x, y + 7 * s, half + 3 * s, height + 3 * s, 20 * s, FLinearColor(0, 0, 0, .46f));
    Plate(x, y, half, height, 18 * s, FLinearColor(.63f, .33f, .094f));
    Plate(x, y, half - 1.4 * s, height - 1.4 * s, 17 * s, FLinearColor(.004f, .018f, .029f));
    for (int i : {-1, 1})
        for (int j : {-1, 1})
        {
            float px = x + i * (half - 17 * s), py = y + j * (height - 17 * s);
            auto brass = FLinearColor(.84f, .54f, .2f);
            DrawLine(px, py, px - i * 39 * s, py, brass, s);
            DrawLine(px, py, px, py - j * 39 * s, brass, s);
            Plate(px, py, 3 * s, 3 * s, 3 * s, brass);
        }
}
bool AShoalHUD::Button(const FString &text, float x, float y, float width, bool click, bool active)
{
    float s = Scale, half = width * s * .5f;
    int id = ButtonIndex++;
    bool large = width >= 330;
    bool home = Page == Screen::Home && large;
    float enter = Page == Screen::Play
                      ? 1.f
                      : FMath::Clamp(float((Scene.time - PageTime - (home ? id * .024 : 0)) / .24), 0.f, 1.f);
    float lift = 1 - enter;
    x -= s * lift * lift * 42;
    bool over = abs(Pointer.X - x) < half && abs(Pointer.Y - y) < 23 * s;
    bool focused = (home || Page == Screen::Language) && Focus == id;
    if (Heat.Num() <= id)
        Heat.AddZeroed(id + 1 - Heat.Num());
    float &heat = Heat[id];
    heat = FMath::FInterpTo(heat, over || focused ? 1.f : 0.f, GetWorld()->GetDeltaSeconds(), 16.f);
    bool held = over && Pressed && !Dragging;
    bool hit = (over && click) || (focused && Confirm);
    y += s * (held ? 2.f : -1.5f * heat);
    half += large ? heat * s * 4 : 0;
    float edge = FMath::Min(half * .32f, 10 * s);
    FLinearColor border =
        FMath::Lerp(FLinearColor(.067f, .22f, .22f), FLinearColor(1, .75f, .28f), active ? 1.f : heat);
    FLinearColor fill =
        active ? FLinearColor(.92f, .53f, .137f)
               : FMath::Lerp(FLinearColor(.012f, .064f, .085f), FLinearColor(.012f, .21f, .22f), heat);
    Plate(x, y + (held ? 1 : 3) * s, half, 22 * s, edge, FLinearColor(.001f, .006f, .01f));
    Plate(x, y, half, 22 * s, edge, border);
    Plate(x, y, half - 1.25f * s, 20.75f * s, edge * .9f, held ? fill * .74f : fill);
    DrawRect(FLinearColor(1, 1, 1, .055f), x - half + edge, y - 19 * s, 2 * (half - edge), 18 * s);
    const int32 icon = EmblemIndex(text);
    const bool decorated = icon != INDEX_NONE;
    const bool symbol = decorated && text.Len() == 1;
    if (symbol)
        Emblem(icon, x, y, 30 * s * (held ? .9f : 1 + .09f * heat));
    else if (decorated)
    {
        const float diameter = large ? 34.f : width >= 180 ? 30.f : 25.f;
        Emblem(icon, x - half + (large ? 27 : diameter * .5f + 7) * s, y,
               diameter * s * (held ? .92f : 1 + .085f * heat));
    }
    if (large && decorated)
    {
        auto accent = active ? FLinearColor(.073f, .034f, .009f) : FLinearColor(.93f, .62f, .235f);
        DrawLine(x - half + 50 * s, y - 11 * s, x - half + 50 * s, y + 11 * s, accent * .62f, s);
        float arrow = x + half - (30 - 7 * heat) * s;
        Emblem(EmblemIndex(TEXT(">")), arrow, y, (19 + 2 * heat) * s);
        if (heat > 0)
            DrawLine(x - half + edge, y + 19 * s, x - half + edge + (2 * half - 2 * edge) * heat, y + 19 * s,
                     accent, 1.3 * s);
    }
    else if (large)
    {
        for (int sign : {-1, 1})
        {
            float dx = sign * (half - (19 + heat * 8) * s);
            auto tint = active ? FLinearColor(.17f, .073f, .013f) : border;
            Plate(x + dx, y, 4 * s, 4 * s, 4 * s, tint);
            DrawLine(x + dx - sign * 9 * s, y, x + dx - sign * (19 + heat * 9) * s, y, tint, s);
        }
    }
    const float inset = !decorated ? 26 : large ? 116 : width >= 180 ? 54 : 46;
    if (!symbol)
        Label(text, x + (decorated ? (large ? 9 : 15) * s : 0), y, 20 * s,
              active      ? FColor(10, 35, 40)
              : heat > .4 ? FColor(255, 222, 153)
                          : FColor(234, 247, 238),
              (width - inset) * s);
    if (hit && Sounds.IsValidIndex(2))
        UGameplayStatics::PlaySound2D(this, Sounds[2], .0032f * Profile->EffectsVolume, 1.22f);
    return hit;
}
