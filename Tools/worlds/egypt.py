"""Долина Нила. Каменные ярусы пирамид, расписные обелиски, оазис и лагерь каравана."""

from math import cos, pi, sin
from random import Random

from caravan import camel, guide
from geometry import Model, Motion
from ornaments import portal
from seasonal import pottery


def pyramid(x, y, r, angle):
    """Строит усечённые ярусы с отдельными блоками известняка и золотым навершием."""
    m = Model(x, y, 0, yaw=angle)
    rng = Random(int(r * 100))
    count = 16
    height = r * 1.4
    portal(m,r)
    for k in range(count):
        span = r * (1 - k / count)
        z = k * height / count
        for side in range(4):
            a = side * pi / 2
            pieces = max(2, 12 - k)
            for j in range(pieces):
                u = span * ((j + 0.5) * 2 / pieces - 1)
                tint = rng.choice([0xD49448, 0xE7A354, 0xF0BB6B, 0xD99A54])
                m.box(
                    (u * cos(a) - span * sin(a), span * cos(a) + u * sin(a), z + height / count * 0.5),
                    (span * 2 / pieces, 0.16, height / count),
                    tint,
                    a,
                )
        m.box((0, 0, z + height / count * 0.45), (span * 2, span * 2, height / count), 0xCE863D)
    for i in range(4):
        a = i * pi / 2 + pi / 4
        b = a + pi / 2
        m.tri(
            (0.292 * cos(a), 0.292 * sin(a), height - 0.05),
            (0.292 * cos(b), 0.292 * sin(b), height - 0.05),
            (0, 0, height + 0.32),
            0xFFBD28,
        )
    return m


def obelisk(x, y):
    """Ставит обелиск с полосами синей глазури и золотой вершиной."""
    m = Model(x, y)
    for i in range(3):
        m.box((0, 0, 0.081 + i * 0.157), (0.98 - i * 0.197, 0.98 - i * 0.197, 0.16), 0xC78A49)
    m.box((0, 0, 1.53), (0.47, 0.47, 2.2), 0xEFBB6B)
    for i in range(4):
        a = i * pi / 2
        m.tri(
            (0.24 * (cos(a) - sin(a)), 0.24 * (cos(a) + sin(a)), 2.63),
            (0.24 * (-cos(a) - sin(a)), 0.24 * (cos(a) - sin(a)), 2.63),
            (0, 0, 3.16),
            0xFFB828,
        )
        for j in range(9):
            m.box(
                (0.238 * sin(a), -0.238 * cos(a), 0.692 + j * 0.191),
                (0.093 + 0.091 * sin(j * 1.3) ** 2, 0.019, 0.069),
                0x364657,
                a,
            )
    for h in (0.56, 2.4, 2.53):
        m.box((0, 0, h), (0.492, 0.492, 0.071), 0x096788)
    return m


def camp(x, y):
    """Разворачивает полосатый тент с растяжками и тканым ковром."""
    m = Model(x, y, yaw=-0.24)
    pottery(m)
    for i in range(12):
        u = i * 0.19 - 1.14
        for s in [-1, 1]:
            m.quad(
                (u, 0, 1.436),
                (u + 0.19, 0, 1.436),
                (u + 0.19, 0.88 * s, 0.89),
                (u, 0.88 * s, 0.89),
                (0x7F140D, 0xF3D789, 0x092B42, 0x092B42)[i % 4],
            )
    for s in [-1, 1]:
        m.pole((s * 1.12, 0, 0), (s * 1.12, 0, 1.54), 0.044, 0x321209)
        for v in [-1, 1]:
            m.pole((s * 1.12, v * 0.865, 0), (s * 1.12, v * 0.865, 0.92), 0.04, 0x472310)
            m.pole((s * 1.12, v * 0.865, 0.87), (s * 1.54, v * 1.24, 0), 0.018, 0x5A300F)
    m.box((0, -0.65, 0.017), (1.94, 1.79, 0.035), 0x901B17)
    for i in range(9):
        m.box((i * 0.206 - 0.81, -0.65, 0.04), (0.08, 1.69, 0.016), 0xE8812C)
    return m


def egypt():
    """Располагает достопримечательности вокруг игрового поля и добавляет летящий песок."""
    rng = Random(113)
    objects = [
        pyramid(-8.27, 2.75, 2.41, 0.19),
        pyramid(-11.5, 6.36, 1.96, 0.31),
        pyramid(9.87, 4.5, 1.89, -0.23),
        pyramid(0.86, 9.17, 2.6, 0.18),
        camp(7.92, -3.92),
        obelisk(5.62, 3.52),
        obelisk(-5.68, -3.8),
        camel(6.48, 1.17, 0x082E53),
        camel(6.39, -1.17, 0xB12A12),
        camel(-7.31, -1.49, 0x0D5859),
        camel(1.1, -8.96, 0x8B150B),
        guide(6.35, 2.86, 0x123B65),
        guide(7.51, -2.05, 0xF0C684),
        guide(-6.08, -2.98, 0x182847),
    ]
    for x, y in [(10.11, 0.53), (-9.55, -4.73), (-4.0, 8.32), (-2.45, -8.46)]:
        m = Model(x, y)
        objects.append(m)
        m.cone((0, 0, -0.1), 2.14, 1.93, 0.14, 0xEBCD87, 23, 0.72)
        m.cone((0, 0, 0.03), 1.75, 1.71, 0.04, 0x038D99, 23, 0.68)
        for k in range(5):
            a = k * 1.257
            tx, ty = 1.74 * cos(a), 1.24 * sin(a)
            h = rng.uniform(1.15, 2.04)
            for j in range(9):
                m.cone((tx, ty, h * j / 9), 0.117, 0.08, h / 9 + 0.02, 0x743711, 8)
            for j in range(11):
                b = 0.571 * j
                m.quad(
                    (tx, ty, h),
                    (tx + 0.56 * cos(b - 0.32), ty + 0.56 * sin(b - 0.32), h + 0.24),
                    (tx + 1.16 * cos(b), ty + 1.16 * sin(b), h - 0.33),
                    (tx + 0.56 * cos(b + 0.32), ty + 0.56 * sin(b + 0.32), h + 0.24),
                    rng.choice([0x327027, 0x679925, 0x14502A]),
                )
    for i in range(6):
        m = Model((-1) ** i * 8, rng.uniform(-4.0, 4.0), 0.13, Motion.DUST)
        for j in range(23):
            x, y = rng.uniform(-0.91, 0.91), rng.uniform(-1.8, 1.8)
            m.tri((x, y, 0.09), (x + 0.11, y, 0.09), (x + 0.06, y, 0.14), 0xFFBB4A)
        objects.append(m)
    return objects
