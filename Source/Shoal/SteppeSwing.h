// Физика алтыбақана для диорамы. Угол общего подвеса учитывает массу
// двух детей через приведённую длину маятника, время поступает от сцены.
#pragma once
#include <cmath>

namespace Shoal
{
/// Интегрирует движение в системе координат модели независимо от размера сетки.
class SteppeSwing
{
public:
    /// Обновляет маятник по игровому времени в секундах и возвращает угол в радианах.
    double angle(double time)
    {
        if (last < 0 || time < last)
            last = time;
        // При возврате из паузы отбрасываем пропущенное время, чтобы не было рывка.
        const double dt = time - last;
        last = time;
        if (dt < .5)
            remainder += dt;
        while (remainder >= step)
        {
            const double gravity = 9.81 / length;
            // Дети поддерживают амплитуду вблизи нижней точки. В крайних точках работает тяжесть.
            const double push = .19 * std::exp(-24. * displacement * displacement);
            velocity += step * ((push - .092) * velocity - gravity * std::sin(displacement));
            displacement += step * velocity;
            remainder -= step;
        }
        return displacement;
    }

    /// Положение детали в плоскости качания относительно оси бревна, метры и радианы.
    struct Pose
    {
        double x, z, tilt;
    };

    /// Возвращает позу в системе доски. Индекс 0 соответствует подвесу,
    /// далее по пять деталей на ребёнка в порядке генератора altybakan.py.
    Pose part(int index) const
    {
        if (index == 0)
            return {0, 0, 0};
        const double side = index <= 5 ? -1. : 1.;
        // При движении в разные стороны дети по очереди приседают и выпрямляются.
        const double drive = side * (.79 * velocity + .72 * displacement);
        const Point ankle{side * .82, -2.6 + .08};
        const Point hip{ankle.x + .032 * side - .085 * displacement, ankle.z + .575 + .066 * drive};
        const double lean = .115 * side - .57 * displacement + .065 * velocity;
        const Point shoulder{hip.x - .397 * std::sin(lean), hip.z + .397 * std::cos(lean)};
        const Point hand{side * .76 * 1.49 / 2.68, -1.49};
        const Point knee = joint(ankle, hip, .325, side);
        const Point elbow = joint(shoulder, hand, .255, side);
        switch ((index - 1) % 5)
        {
        case 0:
            return {hip.x, hip.z, lean};
        case 1:
            return segment(ankle, knee);
        case 2:
            return segment(knee, hip);
        case 3:
            return segment(shoulder, elbow);
        default:
            return segment(elbow, hand);
        }
    }

private:
    struct Point
    {
        double x, z;
    };
    static Pose segment(Point a, Point b)
    {
        return {a.x, a.z, std::atan2(a.x - b.x, b.z - a.z)};
    }
    // Пересечение окружностей одинакового радиуса фиксирует длину обеих костей.
    static Point joint(Point a, Point b, double radius, double side)
    {
        const double x = b.x - a.x, z = b.z - a.z;
        const double offset = radius * radius / (x * x + z * z) - .25;
        const double k = side * std::sqrt(offset > 0 ? offset : 0);
        return {(a.x + b.x) * .5 - z * k, (a.z + b.z) * .5 + x * k};
    }
    static constexpr double length = 1.86;
    static constexpr double step = 1. / 120.;
    double last = -1;
    double remainder = 0;
    double displacement = .38;
    double velocity = 0;
};
} // namespace Shoal
