"""Груз для пирса. Два уровня детализации дубовых бочек с клёпками, пробкой и обручами."""

from math import cos, sin, sqrt, tau

from geometry import Model, Motion


def keg(low):
    """Возвращает бочку в масштабе одной клетки, с точкой вращения в центре массы."""
    m = Model(0, 0, motion=Motion.CASK_LOW if low else Motion.CASK)
    count = 9 if low else 16
    colors = [0xA34817, 0xC4752E, 0x98501E, 0xBD6122, 0xDA8B37]
    for i in range(count):
        a = i * tau / count
        b = (i + 1) * tau / count
        for sign in [-1, 1]:
            r = 0.235
            m.quad(
                (r * cos(a), r * sin(a), 0.32 * sign),
                (r * cos(b), r * sin(b), 0.32 * sign),
                (0.282 * cos(b), 0.282 * sin(b), 0),
                (0.282 * cos(a), 0.282 * sin(a), 0),
                colors[i % 5],
            )
            m.tri(
                (0, 0, 0.319 * sign),
                (r * cos(a), r * sin(a), 0.319 * sign),
                (r * cos(b), r * sin(b), 0.319 * sign),
                0xAB5922,
            )
            if not low:
                m.pole(
                    (0.283 * cos(a), 0.283 * sin(a), 0),
                    (0.236 * cos(a), 0.236 * sin(a), 0.318 * sign),
                    0.004,
                    0x47200C,
                )
    for sign in [-1, 1]:
        for level in [0.255] if low else [0.125, 0.277]:
            z = level * sign
            r = 0.294 - level * 0.145
            for j in range(count):

                def point(i, dz, level_z=z, radius=r):
                    return radius * cos(i * tau / count), radius * sin(i * tau / count), level_z + dz

                m.quad(point(j, -0.027), point(j + 1, -0.027), point(j + 1, 0.027), point(j, 0.027), 0x26343A)
                if not low and j % 2 == 0:
                    m.pole(point(j, -0.012), point(j, 0.011), 0.013, 0xD49B4B)
        m.cone((0, 0, sign * 0.32 - 0.01), 0.247, 0.246, 0.024, 0x48240E, count)
        m.cone((0, 0, sign * 0.335 - 0.012), 0.214, 0.211, 0.021, 0xD79542, count)
    if not low:
        for j in range(-2, 3):
            y = j * 0.072
            dx = sqrt(0.202**2 - y * y)
            m.box((0, y, 0.346), (2 * dx, 0.006, 0.004), 0x77411A)
        m.cone((0.089, 0.066, 0.345), 0.041, 0.038, 0.018, 0x693818, 10)
        m.cone((0.089, 0.066, 0.364), 0.033, 0.031, 0.005, 0xBB7A34, 10)
    return m
