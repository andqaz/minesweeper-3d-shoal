// Чтение формата Tools/worlds/geometry.py и анимация трёхмерных групп без пересоздания сеток.
#include "Diorama.h"
#include "Components/PointLightComponent.h"
#include "ProceduralMeshComponent.h"
#include "Serialization/MemoryReader.h"

namespace
{
enum Movement : uint32
{
    Still,
    Ship,
    Mill,
    Lights,
    Steam,
    Snow,
    Bird,
    Graze,
    Caravan,
    Dust,
    Mine,
    MineLow,
    Cask,
    CaskLow,
    Nod,
    LeftWing,
    RightWing,
    Tail,
    Altybakan,
    LastSwingPart = Altybakan + 10
};
constexpr int VertexRecordBytes = 40;

UProceduralMeshComponent *MakeModel(AActor *owner, UMaterialInterface *material, Shoal::Mesh &model)
{
    auto *component = NewObject<UProceduralMeshComponent>(owner);
    component->SetMaterial(0, material);
    component->SetCollisionEnabled(ECollisionEnabled::NoCollision);
    component->RegisterComponent();
    model.submit(component);
    return component;
}

FVector ReadPoint(FMemoryReader &reader)
{
    float x, y, z;
    reader << x << y << z;
    return {y, x, z};
}
} // namespace

void UShoalDiorama::Load(AActor *owner, Shoal::Biome biome)
{
    for (auto &item : Objects)
        item->DestroyComponent();
    Objects.Reset();
    for (auto &light : Lanterns)
        light->DestroyComponent();
    Lanterns.Reset();
    if (biome == Shoal::Biome::Winter)
    {
        for (int i = 0; i < 4; i++)
        {
            auto *light = NewObject<UPointLightComponent>(owner);
            light->RegisterComponent();
            light->SetCastShadows(false);
            light->SetLightColor(FLinearColor(1.f, .4f, .08f));
            Lanterns.Add(light);
        }
    }
    Poses.Reset();
    ClearMines();
    ClearCargo();
    DetailedMine = {};
    CompactMine = {};
    Alloy = LoadObject<UMaterialInterface>(nullptr, TEXT("/Game/M_Alloy.M_Alloy"));
    Theme = biome;
    const bool steppe = biome == Shoal::Biome::Steppe;
    const bool desert = biome == Shoal::Biome::Desert;
    const bool sea = biome == Shoal::Biome::Sea;
    const bool winter = biome == Shoal::Biome::Winter;
    auto *surface = LoadObject<UMaterialInterface>(nullptr, steppe ? TEXT("/Game/M_steppe.M_steppe")
                                                            : sea  ? TEXT("/Game/M_ocean.M_ocean")
                                                                   : TEXT("/Game/M_panel.M_panel"));
    Shoal::Mesh ground;
    ground.quad({45, 45, 0}, {45, -45, 0}, {-45, -45, 0}, {-45, 45, 0},
                desert   ? Shoal::ink(0xd4af85, 40)
                : sea    ? Shoal::ink(0x000000, 0)
                : winter ? Shoal::ink(0x233f75, 245)
                         : Shoal::ink(0xffffff, 176));
    for (auto p : ground.points)
        ground.uv.Add({p.Y, p.X});
    Objects.Add(MakeModel(owner, surface, ground));
    Poses.Add({FVector::ZeroVector, 0, Still});

    FString name = steppe   ? TEXT("Steppe")
                   : desert ? TEXT("Dunes")
                   : sea    ? TEXT("Bay")
                   : winter ? TEXT("Noel")
                            : TEXT("Farm");
    auto path = FPaths::ProjectContentDir() / TEXT("Worlds") / (name + TEXT(".bin"));
    TArray<uint8> bytes;
    if (!FFileHelper::LoadFileToArray(bytes, *path))
    {
        UE_LOG(LogTemp, Error, TEXT("Cannot load scenery %s"), *path);
        return;
    }
    FMemoryReader stream(bytes);
    auto *paint = LoadObject<UMaterialInterface>(nullptr, TEXT("/Game/M_Shoal.M_Shoal"));
    while (stream.Tell() < stream.TotalSize())
    {
        uint32 count = 0, type = 0;
        float yaw = 0;
        stream << count << type;
        FVector pos = ReadPoint(stream);
        stream << yaw;
        if (stream.IsError() || count > 100000 ||
            int64(count) * VertexRecordBytes > stream.TotalSize() - stream.Tell())
        {
            UE_LOG(LogTemp, Error, TEXT("Corrupt scenery %s"), *path);
            return;
        }
        Shoal::Mesh model;
        for (uint32 i = 0; i < count; i++)
        {
            FVector a = ReadPoint(stream), b = ReadPoint(stream), c = ReadPoint(stream);
            uint32 tint;
            stream << tint;
            FColor rgb = Shoal::ink(tint);
            if (!(tint >> 24))
                rgb = FLinearColor::FromSRGBColor(rgb).ToFColor(false);
            rgb.A = (tint >> 24) ? tint >> 24 : 8;
            model.tri(a, b, c, rgb);
        }
        if (type == Cask || type == CaskLow)
        {
            (type == Cask ? Barrel : SmallBarrel) = MoveTemp(model);
            continue;
        }
        // Два последних объекта — шаблоны фигур, они не должны появляться в центре карты.
        if (type == Mine || type == MineLow)
        {
            for (auto point : model.points)
                model.uv.Add(FVector2D(point.Y + point.Z * .38, point.X - point.Z * .71));
            if (type == MineLow)
            {
                // Каждый треугольник принадлежит одному сектору исходного корпуса.
                for (auto &group : ShardFaces)
                    group.Reset();
                for (int face = 0; face < model.points.Num(); face += 3)
                {
                    FVector sum = model.points[face] + model.points[face + 1] + model.points[face + 2];
                    int sector = FMath::RoundToInt(atan2(sum.Y, sum.X) * 4 / PI);
                    ShardFaces[(sector + 8) % 8].Add(face);
                }
            }
            (type == Mine ? DetailedMine : CompactMine) = MoveTemp(model);
            continue;
        }
        Objects.Add(MakeModel(owner, paint, model));
        Poses.Add({pos, yaw, type});
    }
}

