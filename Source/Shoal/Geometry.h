// Буфер треугольников для динамической поверхности, плит и частиц Unreal.
#pragma once
#include "CoreMinimal.h"
class UProceduralMeshComponent;
namespace Shoal
{
/// Преобразует цвет sRGB и интенсивность свечения в данные вершины.
inline FColor ink(uint32 rgb, uint8 glow = 12)
{
    return FColor(rgb >> 16, rgb >> 8, rgb, glow);
}
/// Собирает независимые грани с плоскими нормалями в одну секцию.
struct Mesh
{
    TArray<FVector> points, normals;
    TArray<int32> indices;
    TArray<FVector2D> uv;
    TArray<FColor> colors;
    /// Сохраняет ёмкость массивов для следующего кадра воды или травы.
    void reset();
    /// Добавляет треугольник с указанным цветом.
    void tri(FVector a, FVector b, FVector c, FColor color);
    /// Строит четырёхугольник по периметру.
    void quad(FVector a, FVector b, FVector c, FVector d, FColor color);
    /// Строит скруглённую плиту с фаской вокруг центра p.
    void tile(FVector p, double radius, double thickness, FColor color);
    /// Загружает секцию без физической коллизии. Клики вычисляются на плоскости.
    void submit(UProceduralMeshComponent *target);
};
} // namespace Shoal
