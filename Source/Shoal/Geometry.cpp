// Триангуляция процедурных объектов игрового поля и загрузка в Unreal.
#include "Geometry.h"
#include "ProceduralMeshComponent.h"
namespace Shoal
{
void Mesh::reset()
{
    points.Reset();
    normals.Reset();
    indices.Reset();
    uv.Reset();
    colors.Reset();
}

void Mesh::tri(FVector a, FVector b, FVector c, FColor color)
{
    int i = points.Num();
    FVector normal = ((c - a) ^ (b - a)).GetSafeNormal();
    points.Append({a, b, c});
    indices.Append({i, i + 1, i + 2});
    for (int k = 0; k < 3; k++)
    {
        normals.Add(normal);
        colors.Add(color);
    }
}
void Mesh::quad(FVector a, FVector b, FVector c, FVector d, FColor color)
{
    tri(a, b, c, color);
    tri(a, c, d, color);
}
void Mesh::tile(FVector p, double radius, double thickness, FColor color)
{
    auto corner = [&](int i, double inset) {
        int side = (i % 16) / 4;
        double angle = -PI * (side * .5 + (i % 4) / 6.);
        double r = radius - 10;
        return p + FVector(side == 0 || side == 3 ? r : -r, side < 2 ? -r : r, 0) +
               FVector(cos(angle), sin(angle), 0) * (10 - inset);
    };
    const FVector down(0, 0, -thickness);
    for (int i = 0; i < 16; i++)
    {
        FVector a = corner(i, 3), b = corner(i + 1, 3), c = corner(i + 1, 0) - FVector(0, 0, 3),
                d = corner(i, 0) - FVector(0, 0, 3);
        tri(p, a, b, color);
        quad(a, d, c, b, color);
        quad(d, d + down, c + down, c, color);
    }
}
void Mesh::submit(UProceduralMeshComponent *target)
{
    if (points.IsEmpty())
    {
        if (target->GetNumSections())
            target->ClearAllMeshSections();
        return;
    }
    auto *section = target->GetProcMeshSection(0);
    if (section && section->ProcVertexBuffer.Num() == points.Num() &&
        section->ProcIndexBuffer.Num() == indices.Num() &&
        // UpdateMeshSection не заменяет индексы при совпадении размеров разных сеток.
        FMemory::Memcmp(section->ProcIndexBuffer.GetData(), indices.GetData(), indices.Num() * sizeof(int32)) == 0)
    {
        target->UpdateMeshSection(0, points, normals, uv, colors, {});
    }
    else
        target->CreateMeshSection(0, points, indices, normals, uv, colors, {}, false);
}
} // namespace Shoal
