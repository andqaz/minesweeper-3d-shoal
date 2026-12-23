// Отображение настроек графики и раздельных таблиц результатов по конфигурациям поля.
#include "ShoalMode.h"
#include "TimerManager.h"

void AShoalHUD::SavePreferences()
{
    if (Profile->Columns == Columns && Profile->Rows == Rows && Profile->Bombs == Bombs &&
        Profile->ThemeIndex == int(Scene.biome))
        return;
    for (const TCHAR *test : {TEXT("ShoalSmoke"), TEXT("ShoalTour"), TEXT("ShoalMines"), TEXT("ShoalWind")})
        if (FParse::Param(FCommandLine::Get(), test))
            return;
    Profile->Columns = Columns;
    Profile->Rows = Rows;
    Profile->Bombs = Bombs;
    Profile->ThemeIndex = int(Scene.biome);
    Saved = Profile->Store();
}
void AShoalHUD::Graphics(bool click)
{
    const float x = W / 2, y = H / 2 + Slide, s = Scale;
    const FColor white(235, 248, 237), gold(255, 207, 116);
    Label(TEXT("Графика"), x, y - 249 * s, 34 * s, gold);
    const bool confirming = ConfirmUntil > 0;
    VideoOptions(click);
    if (confirming || ConfirmUntil > 0)
        return;
    bool change = false;
    auto choice = [&](int i, const TCHAR *name, const FString &value) {
        float row = y + (-95 + i * 50) * s;
        Label(name, x - 148 * s, row, 19 * s, white, 186 * s);
        Label(value, x + 98 * s, row, 19 * s, gold, 175 * s);
        int step = int(Button(TEXT("+"), x + 215 * s, row, 47, click)) -
                   int(Button(TEXT("−"), x - 19 * s, row, 47, click));
        if (step != 0)
            change = true;
        return step;
    };
    const TCHAR *levels[] = {TEXT("Низкое"), TEXT("Среднее"), TEXT("Высокое"), TEXT("Ультра")};
    auto &p = *Profile;
    const FString quality =
        p.AutoGraphics ? Languages.Translate(TEXT("Авто")) + TEXT(" · ") + Languages.Translate(levels[p.Detail])
                       : FString(levels[p.Detail]);
    int delta = choice(0, TEXT("Качество"), quality);
    if (delta)
    {
        const int next = p.AutoGraphics ? (delta > 0 ? 0 : 3) : p.Detail + delta;
        if (PLATFORM_DESKTOP && (next < 0 || next > 3))
        {
            // Тест GPU запускается до следующего кадра, вне отрисовки Canvas.
            GetWorld()->GetTimerManager().SetTimerForNextTick(FTimerDelegate::CreateWeakLambda(this, [this]() {
                if (Profile->DetectGraphics())
                {
                    Profile->Apply();
                    Scene.lightweight = Profile->Detail < 2;
                    Saved = Profile->Store();
                }
            }));
            return;
        }
        p.AutoGraphics = false;
        p.Detail = FMath::Clamp(next, 0, 3);
    }
    delta = choice(1, TEXT("Тени"), p.Shadows ? levels[p.Shadows] : TEXT("Выкл."));
    if (delta)
        p.AutoGraphics = false;
    p.Shadows = FMath::Clamp(p.Shadows + delta, 0, 3);
    delta = choice(2, TEXT("Масштаб рендера"), FString::Printf(TEXT("%d %%"), p.Resolution));
    if (delta)
        p.AutoGraphics = false;
    p.Resolution = FMath::Clamp(p.Resolution + delta * 10, 60, 100);
    delta = choice(3, TEXT("Кадров в секунду"), p.Limit ? FString::FromInt(p.Limit) : TEXT("Без лимита"));
    if (delta)
    {
        const TArray<int> limits = {30, 60, 90, 120, 144, 0};
        int index = limits.IndexOfByKey(p.Limit);
        p.Limit = limits[FMath::Clamp(index + delta, 0, limits.Num() - 1)];
    }
    if (choice(4, TEXT("Вертик. синхр."), p.Sync ? TEXT("Вкл.") : TEXT("Выкл.")))
        p.Sync = !p.Sync;
    if (choice(5, TEXT("Тряска камеры"), p.Shake ? TEXT("Вкл.") : TEXT("Выкл.")))
        p.Shake = !p.Shake;
    if (change)
    {
        p.Apply();
        Scene.lightweight = p.Detail < 2;
        Saved = p.Store();
    }
    Label(Saved ? TEXT("Качество и эффекты меняются сразу") : TEXT("Ошибка сохранения"), x, y + 196 * s, 17 * s,
          white, 470 * s);
}

void AShoalHUD::Records(bool click)
{
    const float x = W / 2, y = H / 2 + Slide, s = Scale;
    const FColor white(235, 248, 237), gold(255, 207, 116);
    Label(TEXT("Таблица рекордов"), x, y - 239 * s, 33 * s, gold);
    TArray<FString> layouts = {UShoalVoyage::Key(9, 9, 10), UShoalVoyage::Key(16, 16, 40),
                               UShoalVoyage::Key(30, 16, 99)};
    auto &f = Scene.field;
    FString current = UShoalVoyage::Key(f.width, f.height, f.mines);
    layouts.AddUnique(current);
    for (const auto &row : Profile->Scores)
        layouts.AddUnique(row.Layout);
    if (Category < 0)
        Category = layouts.IndexOfByKey(current);
    if (Button(TEXT("<"), x - 201 * s, y - 168 * s, 60, click))
        Category--;
    if (Button(TEXT(">"), x + 201 * s, y - 168 * s, 60, click))
        Category++;
    Category = (Category + layouts.Num()) % layouts.Num();
    Label(layouts[Category].Replace(TEXT(" мин"), *(FString(TEXT(" ")) + Languages.Translate(TEXT("Мин")))), x,
          y - 168 * s, 22 * s, white, 316 * s);
    Label(TEXT("Место"), x - 168 * s, y - 99 * s, 17 * s, gold, 142 * s);
    Label(TEXT("Дата"), x, y - 99 * s, 17 * s, gold, 142 * s);
    Label(TEXT("Время"), x + 158 * s, y - 99 * s, 17 * s, gold, 142 * s);
    int n = 0;
    for (const auto &row : Profile->Scores)
    {
        if (row.Layout != layouts[Category] || n == 5)
            continue;
        float yy = y + (-50 + 49 * n) * s;
        n++;
        Label(FString::FromInt(n), x - 168 * s, yy, 22 * s, white);
        Label(row.Day, x, yy, 20 * s, white);
        Label(UShoalVoyage::Duration(row.Millis), x + 158 * s, yy, 21 * s, n == 1 ? gold : white);
    }
    if (!n)
        Label(TEXT("На этом поле пока нет побед"), x, y + 39 * s, 20 * s, white);
}
