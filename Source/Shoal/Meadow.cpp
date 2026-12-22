// Травяной покров состоит из групп изогнутых лезвий. Волна пригибает их, открытие убирает корни.
#include "Scene.h"
namespace Shoal
{
void Scene::meadowSurface(Mesh &mesh, double w, double h)
{
    const bool steppe = biome == Biome::Steppe;
    int count = field.width * field.height;
    int clumps = FMath::Clamp((lightweight ? 5300 : 18500) / count, 6, 245);
    for (int i = 0; i < count; i++)
    {
        double u = progress(i);
        if (u >= 1 || revealedMine(i))
            continue;
        FVector base = center(i);
        FRandomStream rng(i * 139 + 53);
        for (int j = 0; j < clumps; j++)
        {
            if (steppe)
                rng.Initialize((i * 245 + j) * 139 + 53);
            FVector root =
                base + FVector(rng.FRandRange(-49.f, 49.f), rng.FRandRange(-49.f, 49.f), steppe ? 1.5 : -3);
            double phase = root.X * .022 + root.Y * .011 - time * 2.3;
            double gust = sin(phase) + .48 * sin(root.Y * .044 - time * 3.);
            double height = rng.FRandRange(11.f, 29.f);
            double clear = FMath::Clamp(1. - u * 1.6 + (root - base).Size2D() * .009 * u, 0., 1.);
            FVector bend(2.7 * gust, 4 + gust * 4, 0);
            for (auto &e : waves)
            {
                FVector delta = root - e.p;
                delta.Z = 0;
                double offset = (delta.Size() - (time - e.time) * 620) / 93;
                if (abs(offset) < 3)
                    bend += delta.GetSafeNormal() * e.power * 1.6 * exp(-offset * offset - (time - e.time));
            }
            bend += (root - base).GetSafeNormal2D() * u * 24;
            double patch = .5 + .25 * sin(root.X * .043 + root.Y * .027) + .24 * cos(root.Y * .072);
            if (steppe)
            {
                const double density = patch + .14 * sin(root.X * .16 + root.Y * .04);
                if (density < .20 ||
                    root.Y - base.Y < 100 * (1.21 * u - .61 + .085 * sin((root.X - base.X) * .11 + i)))
                    continue;
                bend.Y += 4 + 4 * gust;
                height *= .85;
            }
            for (int k = 0; k < 3; k++)
            {
                double angle = rng.FRand() * 6.28;
                FVector out(cos(angle), sin(angle), 0), side(-out.Y * 2.5, out.X * 2.5, 0);
                if (steppe)
                    side *= .95;
                FVector wind = (bend + out * (height * .54)) * clear;
                FVector tip = root + wind + FVector(0, 0, clear * height * .82);
                tip.X = FMath::Clamp(tip.X, -h, h);
                tip.Y = FMath::Clamp(tip.Y, -w, w);
                int first = mesh.points.Num();
                mesh.tri(root - side, root + side, tip, ink(steppe ? 0x202619 : 0x071902, 4));
                const bool bright = patch + rng.FRand() * .45 > .89;
                mesh.colors[first + 2] =
                    ink(steppe ? (bright ? 0x8a926b : 0x47513a) : (bright ? 0xacc62c : 0x42840c), 19);
                if (k == 0 && j % 107 == 0 && clear > .65)
                {
                    FVector x(3, 0, 0), y(0, 3, 0);
                    mesh.quad(tip + x, tip - y, tip - x, tip + y,
                              ink(steppe  ? 0xf43209
                                  : j % 2 ? 0xf7dfff
                                          : 0xffba0d,
                                  44));
                }
            }
        }
    }
}
} // namespace Shoal
