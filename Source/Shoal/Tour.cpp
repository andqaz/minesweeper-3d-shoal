// Проверка меню, аудио и ракурсов в собранном приложении. Включается ключом -ShoalTour без записи результатов.
#include "ShoalMode.h"
#include "Lesson.h"
#include "Kismet/GameplayStatics.h"

// Прогонит каждую цель через экранную проекцию и обычную обработку клика.
void AShoalHUD::LessonTour()
{
    ButtonIndex = 0;
    Slide = 0;
    if (TourStep == 0 && Scene.time > .8)
    {
        FScreenshotRequest::RequestScreenshot(TEXT("LearnMenu.png"), false, false);
        TourStep++;
    }
    if (TourStep == 1 && Scene.time > 1.2)
    {
        if (FParse::Param(FCommandLine::Get(), TEXT("ShoalWinterLesson")))
            Scene.biome = Shoal::Biome::Winter;
        StartLesson();
        TourStep++;
    }
    if (BeforeLesson && LessonIndex < Shoal::LessonMoves && Scene.time > 3.1 + LessonIndex * 1.9)
    {
        auto &step = Shoal::Lesson[LessonIndex];
        PlayerOwner->ProjectWorldLocationToScreen(Scene.center(step.target), Pointer);
        int previous = LessonIndex;
        Interface(true, step.mark);
        if (LessonIndex == previous)
        {
            UE_LOG(LogTemp, Error, TEXT("Lesson target missed at %d"), previous);
            FPlatformMisc::RequestExit(false);
        }
    }
    else
        Interface(false, false);
    if (TourStep >= 2 && TourStep <= Shoal::LessonMoves + 2 && Scene.time > 2.84 + (TourStep - 2) * 1.9)
    {
        FScreenshotRequest::RequestScreenshot(FString::Printf(TEXT("Learn%d.png"), TourStep - 2), false, false);
        TourStep++;
    }
    if (Scene.time > 3.4 + Shoal::LessonMoves * 1.9)
    {
        if (Scene.field.result != 1)
            UE_LOG(LogTemp, Error, TEXT("Lesson did not finish"));
        LeaveLesson();
        FPlatformMisc::RequestExit(false);
    }
}

namespace
{
// Проверка формата SaveGame в памяти без доступа к пользовательскому слоту.
bool CheckScores()
{
    auto *profile = NewObject<UShoalVoyage>();
    for (int seconds : {19, 8, 46, 33, 22, 10})
        profile->Win(TEXT("A"), seconds);
    profile->Win(TEXT("B"), 64);
    profile->Limit = 90;
    profile->ThemeIndex = 3;
    profile->Columns = 14;
    profile->Rows = 12;
    profile->Bombs = 23;
    TArray<uint8> buffer;
    if (!UGameplayStatics::SaveGameToMemory(profile, buffer))
        return false;
    const auto *restored = Cast<UShoalVoyage>(UGameplayStatics::LoadGameFromMemory(buffer));
    return restored && restored->Limit == 90 && restored->ThemeIndex == 3 && restored->Columns == 14 &&
           restored->Rows == 12 && restored->Bombs == 23 && restored->Scores.Num() == 6 &&
           restored->Scores[0].Millis == 8000 && restored->Scores[4].Millis == 33000 &&
           restored->Scores[5].Layout == TEXT("B");
}
} // namespace
void AShoalHUD::Tour()
{
    if (Scene.time < 1.5 + TourStep * .86)
        return;
    auto capture = [](const TCHAR *name) { FScreenshotRequest::RequestScreenshot(name, false, false); };
    switch (TourStep++)
    {
    case 0:
        if (CheckScores())
        {
            UE_LOG(LogTemp, Display, TEXT("Shoal score roundtrip passed"));
        }
        else
        {
            UE_LOG(LogTemp, Error, TEXT("Shoal score roundtrip failed"));
        }
        capture(TEXT("Home.png"));
        break;
    case 1:
        Page = Screen::Graphics;
        break;
    case 2:
        capture(TEXT("Graphics.png"));
        break;
    case 3:
        Page = Screen::Controls;
        break;
    case 4:
        capture(TEXT("Controls.png"));
        break;
    case 5:
        Page = Screen::Field;
        break;
    case 6:
        capture(TEXT("Field.png"));
        break;
    case 7:
        Page = Screen::Scores;
        Category = -1;
        break;
    case 8:
        capture(TEXT("Scores.png"));
        break;
    case 9:
        Restart();
        Action(40, false);
        Orbit.targetYaw = 99;
        Orbit.targetZoom = 1.32;
        Orbit.targetPitch = -16;
        break;
    case 10:
        capture(TEXT("Orbit.png"));
        break;
    case 11:
        Orbit.targetYaw = 0;
        Orbit.targetZoom = 2.8;
        Orbit.focus = FVector(-110, -680, 0);
        break;
    case 12:
        capture(TEXT("Ship.png"));
        break;
    case 13:
        Orbit.focus = FVector(-455, 710, 0);
        Orbit.targetPitch = 19;
        Orbit.targetZoom = 3.68;
        break;
    case 14:
        capture(TEXT("Pier.png"));
        break;
    case 15:
        Scene.biome = Shoal::Biome::Desert;
        Orbit.targetZoom = 3.34;
        Orbit.targetPitch = -26;
        Orbit.focus = FVector(45, 731, 0);
        break;
    case 16:
        capture(TEXT("Caravan.png"));
        break;
    case 17:
        Page = Screen::Exit;
        break;
    case 18:
        capture(TEXT("Quit.png"));
        break;
    default:
        FPlatformMisc::RequestExit(false);
    }
}

