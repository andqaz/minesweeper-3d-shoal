// Рельеф степного поля и стилизованные гравировки по мотивам Тамгалы.
// Геометрия в сантиметрах поступает в секцию цветных деталей сцены.
#include "Scene.h"

namespace Shoal
{
namespace
{
// Двойной контур имитирует тёмную борозду с выветрившимся краем.
void carving(Mesh &m, FVector base, int id)
{
    const double mirror = id % 2 ? -1 : 1;
    auto point = [&](double x, double y) { return base + FVector(y, x * mirror, .35); };
    auto line = [&](FVector a, FVector b, double width = 1.6) {
        FVector d = (b - a).GetSafeNormal2D();
        FVector n(-d.Y, d.X, 0);
        a -= d * .7;
        b += d * .7;
        for (int layer : {0, 1})
        {
            FVector v = n * (width + (layer ? 0 : .74));
            m.quad(a + v, b + v, b - v, a - v, ink(layer ? 0x25150d : 0x93603a, 9));
            a.Z += .17;
            b.Z += .17;
        }
    };
    auto stroke = [&](std::initializer_list<FVector> path) {
        for (auto a = path.begin(); a + 1 != path.end(); ++a)
            line(*a, *(a + 1));
    };
    if (id % 3 == 0)
    {
        auto sun = [&](int i, double r) {
            const double a = i * PI / 6;
            return point(r * cos(a), 17 + r * sin(a));
        };
        for (int i = 0; i < 12; ++i)
        {
            line(sun(i, 8), sun(i + 1, 8), 1.35);
            line(sun(i, 11), sun(i, 15), 1.);
        }
        line(point(0, 8), point(0, -14), 2.7);
        stroke({point(-21, 7), point(-14, -4), point(0, 1), point(14, -4), point(21, 7)});
        stroke({point(-15, -29), point(-9, -18), point(0, -13), point(8, -22), point(16, -27)});
        return;
    }
    // Козерог с дугообразными рогами либо конь с длинным хвостом.
    const bool ibex = id % 3 == 1;
    line(point(-14, 0), point(11, 1), 4.7);
    line(point(10, 0), point(18, 14), 3.1);
    line(point(17, 14), point(27, 11), 2.5);
    stroke({point(-16, 1), point(-23, -6), point(-19, -20)});
    stroke({point(-12, -2), point(-6, -12), point(-1, -20)});
    stroke({point(8, -2), point(6, -14), point(12, -22)});
    stroke({point(12, -2), point(21, -10), point(26, -8)});
    if (ibex)
    {
        stroke({point(18, 15), point(9, 27), point(-5, 30), point(-14, 25), point(-17, 18)});
        stroke({point(15, 13), point(6, 21), point(-5, 22)});
        line(point(-15, 1), point(-22, 7));
    }
    else
    {
        stroke({point(-15, 2), point(-24, 0), point(-31, -13)});
        stroke({point(7, 3), point(10, 14), point(15, 18), point(18, 24)});
        line(point(21, 15), point(22, 21));
    }
}
} // namespace

void Scene::steppeTile(Mesh &m, int index, double u) const
{
    FVector p = center(index);
    FRandomStream random(index * 79 + 17);
    const double z = -2.8 - 2.5 * (1 - u);
    if (u > 0)
    {
        FVector rock = p + FVector(0, 0, z);
        const int start = m.points.Num();
        m.tile(rock, 49, 4, ink(0x33261c, 9));
        // Разная патина по краям скола и светлая середина не мешают чтению цифр.
        for (int k = start; k < m.points.Num(); ++k)
        {
            const FVector d = m.points[k] - rock;
            const double vein = sin(index * 73. + d.Y * .071 + d.X * .13);
            if (d.Z > -.1)
            {
                const double light = 1. + .13 * vein - .38 * (d.Size2D() / 68.);
                m.colors[k] = FColor(78 * light, (50 + index % 9) * light, 44 * light, 9);
            }
        }
        if (!field.cells[index].count && !field.cells[index].mine)
            carving(m, rock, (index * 17 + index / field.width) % 13);
        for (int k = 0; k < 13; ++k)
        {
            FVector a = rock + FVector(random.FRandRange(-39.f, 39.f), random.FRandRange(-40.f, 40.f), .12);
            m.tri(a, a + FVector(1, 4, 0), a + FVector(2, -3, 0), ink(k % 2 ? 0x45302a : 0x805a3c, 8));
        }
    }
    if (u >= 1)
        return;
    // Порыв ветра срезает поверхность поперёк клетки, оставляя неровную кромку.
    int steps = lightweight || field.width * field.height > 360 ? 3 : 6;
    auto sand = [&](int i, int j) {
        double x = 100. * i / steps - 50;
        double y = 100. * j / steps - 50;
        double edge = FMath::Clamp(u * 1.21 - .11 + .085 * sin(x * .11 + index), 0., 1.);
        y += edge * (50 - y);
        double ripple = sin((x + p.X) * .087 + (y + p.Y) * .055) + .7 * cos(y * .14 + index);
        return p + FVector(x, y, 2.6 + ripple * 1.35);
    };
    for (int i = 0; i < steps; ++i)
        for (int j = 0; j < steps; ++j)
        {
            auto a = sand(i, j);
            auto b = sand(i, j + 1);
            const int start = m.points.Num();
            m.quad(a, b, sand(i + 1, j + 1), sand(i + 1, j), ink(0x99612a, 14));
            for (int k = start; k < m.points.Num(); ++k)
            {
                double v = m.points[k].Z;
                m.colors[k] = FColor(129 + 14 * v, 80 + 10 * v, 32 + 5 * v, 11);
            }
        }
}
} // namespace Shoal
