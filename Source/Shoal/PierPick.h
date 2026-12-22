// Выбор неподвижного груза для Unreal и WebAssembly. Координаты отсчитываются
// от центра поля в клетках, по горизонтали вправо и по вертикали к дальнему ряду.
#pragma once
#include "Field.h"
#ifndef __wasm__
#include <cmath>
#endif

namespace Shoal
{
/// Возвращает индекс ближайшей бочки или -1 для свободного луча.
/// x, y задают пересечение луча с нулевой плоскостью, dx, dy — смещение на единицу высоты.
inline int pickCargo(const Field &field, double x, double y, double dx, double dy)
{
#ifdef __wasm__
    const auto root = [](double v) { return __builtin_sqrt(v); };
#else
    const auto root = [](double v) { return std::sqrt(v); };
#endif
    const auto magnitude = [](double v) { return v < 0 ? -v : v; };
    constexpr double top = .714, middle = .38, base = .06;
    double highest = 0;
    int hit = -1;
    for (int i = 0; i < field.width * field.height; ++i)
    {
        if (field.cells[i].open)
            continue;
        const double px = x + (field.width - 1) * .5 - i % field.width;
        const double py = y - (field.height - 1) * .5 + i / field.width;
        // Отбрасываем бочки вне проекции луча до проверки двух усечённых конусов.
        if (magnitude(px + dx * middle) > .31 + .34 * magnitude(dx) ||
            magnitude(py + dy * middle) > .31 + .34 * magnitude(dy))
            continue;
        const double scale = .9 + (i * 47 % 19) * .01;
        for (int half = 0; half < 2; ++half)
        {
            const double z = half ? middle : top;
            if (z <= highest)
                break;
            const double length = half ? middle - base : top - middle;
            const double r = (half ? .282 : .247) * scale;
            const double dr = (half ? -.035 : .035) * scale / length;
            const double a = px + z * dx, b = py + z * dy;
            const double c = a * a + b * b - r * r;
            double depth = 0;
            if (c > 0)
            {
                // Первый корень уравнения расстояния до оси. Такая форма устойчива у края крышки.
                const double k = a * dx + b * dy + r * dr;
                const double d = k * k - (dx * dx + dy * dy - dr * dr) * c;
                if (d < 0)
                    continue;
                const double divisor = k + root(d);
                if (divisor <= 0)
                    continue;
                depth = c / divisor;
                if (depth > length)
                    continue;
            }
            if (z - depth > highest)
            {
                highest = z - depth;
                hit = i;
            }
            break;
        }
    }
    return hit;
}
} // namespace Shoal
