// Настройки экрана настольной версии. Меняет размер окна и видеорежим
// через Unreal, возвращая прежнее изображение при отсутствии подтверждения.
#include "ShoalMode.h"
#include "Engine/Engine.h"
#include "Engine/GameViewportClient.h"
#include "TimerManager.h"
#include "GameFramework/GameUserSettings.h"
#include "Kismet/KismetSystemLibrary.h"

namespace
{
// Resize во время DrawHUD уничтожает текущий Canvas. Выполняем смену после завершения кадра.
void ApplyNextFrame(UWorld *world)
{
    world->GetTimerManager().SetTimerForNextTick(
        []() { GEngine->GetGameUserSettings()->ApplyResolutionSettings(false); });
}
TArray<FIntPoint> Sizes(int mode, FIntPoint desktop)
{
    TArray<FIntPoint> values;
    if (mode == EWindowMode::Fullscreen)
        UKismetSystemLibrary::GetSupportedFullscreenResolutions(values);
    if (mode == EWindowMode::Windowed)
    {
        for (auto size : {FIntPoint(800, 600), FIntPoint(1024, 576), FIntPoint(1152, 648), FIntPoint(1280, 720),
                          FIntPoint(1366, 768), FIntPoint(1440, 900), FIntPoint(1600, 900), FIntPoint(1920, 1080),
                          FIntPoint(2560, 1440), FIntPoint(3200, 1800), FIntPoint(3840, 2160)})
            if (size.X < desktop.X && size.Y + 48 < desktop.Y)
                values.AddUnique(size);
    }
    values.RemoveAll([](FIntPoint v) { return v.X < 800 || v.Y < 540; });
    if (values.IsEmpty() || mode != EWindowMode::Windowed)
        values.AddUnique(desktop);
    values.Sort([](FIntPoint a, FIntPoint b) { return a.X == b.X ? a.Y < b.Y : a.X < b.X; });
    return values;
}
} // namespace
void AShoalHUD::FinishDisplay(bool keep)
{
    auto *video = GEngine->GetGameUserSettings();
    if (!keep)
    {
        // При изменении окна движок может обновить LastConfirmed до нажатия кнопки.
        video->SetFullscreenMode(static_cast<EWindowMode::Type>(PreviousMode));
        video->SetScreenResolution(PreviousSize);
        ApplyNextFrame(GetWorld());
    }
    video->ConfirmVideoMode();
    video->SaveSettings();
    PendingMode = -1;
    ConfirmUntil = 0;
}
void AShoalHUD::VideoOptions(bool click)
{
    const float x = W / 2, y = H / 2 + Slide, s = Scale;
    const FColor white(236, 248, 244), gold(255, 207, 114);
#if PLATFORM_DESKTOP
    auto *video = GEngine->GetGameUserSettings();
    if (!video)
        return;
    if (ConfirmUntil > 0)
    {
        Label(TEXT("Сохранить режим экрана?"), x, y - 90 * s, 29 * s, gold);
        Label(FString::Printf(TEXT("%s  %d"), *Languages.Translate(TEXT("Возврат через")),
                              FMath::Max(0, FMath::CeilToInt32(ConfirmUntil - Scene.time))),
              x, y - 32 * s, 21 * s, white);
        bool keep = Button(TEXT("Сохранить"), x - 117 * s, y + 48 * s, 211, click, true);
        if (keep || Button(TEXT("Вернуть"), x + 117 * s, y + 48 * s, 211, click) || Scene.time >= ConfirmUntil)
            FinishDisplay(keep);
        return;
    }
    if (PendingMode < 0)
    {
        auto *viewport = GEngine->GameViewport ? GEngine->GameViewport->Viewport : nullptr;
        PendingMode = viewport ? int(viewport->GetWindowMode()) : int(video->GetFullscreenMode());
        PendingSize = viewport ? viewport->GetSizeXY() : video->GetScreenResolution();
    }
    auto row = [&](int yPos, const TCHAR *title, const FString &value, bool enabled) {
        float yy = y + yPos * s;
        Label(title, x - 148 * s, yy, 19 * s, white, 186 * s);
        Label(value, x + 98 * s, yy, 18 * s, gold, 174 * s);
        if (!enabled)
            return 0;
        int previous = Button(TEXT("<"), x - 19 * s, yy, 47, click);
        return int(Button(TEXT(">"), x + 215 * s, yy, 47, click)) - previous;
    };
    const TCHAR *modes[] = {TEXT("Полный экран"), TEXT("Без рамки"), TEXT("В окне")};
    int delta = row(-195, TEXT("Режим экрана"), modes[PendingMode], true);
    if (delta)
    {
        PendingMode = (PendingMode + delta + 3) % 3;
        auto sizes = Sizes(PendingMode, video->GetDesktopResolution());
        if (!sizes.Contains(PendingSize))
            PendingSize = sizes.Contains(FIntPoint(1280, 720)) ? FIntPoint(1280, 720) : sizes.Last();
    }
    delta = row(-145, TEXT("Разрешение"), FString::Printf(TEXT("%d × %d"), PendingSize.X, PendingSize.Y),
                PendingMode != EWindowMode::WindowedFullscreen);
    if (delta)
    {
        auto sizes = Sizes(PendingMode, video->GetDesktopResolution());
        sizes.AddUnique(PendingSize);
        PendingSize = sizes[(sizes.IndexOfByKey(PendingSize) + delta + sizes.Num()) % sizes.Num()];
    }
    if (Button(TEXT("Применить"), x + 120 * s, y + 234 * s, 214, click, true))
    {
        // Учитываем запуск с -windowed и смену режима через Alt+Enter при откате.
        auto *viewport = GEngine->GameViewport ? GEngine->GameViewport->Viewport : nullptr;
        PreviousMode = viewport ? int(viewport->GetWindowMode()) : int(video->GetFullscreenMode());
        PreviousSize = viewport ? viewport->GetSizeXY() : video->GetScreenResolution();
        video->SetFullscreenMode(static_cast<EWindowMode::Type>(PendingMode));
        video->SetScreenResolution(PendingSize);
        ApplyNextFrame(GetWorld());
        ConfirmUntil = Scene.time + 15;
    }
#else
    Label(TEXT("Размер экрана задаёт устройство"), x, y - 155 * s, 19 * s, white);
#endif
}