void UShoalDiorama::Update(AActor *owner, const Shoal::Scene &scene)
{
    const bool reload = !Theme.IsSet() || Theme.GetValue() != scene.biome;
    if (reload)
        Load(owner, scene.biome);
    const FIntPoint size(scene.field.width, scene.field.height);
    const bool layoutChanged = reload || size != LastFieldSize;
    LastFieldSize = size;
    UpdateMines(owner, scene);
    if (scene.biome == Shoal::Biome::Sea)
        UpdateCargo(owner, scene);
    double w = scene.field.width * 100., h = scene.field.height * 100.;
    double unit = FMath::Max(w, h) / 9.;
    double t = scene.time;
    auto anchor = [unit](double value, double size) {
        return FMath::Abs(value) < 4.5 ? value * size / 9.
                                       : FMath::Sign(value) * (size * .5 + (abs(value) - 4.5) * unit);
    };
    for (int i = 0; i < Lanterns.Num(); i++)
    {
        auto *light = Lanterns[i].Get();
        if (layoutChanged)
        {
            light->SetWorldLocation({anchor(i % 2 ? 3.1 : -2.55, h), anchor(i < 2 ? -5.95 : 5.95, w), unit * .94});
            light->SetAttenuationRadius(2.2 * unit);
        }
        light->SetIntensity(unit * unit * (3.5 + .2 * sin(3 * t + i)));
    }
    for (int i = 0; i < Objects.Num(); i++)
    {
        auto &p = Poses[i];
        if (!layoutChanged && p.motion == Still)
            continue;
        auto *obj = Objects[i].Get();
        double phase = t + i * 2.188;
        FVector location(anchor(p.location.X, h), anchor(p.location.Y, w), unit * (p.location.Z - .29));
        // У степи единый масштаб по длинной стороне. На узких полях стадо не сжимается в одну точку.
        const bool steppe = scene.biome == Shoal::Biome::Steppe;
        if (steppe)
            location = unit * (p.location - FVector(0, 0, .29));
        FRotator rotation(0, -FMath::RadiansToDegrees(p.yaw), 0);
        double scale = unit;
        if (p.motion >= Altybakan && p.motion <= LastSwingPart)
        {
            // Ось бревна совпадает с локальной X Unreal. Позы задаются относительно доски.
            const FQuat frame = rotation.Quaternion() * FQuat(FVector::ForwardVector, Swing.angle(t));
            const auto pose = Swing.part(p.motion - Altybakan);
            location += frame.RotateVector(FVector(0, pose.x, pose.z)) * unit;
            const FQuat orientation = frame * FQuat(FVector::ForwardVector, pose.tilt);
            obj->SetWorldTransform(FTransform(orientation, location, FVector(unit)));
            continue;
        }
        switch (p.motion)
        {
        case Ship:
            location.Z += unit * .067 * sin(phase * 1.6);
            location.Y += unit * .21 * cos(phase * .43);
            rotation.Roll = 4.6 * sin(phase * 1.4);
            rotation.Pitch = 3.4 * cos(phase * 1.12);
            rotation.Yaw += 4 * sin(phase * .45);
            break;
        case Mill:
            rotation.Roll = t * 47;
            break;
        case Lights:
            scale *= 1 + .008 * sin(phase * 3);
            obj->SetVisibility(sin(phase * 3.4) > -.92);
            break;
        case Steam: {
            double rise = FMath::Fmod(t * .42 + i * .25, 1.);
            location += unit * FVector(.13 * rise, .51 * rise * rise, 1.54 * rise);
            break;
        }
        case Snow:
            location.Z = unit * (4. - FMath::Fmod(phase * .68, 4.));
            location.Y = unit * .3 * sin(phase);
            break;
        case Caravan:
            location.X += unit * .21 * sin(t * .72);
            location.Z += unit * .018 * sin(phase * 3.8);
            rotation.Yaw += 2.5 * sin(phase * 1.2);
            break;
        case Dust:
            location.Y += unit * (FMath::Fmod(phase * 1.12, 4.) - 2.);
            location.Z += unit * (.29 + .21 * sin(phase * 1.5));
            break;
        case Tail:
            rotation.Pitch = 4 * sin(phase * 2) + 24 * sin(phase * 5.5) * pow(.5 + .5 * cos(phase * .89), 8);
            break;
        case Nod: {
            // Вращение вокруг плеча сохраняет стык шеи с корпусом при подъёме головы.
            const FVector pivot(0, unit * p.location.Z * .42, 0);
            location += rotation.RotateVector(pivot);
            rotation.Roll = 2 + 3.3 * sin(phase * 2.25) - 27 * pow(.5 + .5 * sin(phase * .64), 6);
            rotation.Yaw += 5 * sin(phase * 1.12);
            location -= rotation.RotateVector(pivot);
            break;
        }
        case Graze:
            location.X += unit * .16 * sin(.85 * phase);
            rotation.Yaw += sin(phase) * 21;
            rotation.Roll = 5 * cos(phase * 2.6);
            break;
        case LeftWing:
        case RightWing:
        case Bird:
            if (steppe)
            {
                // Части одной птицы имеют общий угол орбиты и крен на вираже.
                const double a = t * .245 + p.yaw;
                const double beat = 5.9 * t + 17. * p.yaw;
                const double spread = .48 * sin(29. * p.yaw);
                location = unit * FVector((6.82 + spread) * sin(a), (9.35 + spread) * cos(a),
                                          1.74 + .19 * cos(beat * .5));
                rotation.Yaw = FMath::RadiansToDegrees(atan2(-9.35 * sin(a), 6.82 * cos(a)));
                rotation.Roll = 12 * cos(2 * a);
                if (p.motion != Bird)
                    rotation.Roll += (p.motion == LeftWing ? 1 : -1) * (9 + 26 * sin(beat));
                break;
            }
            location = unit * FVector(6.1 * sin(.29 * t + i * .16), 7.6 * cos(.29 * t + i * .16),
                                      2.25 + .21 * cos(phase * 2));
            rotation.Yaw = -t * 16.6 - i * 9;
            rotation.Roll = sin(phase * 6) * 21;
            break;
        default:
            break;
        }
        obj->SetWorldTransform(FTransform(rotation, location, FVector(scale)));
    }
}
