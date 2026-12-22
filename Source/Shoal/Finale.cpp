// Эффекты поверх игрового поля, за карточкой итогов. Траектории зависят
// от времени, а не от частоты кадров. Разрывы согласованы с Tools/finale_audio.py.
#include "ShoalMode.h"
#include "Engine/Canvas.h"
#include "CanvasItem.h"
#include "Components/AudioComponent.h"
#include "Kismet/GameplayStatics.h"
#include "Sound/SoundWave.h"

namespace
{
struct Shell
{
    double at, x, y;
    FLinearColor tint;
};

const Shell Salvo[] = {{.46, .17, .31, {1, .46f, .05f}},  {.89, .83, .27, {.05f, .92f, 1}},
                       {1.42, .24, .58, {1, .08f, .37f}}, {1.92, .77, .53, {.53f, .23f, 1}},
                       {2.46, .13, .23, {.08f, 1, .51f}}, {2.72, .87, .41, {1, .19f, .04f}},
                       {3.02, .5, .08, {1, .78f, .14f}}};
} // namespace

void AShoalHUD::DrawFinale()
{
    const bool won = Scene.field.result > 0;
    if (!Scene.finalePlayed)
    {
        Scene.finalePlayed = true;
        Scene.finaleAt = Scene.time;
        const int cue = won ? (Scene.personalBest ? 11 : 10) : 12;
        if (Sounds.IsValidIndex(cue) && Sounds[cue] && Profile->EffectsVolume)
            FinaleSound = UGameplayStatics::SpawnSound2D(this, Sounds[cue], Profile->EffectsVolume * .007f);
    }
    const double t = Scene.time - Scene.finaleAt;
    if (t < 0 || t > (won ? 4.9 : 3.1))
        return;
    const float s = Scale;
    // Два слоя — мягкий цветной след и горячая сердцевина.
    auto spark = [&](FVector2D p, FVector2D q, FLinearColor color, float alpha, float width) {
        // Линии Canvas игнорируют прозрачность. Узкие повёрнутые полоски дают плавное затухание.
        const FVector2D delta = q - p;
        const FRotator rotation(0, FMath::RadiansToDegrees(atan2(delta.Y, delta.X)), 0);
        auto streak = [&](float thickness, float opacity, float length) {
            color.A = opacity;
            FCanvasTileItem trail(p - FVector2D(0, thickness * .5), FVector2D(length, thickness), color);
            trail.PivotPoint = FVector2D(0, .5);
            trail.Rotation = rotation;
            trail.BlendMode = SE_BLEND_Translucent;
            Canvas->DrawItem(trail);
        };
        const float length = FMath::Max(1., delta.Size());
        streak(s * width * 3.5f, alpha * .16f, length);
        streak(FMath::Max(.9f, s * width), alpha, length * .78f);
        DrawRect(FLinearColor(1, .93f, .71f, alpha), p.X - s, p.Y - s, 2 * s, 2 * s);
    };
    if (!won)
    {
        // Две волны углей поднимаются вдоль краёв и гаснут.
        DrawRect(FLinearColor(.54f, .036f, .005f, .32f * exp(-5 * t)), 0, 0, W, H);
        for (int i = 0; i < (Scene.lightweight ? 38 : 82); i++)
        {
            double age = t - (i % 19) * .052;
            if (age < 0 || age > 2.1)
                continue;
            double x = W * (i % 2 ? .88 : .12) + s * (104 * sin(i * 38.) + 24 * sin(i + age * 3));
            double y = H * (1.04 - age * (.29 + .21 * abs(cos(i * 41.))));
            spark({x, y}, {x + 3 * s * sin(i + age), y + 8 * s}, {1, .21f, .019f}, 1 - age / 2.1, 1.7f);
        }
        return;
    }
    for (const Shell &shell : Salvo)
    {
        const double age = t - shell.at;
        if (age < -.44 || age > 1.8)
            continue;
        // В портретном режиме разрывы смещены к свободному краю панели.
        const FVector2D origin(W * (W < H ? (shell.x < .5 ? .15 : .85) : shell.x),
                               H * (W < H ? (shell.y > .45 ? .91 : .09) : shell.y));
        if (age < 0)
        {
            const double u = -age / .44;
            const FVector2D p =
                origin + FVector2D(24 * s * u * (shell.x - .5), (H - origin.Y) * (.55 * u + .45 * u * u));
            spark(p, p + FVector2D(0, 34 * s), shell.tint, 1, 2.6f);
            continue;
        }
        const int count = Scene.lightweight ? 46 : 88;
        const float radius = s * (8 + 65 * age);
        if (age < .25)
            Plate(origin.X, origin.Y, radius, radius, radius, FLinearColor(1, .78f, .37f, .65f * exp(-16 * age)));
        for (int i = 0; i < count; i++)
        {
            const double life = 1.05 + .74 * abs(sin(i * 71.3));
            if (age >= life)
                continue;
            const double angle = i * 2.399963 + shell.at;
            const double speed = (i % 4 ? 147 : 84) * (1 + .18 * sin(i * 15.));
            const FVector2D velocity(cos(angle) * speed, sin(angle) * speed);
            auto path = [&](double a) {
                return origin + (velocity * (1 - exp(-2.3 * a)) + FVector2D(0, 49 * a * a)) * s;
            };
            const float fade = FMath::Min(1., (life - age) * 2.1) * (.79 + .21 * sin(i + age * 28));
            spark(path(age), path(FMath::Max(0., age - .135)), i % 5 ? shell.tint : FLinearColor(1, .75f, .24f),
                  fade, 1.65f);
        }
    }
}
