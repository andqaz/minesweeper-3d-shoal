// Навигация, основное меню и справка. Рисует элементы поверх действующей 3D-сцены.
#include "ShoalMode.h"
#include "Kismet/KismetSystemLibrary.h"

namespace
{
const FColor Ivory(241, 245, 231), Gold(255, 204, 117), Mint(131, 208, 196);
}
void AShoalHUD::Compass(float x, float y, float r)
{
    for (int i = 0; i < 48; ++i)
    {
        double a = i * PI / 24;
        double length = i % 12 == 0 ? .36 : i % 6 == 0 ? .65 : .92;
        DrawLine(x + r * cos(a), y + r * sin(a), x + r * length * cos(a), y + r * length * sin(a),
                 FLinearColor(.98f, .62f, .22f), Scale * 1.3f);
    }
    for (int sign : {1, -1})
    {
        double angle = .47 + .18 * sin(Scene.time * 1.6) + 1.6 * Slide / (Scale * 42);
        float dx = sign * r * .84 * sin(angle), dy = -sign * r * .84 * cos(angle);
        DrawLine(x - dx * .32, y + dy * .18, x + dx, y + dy, FLinearColor(.96f, .55f, .15f), Scale * 2);
        DrawLine(x + dx * .32, y - dy * .18, x + dx, y + dy, FLinearColor(.96f, .55f, .15f), Scale * 2);
    }
}
void AShoalHUD::MenuPage(bool click)
{
    float s = Scale, x = W / 2, y = H / 2 + Slide;
    if (Page == Screen::Language)
    {
        LanguageMenu(click);
        return;
    }
    bool home = Page == Screen::Home;
    if (home && W <= H * 1.56)
        y -= 24 * s;
    if (home && W > H * 1.56)
        x = 268 * s;
    DrawRect(FLinearColor(.001f, .009f, .017f, home ? .22f : .56f), 0, 0, W, H);
    float half = (home ? 221 : 275) * s;
    Panel(x, y, half, 285 * s);
    auto button = [&](const TCHAR *name, int offset, bool primary = false) {
        return Button(name, x, y + offset * s, 350, click, primary);
    };
    if (home)
    {
        constexpr auto copyright = TEXT("Copyright (C) 2026, Andrey Komarov. All Right Reserved.");
        const float right = W - 16 * s;
        Label(Languages.Translate(TEXT("Версия")) + TEXT(" ") + Version, right, H - 33 * s, 13 * s, Gold, 380 * s,
              LabelStyle::Credits);
        Label(copyright, right, H - 17 * s, 12 * s, Ivory, 380 * s, LabelStyle::Credits);
        Compass(x, y - 235 * s, 27 * s);
        Label(TEXT("S H O A L"), x, y - 173 * s, 58 * s, Gold);
        Label(Languages.Translate(TEXT("Сапёр")) + TEXT("  /  3D"), x, y - 127 * s, 16 * s, Mint, 152 * s);
        for (int side : {1, -1})
        {
            DrawLine(x + side * 86 * s, y - 127 * s, x + side * 158 * s, y - 127 * s,
                     FLinearColor(.35f, .22f, .076f), s);
            Plate(x + side * 86 * s, y - 127 * s, 3 * s, 3 * s, 3 * s, FLinearColor(.94f, .61f, .22f));
        }
        int top = HasMatch ? -69 : -56;
        if (HasMatch && button(TEXT("Продолжить"), top, true))
            Page = Screen::Play;
        top += HasMatch ? 53 : 0;
        if (button(TEXT("Новая игра"), top, !HasMatch))
            Page = Screen::Field;
        if (button(TEXT("Обучение"), top + 53))
        {
            StartLesson();
            return;
        }
        if (button(TEXT("Таблица рекордов"), top + 106))
        {
            Page = Screen::Scores;
            Category = -1;
        }
        if (button(TEXT("Настройки"), top + 159))
            Page = Screen::Settings;
        if (button(TEXT("Выход"), top + 212))
            Page = Screen::Exit;
        if (!HasMatch)
        {
            const TCHAR *titles[] = {TEXT("Бухта"), TEXT("Ферма"), TEXT("Зима"), TEXT("Египет"), TEXT("Степь")};
            for (int i = 0; i < UE_ARRAY_COUNT(titles); i++)
            {
                auto biome = static_cast<Shoal::Biome>(i);
                float bx = x + (i - 2.f) * 80 * s;
                float by = y + 239 * s;
                bool selected = Scene.biome == biome;
                bool hover = abs(Pointer.X - bx) < 39 * s && abs(Pointer.Y - by + 12 * s) < 32 * s;
                if (hover && click)
                    Scene.biome = biome;
                Emblem(EmblemIndex(titles[i]), bx, by - 27 * s, (hover || selected ? 32 : 28) * s);
                Label(titles[i], bx, by, 16 * s, selected || hover ? Gold : Mint, 76 * s);
                if (selected || hover)
                    DrawLine(bx - 26 * s, by + 15 * s, bx + 26 * s, by + 15 * s, FLinearColor(.88f, .45f, .16f),
                             s * 1.6f);
            }
        }
        return;
    }
    if (Page == Screen::Exit)
    {
        Compass(x, y - 144 * s, 44 * s);
        Label(TEXT("Выйти из игры?"), x, y - 51 * s, 33 * s, Gold);
        Label(TEXT("Рекорды и настройки сохранятся"), x, y - 5 * s, 19 * s, Ivory, 466 * s);
        if (button(TEXT("Выйти"), 78, true))
            UKismetSystemLibrary::QuitGame(this, PlayerOwner, EQuitPreference::Quit, false);
        if (button(TEXT("Отмена"), 135))
            Page = FirstLanguage ? Screen::Language : Screen::Home;
        return;
    }
    if (Page == Screen::Settings)
    {
        Compass(x, y - 183 * s, 40 * s);
        Label(TEXT("Настройки"), x, y - 111 * s, 36 * s, Gold);
        if (button(TEXT("Графика"), -32))
        {
            Page = Screen::Graphics;
            PendingMode = -1;
        }
        if (button(TEXT("Звук и музыка"), 32))
            Page = Screen::Audio;
        if (button(TEXT("Управление"), 96))
            Page = Screen::Controls;
        if (button(TEXT("Язык"), 160))
            Page = Screen::Language;
        if (button(TEXT("Назад"), 234))
            Page = Screen::Home;
        return;
    }
    if (Page == Screen::Graphics)
    {
        bool confirming = ConfirmUntil > 0;
        Graphics(click);
        if (confirming || ConfirmUntil > 0)
            return;
#if PLATFORM_DESKTOP
        if (Button(TEXT("Назад"), x - 120 * s, y + 234 * s, 214, click))
            Back();
        return;
#endif
    }
    else if (Page == Screen::Audio)
        AudioSettings(click);
    else if (Page == Screen::Scores)
        Records(click);
    else
    {
        Label(TEXT("Управление"), x, y - 232 * s, 34 * s, Gold);
        auto row = [&](int i, const TCHAR *key, const TCHAR *action) {
            float yy = y + (-164 + i * 42) * s;
            Label(key, x - 125 * s, yy, 18 * s, Mint, 226 * s);
            Label(action, x + 125 * s, yy, 18 * s, Ivory, 226 * s);
        };
        row(0, TEXT("ЛКМ / касание"), TEXT("Открыть клетку"));
        row(1, TEXT("ПКМ / удержание"), TEXT("Поставить флаг"));
        row(2, TEXT("ЛКМ по цифре"), TEXT("Открыть соседей"));
        row(3, TEXT("Колесо"), TEXT("Изменить масштаб"));
        row(4, TEXT("Тянуть ЛКМ"), TEXT("Вращать камеру"));
        row(5, TEXT("Тянуть колесом / WASD"), TEXT("Сдвинуть камеру"));
        row(6, TEXT("F / Home"), TEXT("Вернуть ракурс"));
        row(7, TEXT("R"), TEXT("Начать заново"));
        row(8, TEXT("Esc"), TEXT("Пауза / назад"));
    }
    if (button(TEXT("Назад"), 234))
        Back();
}