// Использует настоящую партию, чтобы проверить вид миниатюр после затухания всей цепочки.
void AShoalHUD::MineTour()
{
    Scene.resultsAt = -1;
    if (!TourStep)
    {
        Restart();
        Scene.field.reset(9, 9, 10, 42);
        Action(0, false);
        // Для фиксированного поля рядом видны верный флаг, ошибка и воронка.
        Action(14, true);
        Action(5, true);
        Orbit.focus = Scene.center(6);
        Orbit.targetZoom = 1.8;
        TourStep++;
    }
    if (TourStep == 1 && Scene.time > 1.4 && !Scene.field.result)
        Action(6, false);
    if (TourStep == 1 && Scene.field.result && Orbit.targetZoom > 1 && Scene.time - Scene.blast > .36)
    {
        FScreenshotRequest::RequestScreenshot(TEXT("Shards.png"), false, false);
        Orbit.reset();
    }
    if (Scene.time < 7.2 + (TourStep - 1) * .96)
        return;
    const TCHAR *names[] = {TEXT("BayMine.png"), TEXT("FarmMine.png"), TEXT("WinterMine.png"),
                            TEXT("DunesMine.png")};
    int step = TourStep++ - 1;
    if (step == 0)
    {
        FScreenshotRequest::RequestScreenshot(TEXT("BayField.png"), false, false);
        return;
    }
    if (step > 8)
    {
        FPlatformMisc::RequestExit(false);
        return;
    }
    int which = (step - 1) / 2;
    if (step % 2)
    {
        Scene.biome = static_cast<Shoal::Biome>(which);
        Orbit.focus = Scene.center(Scene.field.hit);
        Orbit.targetZoom = 3.7;
        Orbit.targetPitch = -24;
        Orbit.targetYaw = 11;
    }
    else
        FScreenshotRequest::RequestScreenshot(names[which], false, false);
}

