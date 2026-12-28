// Модель ветра и расходящихся волн для поверхности и плавающих клеток.
#include "Scene.h"
namespace Shoal
{
FVector Scene::center(int i) const
{
    return FVector((field.height - 1) * 50 - i / field.width * 100, i % field.width * 100 - (field.width - 1) * 50,
                   0);
}
double Scene::wave(FVector p) const
{
    double value = 0;
    for (auto &event : waves)
    {
        double age = time - event.time;
        double offset = (FVector::Dist2D(p, event.p) - age * 620) / 52;
        if (age >= 0 && FMath::Abs(offset) < 4)
            value += event.power * cos(offset * 2.6) * exp(-age * 1.6 - offset * offset * .42);
    }
    return value;
}
void Scene::landscape(Mesh &mesh, double, double)
{
    double w = field.width * 50., h = field.height * 50.;
    if (biome != Biome::Sea)
    {
        if (biome == Biome::Meadow || biome == Biome::Steppe)
            meadowSurface(mesh, w, h);
        return;
    }
    int n = lightweight ? 72 : 156;
    // При неизменном размере обновляются только высота, нормаль и свечение.
    if (mesh.points.IsEmpty())
    {
        const int count = (n + 1) * (n + 1);
        mesh.points.Reserve(count);
        mesh.uv.Reserve(count);
        mesh.normals.SetNumUninitialized(count);
        mesh.colors.SetNumUninitialized(count);
        mesh.indices.Reserve(6 * n * n);
        for (int x = 0; x <= n; ++x)
            for (int y = 0; y <= n; ++y)
            {
                const FVector p(h * (2. * x / n - 1), w * (2. * y / n - 1), -24);
                int index = mesh.points.Add(p);
                mesh.uv.Add(FVector2D(p.Y, p.X) / 100.);
                if (x && y)
                    mesh.indices.Append({index - n - 2, index - n - 1, index, index - n - 2, index, index - 1});
            }
    }
    for (int i = 0; i < mesh.points.Num(); ++i)
    {
        FVector &p = mesh.points[i];
        double a = p.X * .029 + p.Y * .017 - time * 2, b = p.X * .012 - p.Y * .041 + time * 1.6;
        double swell = wave(p);
        p.Z = -24 + (4 * sin(a) + 2.7 * sin(b) + 1.8 * sin(1.8 * a - b) + swell);
        // Не допускаем прохода деформированной сетки через отмель, рамку и флажки.
        p.Z = FMath::Clamp(p.Z, -35., -9.);
        mesh.colors[i] = ink(0xffffff, uint8(FMath::Clamp(abs(swell) * 9., 0., 255.)));
        double dx = .116 * cos(a) + .032 * cos(b) + .084 * cos(1.8 * a - b);
        double dy = .068 * cos(a) - .111 * cos(b) + .129 * cos(1.8 * a - b);
        mesh.normals[i] = FVector(-dx, -dy, 1).GetSafeNormal();
    }
}
} // namespace Shoal
