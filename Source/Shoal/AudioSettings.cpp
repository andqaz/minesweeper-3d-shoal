// Панель микшера Shoal. Уровни музыки, эффектов и фоновых петель
// применяются во время игры и сохраняются вместе с профилем.
#include "ShoalMode.h"
#include "Components/AudioComponent.h"

void AShoalHUD::AudioSettings(bool click)
{
    const float x = W / 2, y = H / 2 + Slide, s = Scale;
    FColor gold(255, 207, 116), white(235, 248, 237);
    Label(TEXT("Звук и музыка"), x, y - 224 * s, 34 * s, gold);
    bool changed = false;
    auto slider = [&](int row, const TCHAR *name, int32 &value) {
        const float yy = y + (-114 + row * 105) * s;
        const int previous = value;
        Label(name, x - 103 * s, yy - 39 * s, 21 * s, white, 268 * s);
        Label(FString::Printf(TEXT("%d %%"), value), x + 158 * s, yy - 39 * s, 20 * s, gold);
        if (Button(TEXT("−"), x - 218 * s, yy, 46, click))
            value = FMath::Max(0, value - 5);
        if (Button(TEXT("+"), x + 218 * s, yy, 46, click))
            value = FMath::Min(100, value + 5);
        const bool drag = Pressed && abs(Start.X - x) <= 185 * s && abs(Start.Y - yy) <= 23 * s;
        if (drag || (click && abs(Pointer.X - x) <= 185 * s && abs(Pointer.Y - yy) <= 23 * s))
            value = FMath::Clamp(FMath::RoundToInt(50 + (Pointer.X - x) / (3.6 * s)), 0, 100);
        DrawRect(FLinearColor(.02f, .11f, .14f), x - 180 * s, yy - 4 * s, 360 * s, 8 * s);
        DrawRect(FLinearColor(.12f, .65f, .58f), x - 180 * s, yy - 4 * s, 3.6f * value * s, 8 * s);
        Plate(x + (3.6f * value - 180) * s, yy, 9 * s, 13 * s, 4 * s, FLinearColor(1, .65f, .18f));
        changed |= value != previous;
    };
    slider(0, TEXT("Музыка"), Profile->MusicVolume);
    slider(1, TEXT("Эффекты"), Profile->EffectsVolume);
    slider(2, TEXT("Окружение"), Profile->EnvironmentVolume);
    if (changed)
    {
        if (Ambience)
            Ambience->SetVolumeMultiplier(Profile->EnvironmentVolume * .01f);
        MixerDirty = true;
    }
    Label(Saved ? TEXT("Перетащите ползунок или нажмите на шкалу") : TEXT("Ошибка сохранения"), x, y + 173 * s,
          17 * s, white, 470 * s);
}
