// Отображение тематических фигур после подрыва. Буферы создаются при раскрытии и живут до смены партии.
#include "Diorama.h"
#include "ProceduralMeshComponent.h"

void UShoalDiorama::ClearMines()
{
    for (auto &mesh : Mines)
        if (mesh)
            mesh->DestroyComponent();
    Mines.Reset();
}

void UShoalDiorama::UpdateMines(AActor *owner, const Shoal::Scene &scene)
{
    const auto &field = scene.field;
    if (!field.result)
    {
        if (!Mines.IsEmpty())
            ClearMines();
        return;
    }
    const bool compact = field.mines > (scene.lightweight ? 24 : 105);
    auto &source = compact ? CompactMine : DetailedMine;
    if (source.points.IsEmpty())
        return;
    if (Mines.IsEmpty())
        Mines.SetNum(field.width * field.height);
    for (int i = 0; i < Mines.Num(); i++)
    {
        if (!field.found(i))
            continue;
        auto &part = Mines[i];
        if (!part)
        {
            part = NewObject<UProceduralMeshComponent>(owner);
            part->SetMaterial(0, Alloy);
            part->SetCollisionEnabled(ECollisionEnabled::NoCollision);
            part->SetCastShadow(!compact && !scene.lightweight);
            part->RegisterComponent();
            source.submit(part);
        }
        const double age = FMath::Max(0., scene.time - scene.opened[i]);
        FVector center = scene.center(i);
        FRotator rotation(0., (i * 73) % 29 - 14., 0.);
        center.Z = scene.biome == Shoal::Biome::Sea ? 9 : 1;
        center.Z += 6 * exp(-age * 6) * sin(age * 15);
        part->SetWorldTransform(FTransform(rotation, center, FVector(87 * scene.progress(i))));
    }
}

// Сектора вращаются вокруг собственных осей. Затухающий отскок считается
// от времени удара, поэтому траектории не зависят от частоты кадров.
void UShoalDiorama::AppendShards(Shoal::Mesh &fx, const Shoal::Scene &scene) const
{
    if (scene.field.result >= 0 || scene.time - scene.blast > 11.)
        return;
    const auto &model = CompactMine;
    for (int i = 0; i < scene.field.width * scene.field.height; ++i)
    {
        if (!scene.revealedMine(i))
            continue;
        const double t = scene.time - scene.blast - scene.field.cells[i].ignitionMs * .001;
        if (t >= 1.45)
            continue;
        for (int k = 0; k < 8; ++k)
        {
            int seed = (i * 47 + k * 31) % 97;
            double angle = k * PI / 4;
            FVector radial(cos(angle), sin(angle), 0);
            double speed = 295 + seed * 2.2, flight = speed / 490;
            double bounce = FMath::Max(0., t - flight);
            double height = FMath::Max(0., speed * t - 490 * t * t) +
                            FMath::Max(0., .34 * speed * bounce - 490 * bounce * bounce);
            if (scene.biome == Shoal::Biome::Sea && bounce > 0)
                continue;
            double size = 100 * (1 - FMath::SmoothStep(flight, flight + .42, t));
            if (size <= 0)
                continue;
            FVector pivot = radial * .21 + FVector(0, 0, .15);
            FVector pos = scene.center(i) + pivot * 100 +
                          radial * ((135 + seed * 1.9) * (FMath::Min(t, flight) + bounce * .35)) +
                          FVector(0, 0, height);
            FQuat spin((radial + FVector(0, 0, .37)).GetSafeNormal(), (k % 2 ? 1 : -1) * t * (9 + seed * .12));
            auto transform = [&](int v) { return pos + spin.RotateVector(model.points[v] - pivot) * size; };
            int stride = scene.field.mines > 200 ? 4 : 1;
            const auto &faces = ShardFaces[k];
            for (int j = 0; j < faces.Num(); j += stride)
            {
                int v = faces[j];
                FColor color = model.colors[v];
                color.A = FMath::Max<uint8>(color.A, 24);
                fx.tri(transform(v), transform(v + 1), transform(v + 2), color);
            }
        }
    }
}
