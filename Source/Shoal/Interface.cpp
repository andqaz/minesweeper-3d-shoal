// Интерфейс поверх сцены. Проецирует числа и сопоставляет касания с клетками и кнопками.
#include "ShoalMode.h"
#include "PierPick.h"
#include "Engine/GameViewportClient.h"
#include "Engine/LocalPlayer.h"
#include "SceneView.h"
void AShoalHUD::Interface(bool click, bool mark)
{
    auto &f = Scene.field;
    float s = Scale, cx = W / 2, cy = H / 2 + Slide;
    auto white = FColor(235, 248, 237), gold = FColor(255, 207, 116);
    auto button = [&](const FString &title, float x, float y, float width, bool active = false) {
        return Button(title, x, y, width, click, active);
    };
    FVector origin, dir;
    Scene.hover = -1;
    if (Page == Screen::Play && !Dragging && !Panning &&
        PlayerOwner->DeprojectScreenPositionToWorld(Pointer.X, Pointer.Y, origin, dir) && dir.Z < 0)
    {
        FVector p = origin - dir * (origin.Z / dir.Z);
        if (Scene.biome == Shoal::Biome::Sea)
        {
            Scene.hover = Shoal::pickCargo(f, p.Y / 100, p.X / 100, dir.Y / dir.Z, dir.X / dir.Z);
            p += dir * (4. / dir.Z);
        }
        int x = FMath::FloorToInt(p.Y / 100 + f.width * .5), y = FMath::FloorToInt(-p.X / 100 + f.height * .5);
        if (Scene.hover < 0 && x >= 0 && x < f.width && y >= 0 && y < f.height)
            Scene.hover = y * f.width + x;
    }
    static const FColor colors[] = {white,
                                    FColor(115, 211, 255),
                                    FColor(130, 255, 167),
                                    FColor(255, 123, 92),
                                    FColor(201, 158, 255),
                                    gold,
                                    white,
                                    white,
                                    white};
    // Для всех цифр и флагов кадра достаточно одной матрицы проекции.
    const auto *player = PlayerOwner->GetLocalPlayer();
    FSceneViewProjectionData projection;
    const bool ready = player && player->ViewportClient &&
                       player->GetProjectionData(player->ViewportClient->Viewport, projection);
    const FMatrix matrix = ready ? projection.ComputeViewProjectionMatrix() : FMatrix::Identity;
    auto project = [&](const FVector &world, FVector2D &pixel) {
        return ready &&
               FSceneView::ProjectWorldToScreen(world, projection.GetConstrainedViewRect(), matrix, pixel) &&
               PlayerOwner->PostProcessWorldToScreen(world, pixel, false);
    };
    const FRotator angle = PlayerOwner->PlayerCameraManager->GetCameraRotation();
    const FVector right = angle.RotateVector(FVector::RightVector) * 100;
    const float pitchScale = FMath::Clamp(-angle.Pitch / 65., .72, 1.);
    static const FString digits[] = {TEXT("0"), TEXT("1"), TEXT("2"), TEXT("3"), TEXT("4"),
                                     TEXT("5"), TEXT("6"), TEXT("7"), TEXT("8")};
    for (int i = 0; i < f.width * f.height; i++)
    {
        auto &cell = f.cells[i];
        if (f.result && cell.flag && Page == Screen::Play)
        {
            const bool correct = f.found(i);
            FVector2D p, q;
            const FVector pos = Scene.center(i) + FVector(0, 0, 12);
            if (project(pos, p) && project(pos + right, q))
            {
                const float unit = FVector2D::Distance(p, q);
                if (correct)
                    p += FVector2D(.27 * unit, .16 * unit);
                const float r = (correct ? .14f : .19f) * unit;
                Plate(p.X, p.Y, r, r, r * .56f, FLinearColor(.004f, .04f, .044f));
                auto line = [&](float a, float b, float c, float d) {
                    DrawLine(p.X + r * a, p.Y + r * b, p.X + r * c, p.Y + r * d,
                             correct ? FLinearColor(.15f, 1.f, .43f) : FLinearColor(1.f, .15f, .06f),
                             FMath::Max(1.5f, r * .28f));
                };
                if (correct)
                {
                    line(-.62f, 0, -.18f, .45f);
                    line(-.18f, .45f, .65f, -.5f);
                }
                else
                {
                    line(-.5f, -.5f, .5f, .5f);
                    line(-.5f, .5f, .5f, -.5f);
                }
            }
        }
        if (!(cell.open && cell.count && Scene.progress(i) > .58))
            continue;
        FVector2D p, q;
        FVector v = Scene.center(i);
        v.Z = Scene.biome == Shoal::Biome::Sea ? 6 : -3;
        if (!project(v, p) || !project(v + right, q))
            continue;
        const FString &symbol = digits[cell.count];
        float size = FVector2D::Distance(p, q) * .64 * pitchScale;
        if (p.X < -size || p.X > W + size || p.Y < -size || p.Y > H + size)
            continue;
        bool beach = Scene.biome == Shoal::Biome::Desert;
        static const FColor dark[] = {FColor::Black,      FColor(7, 53, 99),   FColor(0, 79, 52),
                                      FColor(139, 26, 7), FColor(76, 36, 114), FColor::Black,
                                      FColor::Black,      FColor::Black,       FColor::Black};
        Label(symbol, p.X, p.Y + size * .044, size, beach ? FColor(255, 218, 148) : FColor::Black);
        Label(symbol, p.X, p.Y, size, beach ? dark[cell.count] : colors[cell.count]);
    }
    if (Page != Screen::Play && Page != Screen::Field)
    {
        MenuPage(click);
        return;
    }
    if (Page == Screen::Field)
    {
        DrawRect(FLinearColor(0, 0, 0, .55f), 0, 0, W, H);
        Panel(cx, cy, 292 * s, 261 * s);
        Label(TEXT("Новое поле"), cx, cy - 218 * s, 30 * s, gold);
        auto preset = [&](int offset, int w, int h, int bombs) {
            if (button(FString::Printf(TEXT("%d × %d"), w, h), cx + offset * s, cy - 148 * s, 144,
                       Columns == w && Rows == h && Bombs == bombs))
            {
                Columns = w;
                Rows = h;
                Bombs = bombs;
            }
        };
        preset(-156, 9, 9, 10);
        preset(0, 16, 16, 40);
        preset(156, 30, 16, 99);
        auto adjust = [&](int offset, const TCHAR *name, int &value, int low, int high) {
            float y = cy + offset * s;
            Label(name, cx - 132 * s, y, 22 * s, white, 182 * s);
            if (button(TEXT("−"), cx + 5 * s, y, 63))
                value--;
            if (button(TEXT("+"), cx + 184 * s, y, 63))
                value++;
            value = FMath::Clamp(value, low, high);
            Label(FString::FromInt(value), cx + 95 * s, y, 25 * s, gold);
        };
        adjust(-78, TEXT("Ширина"), Columns, 5, 40);
        adjust(-20, TEXT("Высота"), Rows, 5, 30);
        adjust(38, TEXT("Мины"), Bombs, 1, Columns * Rows - 9);
        auto theme = [&](int x, const TCHAR *title, Shoal::Biome biome) {
            if (button(title, cx + x * s, cy + 109 * s, 102, Scene.biome == biome))
                Scene.biome = biome;
        };
        theme(-218, TEXT("Пирс"), Shoal::Biome::Sea);
        theme(-109, TEXT("Ферма"), Shoal::Biome::Meadow);
        theme(0, TEXT("Зима"), Shoal::Biome::Winter);
        theme(109, TEXT("Египет"), Shoal::Biome::Desert);
        theme(218, TEXT("Степь"), Shoal::Biome::Steppe);
        if (button(TEXT("Назад"), cx - 118 * s, cy + 197 * s, 224))
            Page = Screen::Home;
        if (button(TEXT("Играть"), cx + 118 * s, cy + 197 * s, 224, true))
            Restart();
        return;
    }
    if (BeforeLesson)
    {
        LessonPanel(click, mark);
        return;
    }
    if (Scene.showingResults())
    {
        ResultPanel(click);
        return;
    }
    DrawRect(FLinearColor(.002f, .015f, .026f, .91f), 0, 0, W, 57 * s);
    Label(TEXT("S H O A L"), 80 * s, 28 * s, 24 * s, gold);
    MineCounter();
    Emblem(EmblemIndex(TEXT("Clock")), cx + 37 * s, 28 * s, 27 * s);
    Label(FString::Printf(TEXT("%02d:%02d"), int(Elapsed) / 60, int(Elapsed) % 60), cx + 92 * s, 28 * s, 22 * s,
          white, 74 * s);
    if (button(TEXT("Меню"), W - 72 * s, 28 * s, 127))
    {
        Page = Screen::Home;
        return;
    }
    if (button(f.result ? TEXT("Итоги") : TEXT("Флаг"), 80 * s, H - 31 * s, 140, !f.result && FlagMode))
    {
        if (f.result)
            Scene.resultsAt = Scene.time;
        else
            FlagMode = !FlagMode;
        return;
    }
    if (button(TEXT("Заново"), W - 80 * s, H - 31 * s, 140))
    {
        Restart();
        return;
    }
    DrawRect(FLinearColor(.002f, .015f, .026f, .84f), cx - 134 * s, H - 54 * s, 268 * s, 46 * s);
    Label(f.result ? (f.result > 0 ? TEXT("Поле очищено") : TEXT("Подрыв"))
                   : FString(TEXT("F   ·   ")) + Languages.Translate(TEXT("Сброс камеры")),
          cx, H - 31 * s, 18 * s, f.result ? gold : white, 248 * s);
    if (click && Pointer.Y > H - 54 * s && abs(Pointer.X - cx) < 134 * s)
        Orbit.reset();
    if (!Saved)
        Label(TEXT("Ошибка сохранения"), cx, 85 * s, 20 * s, gold);
    if (click && Pointer.Y > 57 * s && Pointer.Y < H - 57 * s)
        Action(Scene.hover, mark || FlagMode);
}