// Сравнение полотнищ и фронтов расчистки на фиксированном поле без сохранения настроек.
void AShoalHUD::WindTour()
{
    if (!TourStep)
    {
        Restart();
        Scene.field.reset(9, 9, 10, 42);
        Action(40, true);
        Action(38, true);
        Action(24, true);
        Orbit.targetZoom = 2.3;
        Orbit.targetPitch = -6;
        TourStep = 1;
    }
    double t = Scene.time;
    auto shot = [](const TCHAR *name) { FScreenshotRequest::RequestScreenshot(name, false, false); };
    if (TourStep == 1 && t > 1.8)
    {
        shot(TEXT("PirateFlag.png"));
        TourStep++;
    }
    if (TourStep == 2 && t > 2.1)
    {
        Action(40, true);
        Orbit.reset();
        TourStep++;
    }
    if (TourStep == 3 && t > 2.8)
    {
        Action(40, false);
        TourStep++;
    }
    if (TourStep == 4 && t > 3.45)
    {
        shot(TEXT("Cargo.png"));
        TourStep++;
    }
    if (TourStep == 5 && t > 4.75)
    {
        shot(TEXT("Afloat.png"));
        TourStep++;
    }
    if (TourStep == 6 && t > 5.1)
    {
        for (int i = 0; i < 81; i++)
            if (Scene.field.cells[i].mine && !Scene.field.cells[i].flag)
            {
                Action(i, false);
                break;
            }
        TourStep++;
    }
    if (TourStep == 7 && t > 9.9)
    {
        shot(TEXT("PierDamage.png"));
        TourStep++;
    }
    const TCHAR *flags[] = {TEXT("FarmFlag.png"), TEXT("FrostFlag.png"), TEXT("AnkhFlag.png")};
    const TCHAR *clear[] = {TEXT("Pasture.png"), TEXT("SnowWind.png"), TEXT("SandWind.png")};
    for (int j = 0; j < 3; j++)
    {
        double start = 10.1 + j * 3.2;
        int step = 8 + 4 * j;
        if (TourStep == step && t > start)
        {
            Scene.biome = static_cast<Shoal::Biome>(j + 1);
            Restart();
            Scene.field.reset(9, 9, 10, 42);
            Action(41, true);
            Action(38, true);
            Orbit.targetZoom = 2.7;
            TourStep++;
        }
        if (TourStep == step + 1 && t > start + 1.)
        {
            shot(flags[j]);
            TourStep++;
        }
        if (TourStep == step + 2 && t > start + 1.4)
        {
            Action(40, false);
            TourStep++;
        }
        if (TourStep == step + 3 && t > start + 1.77)
        {
            shot(clear[j]);
            TourStep++;
        }
    }
    if (t > 19.6 && TourStep == 20)
    {
        shot(TEXT("Tablets.png"));
        TourStep++;
    }
    if (t > 20.3)
        FPlatformMisc::RequestExit(false);
}

// Проверка разделов настроек, временного изменения разрешения и переходов музыки.
// Запускать с -ShoalSettings и отдельным каталогом пользовательских данных.
void AShoalHUD::SettingsTour()
{
    ButtonIndex = 0;
    Slide = 0;
    PageTime = -1;
    auto point = [&](int x, int y) {
        Pointer = FVector2D(W * .5 + x * Scale, H * .5 + y * Scale);
        Interface(true, false);
    };
    if (Scene.time < 1.2 + TourStep * 1.15)
    {
        Interface(false, false);
        return;
    }
    auto shot = [this](const TCHAR *name) {
        Interface(false, false);
        FScreenshotRequest::RequestScreenshot(name, false, false);
    };
    switch (TourStep++)
    {
    case 0:
        shot(TEXT("Home.png"));
        break;
    case 1:
        Page = Screen::Settings;
        break;
    case 2:
        shot(TEXT("Settings.png"));
        break;
    case 3:
        point(0, 32);
        break;
    case 4:
        shot(TEXT("Audio.png"));
        break;
    case 5:
        Back();
        break;
    case 6:
        point(0, -32);
        break;
    case 7:
        shot(TEXT("Video.png"));
        break;
    case 8:
        PendingMode = 2;
        PendingSize = FIntPoint(1024, 576);
        point(120, 234);
        break;
    case 9:
        shot(TEXT("Confirm.png"));
        break;
    case 10:
        point(-117, 48);
        break;
    case 11:
        PendingMode = 2;
        PendingSize = FIntPoint(800, 600);
        point(120, 234);
        break;
    case 12:
        point(117, 48);
        break;
    case 13:
        if (W != 1024 || H != 576 || ConfirmUntil > 0)
            UE_LOG(LogTemp, Error, TEXT("Display rollback failed (%.0fx%.0f)"), W, H);
        shot(TEXT("Restored.png"));
        break;
    case 14:
        Restart();
        break;
    case 15:
        Restart();
        break;
    case 16:
        Page = Screen::Home;
        break;
    case 17:
        Page = Screen::Play;
        break;
    case 18:
        Scene.biome = Shoal::Biome::Meadow;
        break;
    case 19:
        Scene.biome = Shoal::Biome::Winter;
        break;
    case 20:
        Scene.biome = Shoal::Biome::Desert;
        break;
    default:
        FPlatformMisc::RequestExit(false);
    }
}

