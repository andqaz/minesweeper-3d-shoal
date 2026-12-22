// Атлас эмблем для игрового HUD. Ключи совпадают с исходными подписями словаря,
// поэтому смена языка и порядок кнопок не меняют назначение пиктограмм.
#include "ShoalMode.h"
#include "Engine/Texture2D.h"
#include "Kismet/KismetRenderingLibrary.h"

int32 AShoalHUD::EmblemIndex(const FString &key)
{
    static const TMap<FString, int32> indices = {
        {TEXT("Продолжить"), 0},
        {TEXT("Играть"), 0},
        {TEXT("Новая игра"), 1},
        {TEXT("Флаг"), 1},
        {TEXT("Обучение"), 2},
        {TEXT("Таблица рекордов"), 3},
        {TEXT("Настройки"), 4},
        {TEXT("Выход"), 5},
        {TEXT("Выйти"), 5},
        {TEXT("Графика"), 6},
        {TEXT("Звук и музыка"), 7},
        {TEXT("Управление"), 8},
        {TEXT("Язык"), 9},
        {TEXT("Назад"), 10},
        {TEXT("Вернуть"), 10},
        {TEXT("Применить"), 11},
        {TEXT("Сохранить"), 11},
        {TEXT("<"), 12},
        {TEXT(">"), 13},
        {TEXT("−"), 14},
        {TEXT("+"), 15},
        {TEXT("Итоги"), 3},
        {TEXT("Попробовать снова"), 27},
        {TEXT("Посмотреть поле"), 6},
        {TEXT("Clock"), 16},
        {TEXT("MineCount"), 29},
        {TEXT("Бухта"), 22},
        {TEXT("Пирс"), 22},
        {TEXT("Ферма"), 23},
        {TEXT("Зима"), 24},
        {TEXT("Египет"), 25},
        {TEXT("Степь"), 30},
        {TEXT("Меню"), 26},
        {TEXT("В меню"), 26},
        {TEXT("Заново"), 27},
        {TEXT("Сначала"), 27},
        {TEXT("Отмена"), 28},
    };
    const auto *index = indices.Find(key);
    return index ? *index : INDEX_NONE;
}

void AShoalHUD::Emblem(int32 index, float x, float y, float size)
{
    if (index == INDEX_NONE)
        return;
    if (index == 30)
    {
        // Шанырак читается даже на компактной кнопке выбора поля.
        const float r = size * .42f;
        const FLinearColor gold(1.f, .62f, .084f);
        for (int i = 0; i < 24; ++i)
        {
            const float a = i * PI / 12, b = (i + 1) * PI / 12;
            DrawLine(x, y, x + cos(a) * r, y + sin(a) * r, FLinearColor(.002f, .29f, .36f), size * .15f);
            DrawLine(x + cos(a) * r, y + sin(a) * r, x + cos(b) * r, y + sin(b) * r, gold, size * .074f);
        }
        for (int i : {-1, 0, 1})
        {
            float d = i * r * .32f;
            DrawLine(x + d, y - r * .91f, x + d, y + r * .91f, gold, size * .056f);
            DrawLine(x - r * .91f, y + d, x + r * .91f, y + d, gold, size * .056f);
        }
        return;
    }
    if (!EmblemsLoaded)
    {
        EmblemsLoaded = true;
        const auto path = FPaths::ProjectContentDir() / TEXT("Interface/emblems.png");
        Emblems = UKismetRenderingLibrary::ImportFileAsTexture2D(this, path);
        if (!Emblems)
        {
            UE_LOG(LogTemp, Warning, TEXT("Missing menu emblems: %s"), *path);
        }
    }
    if (!Emblems)
        return;
    constexpr int columns = 6, rows = 5;
    DrawTexture(Emblems, x - size * .5f, y - size * .5f, size, size, float(index % columns) / columns,
                float(index / columns) / rows, 1.f / columns, 1.f / rows);
}
