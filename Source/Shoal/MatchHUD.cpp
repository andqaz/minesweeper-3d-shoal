// Обратная связь для обычной партии. Счётчик и карточка результатов
// читают состояние поля и не меняют рекорды при повторном просмотре.
#include "ShoalMode.h"

void AShoalHUD::MineCounter()
{
    const auto &f = Scene.field;
    const float s = Scale, x = W * .5f;
    const double age = Scene.time - Scene.flagWarning;
    const float pulse = FMath::Clamp(1. - age / .55, 0., 1.);
    const float dx = sin(age * 46) * pulse * 7 * s;
    Emblem(EmblemIndex(TEXT("MineCount")), x - 113 * s + dx, 28 * s, (30 + 7 * pulse) * s);
    Label(FString::Printf(TEXT("%s  %d"), *Languages.Translate(TEXT("Мин")), f.mines - f.flags), x - 44 * s + dx,
          28 * s, 22 * s, age < 1.8 ? FColor(255, 137, 93) : FColor(235, 248, 237), 96 * s);
    if (age >= 2.2)
        return;
    const float opacity = FMath::Clamp((2.2 - age) * 4., 0., 1.);
    const float y = (86 - 7 * pulse) * s;
    Plate(x, y, 217 * s, 22 * s, 10 * s, FLinearColor(.44f, .12f, .033f, opacity));
    Plate(x, y, 215 * s, 20 * s, 9 * s, FLinearColor(.009f, .026f, .04f, opacity));
    Label(TEXT("Флаги закончились. Снимите один."), x, y, 19 * s, FColor(255, 216, 156, 255 * opacity), 404 * s);
}

void AShoalHUD::ResultPanel(bool click)
{
    const auto &f = Scene.field;
    const bool won = f.result > 0;
    const float s = Scale, x = W * .5f;
    const float fade = FMath::Clamp((Scene.time - Scene.resultsAt) / .32, 0., 1.);
    const float y = H * .5f + 24 * s * FMath::Square(1 - fade);
    const FColor accent = won ? FColor(255, 207, 110) : FColor(255, 152, 104);
    const FColor white(234, 247, 238), mint(149, 219, 209);
    const FLinearColor brass = FLinearColor::FromSRGBColor(accent);
    DrawRect(FLinearColor(.002f, .009f, .019f, .52f * fade), 0, 0, W, H);
    DrawFinale();
    Panel(x, y, 248 * s, 276 * s);
    const bool record = won && Scene.personalBest;
    const float badgeY = y - (record ? 206 : 186) * s;
    const double age = Scene.time - Scene.finaleAt;
    for (int k = 0; k < 12; k++)
    {
        const double a = k * PI / 6 + Scene.time * .15;
        const float r = ((record ? 40 : 48) + 3 * sin(k + Scene.time * 3)) * s;
        const float gem = (1.8f + .85f * sin(k * 2. + Scene.time * 3)) * s;
        Plate(x + r * cos(a), badgeY + r * sin(a), gem, gem, gem, brass);
    }
    Emblem(EmblemIndex(won ? TEXT("Итоги") : TEXT("MineCount")), x, badgeY,
           ((record ? 57 : 68) + (won ? 5 * sin(fade * PI) : 19 * exp(-4 * age) * sin(16 * age))) * s);
    if (record)
    {
        const float ribbonY = y - 143 * s;
        Plate(x, ribbonY, 148 * s, 17 * s, 15 * s, brass);
        Plate(x, ribbonY, 145 * s, 15 * s, 14 * s, FLinearColor(.38f, .12f, .017f));
        for (int side : {-1, 1})
        {
            const float r = (4 + sin(age * 4)) * s;
            Plate(x + side * 125 * s, ribbonY, r, r, r, brass);
        }
        Label(TEXT("Новый рекорд!"), x, ribbonY, 20 * s, FColor(255, 240, 166), 228 * s);
    }
    Label(won ? TEXT("Поздравляем!") : TEXT("Подрыв"), x, y - 103 * s, 34 * s, accent, 400 * s);
    Label(FString::Printf(TEXT("%s   ·   %d × %d"),
                          *Languages.Translate(won ? TEXT("Поле очищено") : TEXT("Итоги")), f.width, f.height),
          x, y - 67 * s, 18 * s, mint, 390 * s);
    int found = 0;
    for (int i = 0; i < f.width * f.height; ++i)
        found += f.found(i);
    const int safe = f.width * f.height - f.mines;
    auto row = [&](int n, const TCHAR *title, const FString &value) {
        const float yy = y + (-24 + n * 38) * s;
        DrawLine(x - 181 * s, yy - 19 * s, x + 181 * s, yy - 19 * s, FLinearColor(.035f, .105f, .12f), s);
        Label(title, x - 58 * s, yy, 18 * s, white, 242 * s);
        Label(value, x + 124 * s, yy, 20 * s, accent, 111 * s);
    };
    row(0, TEXT("Время"), UShoalVoyage::Duration(FMath::RoundToInt(Elapsed * 1000)));
    row(1, TEXT("Открыто клеток"), FString::Printf(TEXT("%d / %d"), safe - f.remaining, safe));
    row(2, TEXT("Верно отмечено мин"), FString::Printf(TEXT("%d / %d"), found, f.mines));
    constexpr float buttonWidth = 350;
    if (Button(won ? TEXT("Новая игра") : TEXT("Попробовать снова"), x, y + 106 * s, buttonWidth, click, true))
    {
        Restart();
        return;
    }
    if (Button(TEXT("Посмотреть поле"), x, y + 160 * s, buttonWidth, click))
        Scene.resultsAt = -1;
    if (Button(TEXT("В меню"), x, y + 214 * s, buttonWidth, click))
    {
        Scene.resultsAt = -1;
        Page = Screen::Home;
    }
}