// Проверяет начальный экран и все системы письма в сборке с отдельным профилем.
void AShoalHUD::LocaleTour()
{
    // Расширенный прогон снимает по одному кадру каждого окна для каждого перевода.
    if (FParse::Param(FCommandLine::Get(), TEXT("ShoalPanels")))
    {
        static constexpr Screen pages[] = {Screen::Home,   Screen::Settings, Screen::Graphics,
                                           Screen::Audio,  Screen::Field,    Screen::Controls,
                                           Screen::Scores, Screen::Exit,     Screen::Language};
        constexpr int count = UE_ARRAY_COUNT(pages);
        if (TourStep >= count * Languages.Codes.Num())
        {
            FPlatformMisc::RequestExit(false);
            return;
        }
        Languages.Current = TourStep / count;
        FirstLanguage = false;
        Page = pages[TourStep % count];
        Slide = 0;
        PageTime = -2;
        ButtonIndex = 0;
        Pointer = FVector2D(-1, -1);
        Interface(false, false);
        if (Scene.time > 1 && !FScreenshotRequest::IsScreenshotRequested())
        {
            FScreenshotRequest::RequestScreenshot(
                FString::Printf(TEXT("Panel%d-%s.png"), TourStep % count, *Languages.Codes[Languages.Current]),
                false, false);
            ++TourStep;
        }
        return;
    }
    Slide = 0;
    PageTime = -2;
    ButtonIndex = 0;
    Interface(false, false);
    if (Scene.time < 1.2 + TourStep * .55)
        return;
    if (TourStep == 0)
    {
        FScreenshotRequest::RequestScreenshot(TEXT("Languages.png"), false, false);
        // Тест записи разрешён только в изолированном каталоге тестовой сборки.
        FString dir;
        if (FirstLanguage && FParse::Value(FCommandLine::Get(), TEXT("UserDir="), dir) &&
            dir.EndsWith(TEXT("LocaleCheck")))
        {
            const int index = Languages.Codes.IndexOfByKey(TEXT("kk"));
            Pointer = FVector2D(W / 2 + (index % 3 - 1) * 178 * Scale, H / 2 + (-146 + index / 3 * 53) * Scale);
            ButtonIndex = 0;
            LanguageMenu(true);
            if (Page != Screen::Home || UShoalVoyage::Open(this)->Language != TEXT("kk"))
            {
                UE_LOG(LogTemp, Error, TEXT("Language selection failed"));
            }
            else
            {
                UE_LOG(LogTemp, Display, TEXT("Language selection and save passed"));
            }
        }
        Page = Screen::Home;
        FirstLanguage = false;
    }
    else if (TourStep <= Languages.Codes.Num())
    {
        if (TourStep > 1)
            FScreenshotRequest::RequestScreenshot(
                TEXT("Menu-") + Languages.Codes[Languages.Current] + TEXT(".png"), false, false);
        Languages.Current = TourStep - 1;
    }
    else
    {
        FScreenshotRequest::RequestScreenshot(TEXT("Menu-") + Languages.Codes[Languages.Current] + TEXT(".png"),
                                              false, false);
        if (TourStep > Languages.Codes.Num() + 1)
            FPlatformMisc::RequestExit(false);
    }
    TourStep++;
}
