// Проверка итоговых окон в собранной игре по ключу -ShoalResults.
// Сценарий использует реальные ходы и кнопки HUD, без записи рекордов.
#include "ShoalMode.h"

void AShoalHUD::MatchTour()
{
    auto &field = Scene.field;
    auto verifyMatch = [](bool ok, const TCHAR *name) {
        if (!ok)
        {
            UE_LOG(LogTemp, Error, TEXT("Match check failed: %s"), name);
            FPlatformMisc::RequestExit(false);
        }
    };
    auto press = [&](int offset) {
        Pointer = FVector2D(W * .5, H * .5 + offset * Scale);
        ButtonIndex = 0;
        Interface(true, false);
        Pointer = FVector2D(-1, -1);
    };
    ButtonIndex = 0;
    PageTime = -1;
    if (Scene.time >= 1 + TourStep * .9)
    {
        switch (TourStep++)
        {
        case 0:
            Columns = Rows = 9;
            Bombs = 10;
            Restart();
            for (int i = 0; i <= 10; i++)
                Action(i, true);
            verifyMatch(field.flags == 10 && !field.cells[10].flag, TEXT("limit"));
            break;
        case 1:
            FScreenshotRequest::RequestScreenshot(TEXT("Limit.png"), false, false);
            break;
        case 2:
            Action(0, true);
            Action(10, true);
            verifyMatch(field.cells[10].flag, TEXT("transfer"));
            Restart();
            field.reset(9, 9, 10, 42);
            Action(40, false);
            for (int i = 0; i < 81; i++)
                if (field.cells[i].mine)
                    Action(i, true);
            for (int i = 0; i < 81; i++)
                if (!field.cells[i].mine && !field.cells[i].open)
                    Action(i, false);
            verifyMatch(field.result == 1 && Scene.personalBest, TEXT("first record"));
            {
                auto *scores = NewObject<UShoalVoyage>(this);
                verifyMatch(scores->Win(TEXT("A"), 10.) && !scores->Win(TEXT("A"), 10.) &&
                                !scores->Win(TEXT("A"), 11.) && scores->Win(TEXT("A"), 9.9) &&
                                scores->Win(TEXT("B"), 11.),
                            TEXT("best per board"));
            }
            break;
        case 4:
            verifyMatch(Scene.showingResults(), TEXT("victory panel"));
            FScreenshotRequest::RequestScreenshot(TEXT("Victory.png"), false, false);
            break;
        case 5:
            press(160);
            verifyMatch(!Scene.showingResults() && field.result == 1, TEXT("inspect"));
            break;
        case 6:
            Restart();
            field.reset(9, 9, 10, 42);
            Action(40, false);
            Action(28, true);
            for (int i = 0; i < 81 && !field.result; i++)
                if (field.cells[i].mine && !field.cells[i].flag)
                    Action(i, false);
            verifyMatch(field.result < 0 && !Scene.showingResults(), TEXT("cascade"));
            break;
        case 12:
            verifyMatch(Scene.showingResults(), TEXT("loss panel"));
            FScreenshotRequest::RequestScreenshot(TEXT("Defeat.png"), false, false);
            break;
        case 13:
            press(106);
            verifyMatch(!field.result && !field.started && !field.flags, TEXT("retry"));
            FPlatformMisc::RequestExit(false);
            break;
        }
    }
    Interface(false, false);
}
