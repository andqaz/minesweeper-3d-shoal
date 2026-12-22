// Объёмные флаги с читаемым силуэтом при обходе камеры.
#include "Scene.h"
namespace Shoal
{
namespace
{
void band(Mesh &m, FVector p, double bottom, double top, double low, double high, FColor tint, int segments)
{
    for (int i = 0; i < segments; i++)
    {
        double a = 2 * PI * i / segments, b = 2 * PI * (i + 1) / segments;
        FVector u(cos(a), sin(a), 0), v(cos(b), sin(b), 0);
        FVector l = p + FVector(0, 0, low), h = p + FVector(0, 0, high);
        m.quad(l + bottom * u, h + top * u, h + top * v, l + bottom * v, tint);
    }
}
} // namespace
void Scene::flag(Mesh &frame, Mesh &cloth, int index) const
{
    const bool placing = field.cells[index].flag;
    const double age = time - marked[index];
    const double u = FMath::Clamp(age / .44, 0., 1.);
    const double strength = placing ? 1 - pow(1 - u, 3) : 1 - u * u;
    const double wind = biome == Biome::Desert ? 1.6 : biome == Biome::Meadow ? .82 : 1.;
    const double phase = time * 5.1 * wind + index * .27;
    FVector right = cameraRotation.RotateVector(FVector::RightVector);
    FVector forward = FVector(right.Y, -right.X, 0).GetSafeNormal();
    double base = biome == Biome::Sea ? 5. : 7.;
    FVector p = center(index) - right * 21 + FVector(0, 0, base);
    if (biome == Biome::Sea)
        p -= forward * 34;
    if (field.found(index))
        p = center(index) - right * 37 + forward * 10 + FVector(0, 0, base);
    double lift = placing ? 88 * pow(FMath::Max(0., 1 - age / .17), 2) : 66 * u * u;
    p.Z += lift;
    auto metal = ink(biome == Biome::Winter ? 0xb7efff : 0xffbf56, 22);
    const double clothSize = field.found(index) ? .62 : 1.;
    double pole = (field.found(index) ? 51. : biome == Biome::Sea ? 87. : 68.) * strength;
    band(frame, p, 9 * strength, 6 * strength, 0, 7 * strength, ink(0x43200a, 6), 8);
    band(frame, p, 2.5 * strength, 2 * strength, 0, pole, metal, 8);
    band(frame, p, 4 * strength, 0, pole, pole + 6 * strength, metal, 8);
    double width = 61 * strength * (placing ? 1 + .16 * sin(u * PI * 3) * (1 - u) : 1 - u);
    if (field.found(index))
        width *= .57;
    auto point = [&](double a, double b) {
        double fold = a * wind * (7 * sin(phase - 6 * a + b * .61) + 2.4 * sin(phase * 1.61 - 12 * a));
        double notch =
            (biome == Biome::Desert || biome == Biome::Meadow) ? 1 - .21 * a * (1 - abs(2 * b - 1)) : 1.;
        return p + right * (width * a * notch) + forward * ((.5 - b) * 34 * strength + fold) * clothSize +
               FVector(0, 0, pole - 2 - b * 38 * strength * clothSize + fold * .36 - 4 * a);
    };
    const int n = field.flags > 55 ? 6 : 15;
    const int rows = biome == Biome::Steppe ? 10 : 3;
    for (int x = 0; x < n; x++)
        for (int y = 0; y < rows; y++)
        {
            double a = double(x) / n, b = double(x + 1) / n, c = double(y) / rows, d = double(y + 1) / rows;
            if (biome == Biome::Steppe)
            {
                const double radius = FMath::Square((a + b) * .5 - .55) + FMath::Square((c + d - 1) * .34);
                auto tint = x == 1 || radius < .017 || (radius < .035 && (x + y) % 2 == 0) ? ink(0xff9706, 26)
                                                                                           : ink(0x00567a, 12);
                frame.quad(point(a, c), point(b, c), point(b, d), point(a, d), tint);
                continue;
            }
            cloth.quad(point(a, c), point(b, c), point(b, d), point(a, d), ink(0xffffff, 24 + 64 * int(biome)));
            cloth.uv.Append({{a, c}, {b, c}, {b, d}, {a, c}, {b, d}, {a, d}});
        }
    double pulse = age - (placing ? .13 : 0.);
    if (pulse < 0 || pulse > .38)
        return;
    for (int k = 0; k < 17; k++)
    {
        double angle = k * 2.4;
        FVector v(cos(angle), sin(angle), 0);
        FVector q = center(index) + v * (6 + 97 * pulse) +
                    FVector(0, 0, base + 2 + sin(pulse * PI / .38) * (14 + k % 6 * 4));
        frame.tri(q - right * 2, q + right * 2, q + FVector(0, 0, 6), metal);
    }
}
} // namespace Shoal
