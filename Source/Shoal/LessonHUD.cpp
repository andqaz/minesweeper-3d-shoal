// Учебный режим Unreal. Изолирует тренировочную партию, проецирует рамки
// на поле и пропускает в обычную обработку только ожидаемые действия.
#include "ShoalMode.h"
#include "Lesson.h"

void AShoalHUD::StartLesson()
{
    if (!BeforeLesson)
    {
        BeforeLesson = MakeUnique<Shoal::Scene>(Scene);
        PriorOrbit = Orbit;
        PriorTime = Elapsed;
        PriorMatch = HasMatch;
        PriorFlag = FlagMode;
    }
    Restart();
    Shoal::beginExample(0, Scene.field);
    LessonSince = Scene.time;
    LessonOrigin = FVector::ZeroVector;
    LessonZoom = .78;
    Orbit = {};
    LessonIndex = 0;
    LessonMessage.Empty();
    Scene.hover = -1;
    Scene.lastBlast = 0;
}

void AShoalHUD::LeaveLesson()
{
    double now = Scene.time;
    Scene = MoveTemp(*BeforeLesson);
    BeforeLesson.Reset();
    Scene.time = now;
    Orbit = PriorOrbit;
    Elapsed = PriorTime;
    HasMatch = PriorMatch;
    FlagMode = PriorFlag;
    Page = Screen::Home;
    LastFrame = -1;
}

void AShoalHUD::LessonPanel(bool click, bool mark)
{
    using namespace Shoal;
    const float s = Scale, x = W / 2;
    const bool done = LessonIndex == LessonMoves;
    const FColor ivory(236, 248, 243);
    DrawLessonFocus();
    LessonBubble();
    if (Button(TEXT("Меню"), W - 68 * s, 28 * s, 116, click) ||
        (done && Button(TEXT("В меню"), x, H - 31 * s, 184, click, true)))
    {
        LeaveLesson();
        return;
    }
    if (Button(TEXT("Сначала"), W - 83 * s, H - 31 * s, 150, click))
    {
        StartLesson();
        return;
    }
    if (done)
        return;
    if (Button(TEXT("Флаг"), 82 * s, H - 31 * s, 140, click, FlagMode))
    {
        FlagMode = !FlagMode;
        return;
    }
    DrawRect(FLinearColor(.002f, .015f, .026f, .87f), x - 72 * s, H - 54 * s, 144 * s, 46 * s);
    Emblem(EmblemIndex(TEXT("MineCount")), x - 49 * s, H - 31 * s, 28 * s);
    Label(
        FString::Printf(TEXT("%s  %d"), *Languages.Translate(TEXT("Мин")), Scene.field.mines - Scene.field.flags),
        x + 16 * s, H - 31 * s, 21 * s, ivory, 90 * s);
    if (!click || Scene.time - LessonSince < .58 || LessonBounds.IsInside(Pointer) || Pointer.Y > H - 57 * s)
        return;
    mark |= FlagMode;
    const char *reason = lessonError(LessonIndex, Scene.hover, mark, Scene.field);
    if (*reason)
    {
        LessonMessage = UTF8_TO_TCHAR(reason);
        LessonUntil = Scene.time + 2.3;
        return;
    }
    Action(Scene.hover, mark);
    ++LessonIndex;
    LessonSince = Scene.time;
    LessonOrigin = Orbit.focus;
    LessonZoom = Orbit.zoom;
    if (LessonIndex == Connections || LessonIndex == Practice)
    {
        Restart();
        beginExample(LessonIndex, Scene.field);
        Scene.hover = -1;
    }
    FlagMode = false;
    LessonMessage.Empty();
}
