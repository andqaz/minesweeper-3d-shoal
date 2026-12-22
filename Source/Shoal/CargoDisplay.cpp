// Размещает на пирсе трёхмерные бочки из набора Bay и освобождает их при смене сцены.
#include "Diorama.h"
#include "ProceduralMeshComponent.h"

void UShoalDiorama::ClearCargo()
{
    for (auto &part : Cargo)
        if (part)
            part->DestroyComponent();
    Cargo.Reset();
}
void UShoalDiorama::UpdateCargo(AActor *owner, const Shoal::Scene &scene)
{
    const int count = scene.field.width * scene.field.height;
    if (count != Cargo.Num())
    {
        ClearCargo();
        Cargo.SetNum(count);
    }
    bool compact = scene.lightweight || count > 300;
    auto &source = compact ? SmallBarrel : Barrel;
    if (source.points.IsEmpty())
        return;
    auto *material = LoadObject<UMaterialInterface>(nullptr, TEXT("/Game/M_Shoal.M_Shoal"));
    for (int i = 0; i < count; i++)
    {
        auto &part = Cargo[i];
        double age = scene.cargoAge(i);
        double waterTime;
        FVector location = scene.cargoPosition(i, age, waterTime);
        if (waterTime >= 4.9)
        {
            if (part)
                part->SetVisibility(false);
            continue;
        }
        if (!part)
        {
            part = NewObject<UProceduralMeshComponent>(owner);
            part->SetMaterial(0, material);
            part->SetCollisionEnabled(ECollisionEnabled::NoCollision);
            part->SetCastShadow(!compact);
            part->RegisterComponent();
            source.submit(part);
        }
        part->SetVisibility(true);
        double tilt = age < 0         ? 0
                      : waterTime < 0 ? 92 * age / (age - waterTime)
                                      : 92 + sin(waterTime * 3 + i) * 12;
        FRotator rotation(tilt, (i * 73) % 180, age < 0 ? 0 : sin(age * 4) * 15);
        double radius = 90 + (i * 47) % 19;
        part->SetWorldTransform(FTransform(rotation, location, FVector(radius, radius, 100)));
    }
}
