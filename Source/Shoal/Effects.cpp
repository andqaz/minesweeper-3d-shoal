// Синхронизирует выброс грунта, брызги и снежную пыль с раскрытием каждой клетки.
#include "Scene.h"
namespace Shoal
{
namespace
{
// Общий материал дыма различает гарь и языки пламени по смещению UV.
// Наклон к центру сохраняет видимость огня и при взгляде строго сверху.
void embers(Mesh &smoke, FVector p, int index, bool pier)
{
    p.Z = pier ? 3. : -2.;
    auto strip = [&](FVector a, FVector b, FVector c, FVector d, double offset, int side) {
        smoke.quad(a, b, c, d, FColor(uint8(index * 73), uint8(index * 31 + side * 59), pier ? 255 : 0, 255));
        smoke.uv.Append({{offset - 1, -1},
                         {offset + 1, -1},
                         {offset + 1, 1},
                         {offset - 1, -1},
                         {offset + 1, 1},
                         {offset - 1, 1}});
    };
    FVector wind(8, 13, 81), width(31, 0, 0);
    p.Z = 7;
    for (int side = 0; side < 2; ++side)
    {
        strip(p - width, p + width, p + width + wind, p - width + wind, 20, side);
        width = FVector(0, 31, 0);
    }
    for (int k = 0; k < 4; ++k)
    {
        FVector n = k % 2 ? FVector::RightVector : FVector::ForwardVector;
        if (k >= 2)
            n = -n;
        FVector side = (FVector::UpVector ^ n) * 35;
        FVector low = p + n * 34;
        FVector high = p + n * 20 + FVector(0, 0, 25);
        strip(low - side, low + side, high + side, high - side, 16, k);
    }
}
} // namespace
void Scene::particles(Mesh &mesh, Mesh &smoke)
{
    const bool sandy = biome == Biome::Desert || biome == Biome::Steppe;
    if (biome == Biome::Sea)
        pierEffects(mesh);
    for (int i = 0; biome != Biome::Sea && i < field.width * field.height; i++)
    {
        double u = progress(i);
        if (u <= 0 || u >= 1)
            continue;
        FRandomStream random(i + 452);
        if (sandy || biome == Biome::Winter)
        {
            bool sand = sandy;
            for (int k = 0; k < 3; k++)
            {
                double off = sand ? 4 : 8;
                double a = k * 2.094 + i;
                FVector drift = sand ? FVector((k - 1) * 29, 175 * u - 60, 0)
                                     : FVector(cos(a), sin(a), 0) * u * 60 + FVector(0, u * 27, 0);
                FVector p = center(i) + drift + FVector(0, 0, 12 + (sand ? 48 : 28) * sin(u * PI));
                FVector x(31, 0, 10), y(0, 27 + u * 35, 4);
                smoke.quad(p + x + y, p + x - y, p - x - y, p - x + y,
                           FColor(uint8(i * 17), uint8(62 * k), 0, uint8(166 * sin(u * PI))));
                smoke.uv.Append(
                    {{off + 1, 1}, {off - 1, 1}, {off - 1, -1}, {off + 1, 1}, {off - 1, -1}, {off + 1, -1}});
            }
        }
        for (int j = 0; j < (lightweight ? 8 : 21); j++)
        {
            double a = random.FRand() * PI * 2;
            FVector d(cos(a), sin(a), 0);
            double r = u * random.FRandRange(35.f, 76.f);
            if (sandy)
            {
                d = FVector(random.FRandRange(-.65f, .65f), 1, 0);
                r = 100 * u - 50;
            }
            FVector p =
                center(i) + d * r +
                (sandy ? FVector(random.FRandRange(-44.f, 44.f), random.FRandRange(-12.f, 12.f) + u * 44, 0)
                       : FVector::ZeroVector) +
                FVector(0, 0, 9 + u * (1 - u) * random.FRandRange(52.f, 156.f));
            FVector s(-d.Y, d.X, 0);
            s *= 3 * (1 - u);
            mesh.tri(p + s, p - s, p - d * 7 + FVector(0, 0, 6),
                     ink(sandy                    ? 0xf59c32
                         : biome == Biome::Meadow ? 0x88b02a
                         : biome == Biome::Winter ? 0xe4efff
                                                  : 0x90e6ff,
                         48));
        }
    }
    double age = time - blast;
    if (field.hit < 0 || age < 0)
        return;
    for (int i = 0; i < field.width * field.height; ++i)
        if (revealedMine(i))
            embers(smoke, center(i), i, biome == Biome::Sea);
    if (age > 11.)
        return;
    if (age < 3.2)
    {
        FVector origin = center(field.hit);
        fragments(mesh, age, origin);
        plume(smoke, origin, age, 1., lightweight ? 24 : 56, 593);
    }
    // Ограничиваем только количество частиц. Все мины сохраняют свой момент срабатывания.
    int budget = lightweight ? 90 : 280;
    for (int i = 0; i < field.width * field.height; i++)
    {
        auto &c = field.cells[i];
        if (c.ignitionMs <= 0)
            continue;
        double t = age - c.ignitionMs * .001;
        if (t < 0 || t > 1.35)
            continue;
        double strength =
            .34 + .53 * FMath::Min(1., c.ignitionMs / double(FMath::Min(8920, 970 + (field.mines - 1) * 265)));
        FVector origin = center(i);
        if (budget > 0)
        {
            int amount = FMath::Min(budget, field.mines > 90 ? 5 : 14);
            plume(smoke, origin, t * 2.35, strength, amount, i * 331 + 8);
            budget -= amount;
        }
        if (t > .52)
            continue;
        FRandomStream sparks(i * 117);
        for (int j = 0; j < (field.mines > 100 ? 9 : 35); j++)
        {
            double angle = sparks.FRand() * PI * 2;
            FVector dir(cos(angle), sin(angle), 0);
            FVector v = dir * sparks.FRandRange(80.f, 360.f) + FVector(0, 0, sparks.FRandRange(85.f, 380.f));
            FVector p = origin + FVector(0, 0, 28 - 490 * t * t) + v * t * strength;
            if (p.Z < 0)
                continue;
            FVector side(-dir.Y * 2, dir.X * 2, 0);
            mesh.tri(p - side, p + side, p - v * .053, ink(0xff890e, 180));
        }
    }
}
int Scene::nextBlast()
{
    if (field.hit < 0 || lastBlast >= field.resultDelay() * .001)
        return -1;
    int newest = -1;
    double age = time - blast;
    for (int i = 0; i < field.width * field.height; i++)
    {
        auto &c = field.cells[i];
        double due = c.ignitionMs * .001;
        if (c.ignitionMs > 0 && due > lastBlast && due <= age &&
            (newest < 0 || c.ignitionMs > field.cells[newest].ignitionMs))
            newest = i;
    }
    lastBlast = age;
    if (newest >= 0)
    {
        waves.Add({center(newest), time, 32.});
        if (waves.Num() > 9)
            waves.RemoveAt(0, waves.Num() - 9);
    }
    return newest;
}
void Scene::plume(Mesh &smoke, FVector origin, double age, double scale, int count, int randomSeed) const
{
    FRandomStream rng(randomSeed);
    for (int j = 0; j < count; j++)
    {
        double angle = rng.FRand() * PI * 2;
        double life = rng.FRandRange(1.3f, 3.2f);
        double t = age - rng.FRand() * .16;
        FVector d(cos(angle), sin(angle), 0);
        double speed = rng.FRandRange(27.f, 188.f);
        double seed = rng.FRand();
        if (t < 0 || t > life)
            continue;
        double size = (24 + sqrt(t) * 91) * (1. - .33 * t / life);
        FVector p = origin + d * (speed * sqrt(t)) + FVector(0, t * t * 51, 26 + t * (74 + 45 * seed));
        FVector x = cameraRotation.RotateVector(FVector::UpVector) * size,
                y = cameraRotation.RotateVector(FVector::RightVector) * size;
        p = origin + (p - origin) * scale;
        x *= scale;
        y *= scale;
        double heat = FMath::Clamp(1.45 - t * 1.6 - seed * .48, 0., 1.);
        FColor color(uint8(seed * 255), uint8(j * 4), uint8(255 * heat), uint8(220 * FMath::Square(1 - t / life)));
        smoke.quad(p + x + y, p + x - y, p - x - y, p - x + y, color);
        smoke.uv.Append({{1, 1}, {-1, 1}, {-1, -1}, {1, 1}, {-1, -1}, {1, -1}});
    }
}
} // namespace Shoal
