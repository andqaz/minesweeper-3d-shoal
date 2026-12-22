// Снимает семь сцен из запущенной Windows-игры для локализованных страниц Store.
// Состояние поля создаётся штатными ходами. Во время смены языка часы сцены остановлены.
#include "ShoalMode.h"
#include "Lesson.h"

namespace
{
struct GalleryScene
{
    const TCHAR *name;
    Shoal::Biome theme;
    unsigned seed;
    double yaw, pitch, zoom;
};
constexpr GalleryScene Gallery[] = {
    {TEXT("01-bay"), Shoal::Biome::Sea, 24, -10, 7, 1.12},
    {TEXT("02-farm"), Shoal::Biome::Meadow, 36, 14, 3, 1.1},
    {TEXT("03-winter"), Shoal::Biome::Winter, 49, -9, 9, 1.12},
    {TEXT("04-egypt"), Shoal::Biome::Desert, 22, 13, 4, 1.1},
    {TEXT("05-lesson"), Shoal::Biome::Winter, 8, 0, 0, 1},
    {TEXT("06-blast"), Shoal::Biome::Sea, 30, 6, -9, 1.13},
    {TEXT("07-menu"), Shoal::Biome::Sea, 42, 0, 0, 1},
};
constexpr GalleryScene SteppeViews[] = {
    {TEXT("Steppe"), Shoal::Biome::Steppe, 24, 0, 0, 1},
    {TEXT("Pasture"), Shoal::Biome::Steppe, 24, -12, -27, .88},
    {TEXT("Carvings"), Shoal::Biome::Steppe, 24, 0, 12, 2.45},
    {TEXT("Herd"), Shoal::Biome::Steppe, 24, -16, -26, 2.62},
    {TEXT("Yurts"), Shoal::Biome::Steppe, 24, 7, -18, 1.52},
    {TEXT("SteppeMenu"), Shoal::Biome::Steppe, 24, 0, 0, 1},
    {TEXT("SteppeField"), Shoal::Biome::Steppe, 24, 0, 0, 1},
    {TEXT("Wide"), Shoal::Biome::Steppe, 24, 0, 0, 1},
    {TEXT("Tall"), Shoal::Biome::Steppe, 24, 0, 0, 1},
    {TEXT("Altybakan"), Shoal::Biome::Steppe, 24, -42, -28, 3.08},
    {TEXT("SwingReturn"), Shoal::Biome::Steppe, 24, -42, -28, 3.08},
    {TEXT("Shanyrak"), Shoal::Biome::Steppe, 24, -56, -24, 3.45},
};
} // namespace

void AShoalHUD::GalleryFrame()
{
    const bool steppe = FParse::Param(FCommandLine::Get(), TEXT("ShoalSteppe"));
    const int count = steppe ? 1 : Languages.Codes.Num();
    const int n = TourStep / count;
    if (n >= int(steppe ? UE_ARRAY_COUNT(SteppeViews) : UE_ARRAY_COUNT(Gallery)))
    {
        FPlatformMisc::RequestExit(false);
        return;
    }
    const auto &shot = steppe ? SteppeViews[n] : Gallery[n];
    if (GalleryStart < 0)
    {
        if (BeforeLesson)
            LeaveLesson();
        Scene.biome = shot.theme;
        Columns = steppe && n == 7 ? 40 : steppe && n == 8 ? 5 : 9;
        Rows = steppe && n == 7 ? 5 : steppe && n == 8 ? 30 : 9;
        Bombs = 10;
        Restart();
        Scene.field.reset(Columns, Rows, 10, shot.seed);
        if (steppe && (n == 5 || n == 6))
        {
            Page = n == 5 ? Screen::Home : Screen::Field;
            HasMatch = false;
        }
        else if (n == 6)
        {
            Page = Screen::Home;
            HasMatch = false;
        }
        else if (!steppe && n == 4)
        {
            StartLesson();
            Action(Shoal::Lesson[0].target, false);
            LessonIndex = 1;
        }
        else
        {
            Action(40, false);
            int marks = 0;
            for (int i = 0; i < 81 && marks < 3; ++i)
                if (Scene.field.cells[i].mine && i > 8 && i < 72)
                {
                    Action(i, true);
                    ++marks;
                }
        }
        if (steppe && n == 3)
            Orbit.focus = FVector(-145, -771, 22);
        if (steppe && n == 4)
            Orbit.focus = FVector(295, -716, 0);
        if (steppe && (n == 9 || n == 10))
            Orbit.focus = FVector(165, -1122, 134);
        if (steppe && n == 11)
            Orbit.focus = FVector(235, -784, 58);
        Orbit.yaw = Orbit.targetYaw = shot.yaw;
        Orbit.pitch = Orbit.targetPitch = shot.pitch;
        Orbit.zoom = Orbit.targetZoom = shot.zoom;
        GalleryStart = Scene.time;
    }
    const double age = Scene.time - GalleryStart;
    if (!steppe && n == 5 && age > 2.2 && !Scene.field.result)
    {
        for (int i = 80; i >= 0; --i)
            if (Scene.field.cells[i].mine && !Scene.field.cells[i].flag && i % 9 > 1 && i % 9 < 8)
            {
                Action(i, false);
                break;
            }
    }
    Languages.Current = steppe ? Languages.Codes.IndexOfByKey(FString(TEXT("ru"))) : TourStep % count;
    Pointer = FVector2D(-1, -1);
    ButtonIndex = 0;
    Slide = 0;
    PageTime = -1;
    Interface(false, false);
    const double hold = steppe && n == 10 ? 1.35 : 2.5;
    if (age < hold || (!steppe && n == 5 && Scene.time - Scene.blast < .28) ||
        FScreenshotRequest::IsScreenshotRequested())
        return;
    FScreenshotRequest::RequestScreenshot(
        FString::Printf(TEXT("%s-%s.png"), *Languages.Codes[Languages.Current], shot.name), false, false);
    ++TourStep;
    if (TourStep % count == 0)
        GalleryStart = -1;
}
