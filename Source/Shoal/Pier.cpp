// Движение груза и обломков причала. Траектория привязана ко времени открытия, а не к частоте кадров.
#include "Scene.h"
namespace Shoal
{
double Scene::cargoAge(int i) const
{
    if (field.cells[i].open || field.found(i))
        return time - opened[i];
    return revealedMine(i) ? time - blast - field.cells[i].ignitionMs * .001 : -1;
}
FVector Scene::cargoPosition(int i, double age, double &afloat) const
{
    FVector start = center(i) + FVector(0, 0, 38);
    afloat = -1;
    if (age < 0)
        return start;
    double x = field.height * 50. - abs(start.X), y = field.width * 50. - abs(start.Y);
    bool north = x < y || (x == y && i % 2);
    FVector normal = north ? FVector(start.X < 0 ? -1 : 1, 0, 0) : FVector(0, start.Y < 0 ? -1 : 1, 0);
    FVector tangent(-normal.Y, normal.X, 0);
    // Каждая линия груза занимает свою полосу воды, чтобы бочки не сливались в одну кучу.
    double nearEdge = FMath::Min(x, y);
    int lane = FMath::FloorToInt(nearEdge / 100);
    double reach = nearEdge + 57 + lane * 68 + (i * 17) % 15;
    double duration = .54 + sqrt(reach) * .024;
    FVector landing = start + normal * reach + tangent * ((i * 73) % 27 - 13 + (lane % 2) * 36);
    // Плоскость залива опускается вместе с масштабом диорамы.
    landing.Z = -29. * FMath::Max(field.width, field.height) / 9.;
    afloat = age - duration;
    if (afloat < 0)
    {
        double u = age / duration;
        return FMath::Lerp(start, landing, u) + FVector(0, 0, 490 * duration * duration * u * (1 - u));
    }
    double sink = FMath::Clamp((afloat - 1.5) / 3.4, 0., 1.);
    double phase = afloat * 4 + i;
    return landing + normal * (24 * afloat) + tangent * (12 * sin(phase * .5)) +
           FVector(0, 0, 7 * cos(phase) + 17 * exp(-afloat * 3) * sin(afloat * 12) - 78 * sink * sink);
}
void Scene::pierEffects(Mesh &fx) const
{
    for (int i = 0; i < field.width * field.height; i++)
    {
        double age = cargoAge(i);
        if (age < 0 || age > 6.7)
            continue;
        if (revealedMine(i) && age < 1.34)
        {
            for (int k = 0; k < 12; k++)
            {
                double a = k * 2.4 + i;
                FVector d(cos(a), sin(a), 0);
                FVector p = center(i) + d * (age * (80 + k * 17)) +
                            FVector(0, 0, 9 + age * (282 + 23 * k) - 490 * age * age);
                if (p.Z < -24)
                    continue;
                FVector side(-d.Y * 7, d.X * 7, 0);
                FVector along = (d * cos(11 * age + k) + FVector(0, 0, sin(11 * age + k))) * 22;
                fx.quad(p + side + along, p + side - along, p - side - along, p - side + along,
                        ink(k % 2 ? 0x7d3212 : 0x442009, 6));
            }
        }
        double t;
        FVector p = cargoPosition(i, age, t);
        if (t < 0 || t > 4.8)
            continue;
        p.Z = -29. * FMath::Max(field.width, field.height) / 9. + 2.;
        int n = lightweight ? 12 : 24;
        for (int k = 0; k < n; k++)
        {
            double a = k * 2 * PI / n;
            FVector dir(cos(a), sin(a), 0), side(-dir.Y, dir.X, 0);
            if (t < .58)
            {
                double height = t * (175 + (k * 57) % 128) - 490 * t * t;
                if (height > 0)
                {
                    FVector drop = p + dir * (22 + 80 * t) + FVector(0, 0, height);
                    fx.tri(drop + side * 3, drop - side * 3, drop + FVector(0, 0, 8), ink(0xb5efff, 52));
                }
            }
            double u = FMath::Fmod(t, .99);
            FVector ripple = p + dir * (26 + u * 49);
            if (k % 3)
                fx.tri(ripple + side * 7, ripple - side * 6, ripple + dir * (1 - u) * 5, ink(0x88c5c7, 16));
        }
    }
}
} // namespace Shoal
