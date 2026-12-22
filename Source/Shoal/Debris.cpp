// Баллистика осколков с вращением, сопротивлением воздуха и потерей энергии при ударах.
#include "Scene.h"
namespace Shoal
{
void Scene::fragments(Mesh &mesh, double age, FVector origin)
{
    FRandomStream rng(857);
    constexpr double gravity = 980.;
    for (int i = 0; i < (lightweight ? 195 : 520); i++)
    {
        bool spark = i % 3 != 0;
        double angle = rng.FRand() * PI * 2;
        FVector dir(cos(angle), sin(angle), 0);
        double v = rng.FRandRange(87.f, 770.f);
        double speed = rng.FRandRange(65.f, 830.f);
        double radius = rng.FRandRange(2.f, 10.f);
        double t = age;
        double height = 24;
        double distance = 0;
        // Время контакта считаем из квадратного уравнения, чтобы результат не зависел от FPS.
        for (int bounce = 0; bounce < 4; bounce++)
        {
            double flight = (v + sqrt(v * v + 2 * gravity * height)) / gravity;
            double step = FMath::Min(flight, t);
            distance += speed * (1 - exp(-step));
            height = FMath::Max(0., height + v * step - gravity * step * step * .5);
            v -= gravity * step;
            if (t <= flight)
                break;
            t -= flight;
            if (spark)
            {
                height = -1;
                break;
            }
            FVector hit = origin + dir * distance;
            bool inWater = biome == Biome::Sea && abs(hit.X) < field.height * 50 && abs(hit.Y) < field.width * 50;
            if (inWater)
            {
                height = -1;
                break;
            }
            speed *= .48 * exp(-step);
            v = -v * (biome == Biome::Winter ? .19 : .39);
        }
        if (height < 0)
            continue;
        FVector p = origin + dir * distance + FVector(0, 0, height + 9);
        FVector side(-dir.Y, dir.X, 0);
        if (spark)
        {
            FVector trail = (dir * speed + FVector(0, 0, v)).GetSafeNormal() * radius * 5;
            mesh.tri(p + side * 1.7, p - side * 1.7, p - trail, ink(age < .37 ? 0xffb330 : 0xff4205, 240));
        }
        else
        {
            double spin = angle + age * (6 + radius * 2.);
            FVector x = side * radius * (1. - age / 3.2),
                    y = (dir * cos(spin) + FVector(0, 0, sin(spin))) * radius;
            mesh.quad(p + x + y, p + x - y, p - x - y, p - x + y, ink(i % 4 ? 0x29190c : 0x92692c, 6));
            mesh.tri(p + x - y, p - x - y, p + dir * radius, ink(0x100705, 5));
        }
    }
}
} // namespace Shoal
