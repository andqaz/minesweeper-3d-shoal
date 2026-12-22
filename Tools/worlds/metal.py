"""Декоративные поверхности игровых фигур. Профили задаются в долях ширины клетки."""

from math import cos, sin, tau

from geometry import Model, Motion

IRON = 0x212A33
BRASS = 0xDD9845
EDGE = 0xFAD586
RED = 0xC2DF0001


def polar(r, angle, z):
    """Возвращает точку кольца на высоте z."""
    return r * cos(angle), r * sin(angle), z


class Figurine(Model):
    """Полигональная миниатюра с двумя вариантами детализации для общей библиотеки миров."""

    def __init__(self, low):
        super().__init__(0, 0, motion=Motion.MINE_LOW if low else Motion.MINE)
        self.low = low
        self.sides = 10 if low else 36

    def profile(self, base, levels, sides=None, offset=0):
        """Вращает ломаную вокруг вертикали. Цвет уровня окрашивает грань от предыдущего уровня."""
        count = sides or self.sides
        r0, z0 = base
        for radius, height, color in levels:
            for i in range(count):
                a = offset + i * tau / count
                b = offset + (i + 1) * tau / count
                p = polar(r0, a, z0)
                q = polar(r0, b, z0)
                if radius:
                    self.quad(p, q, polar(radius, b, height), polar(radius, a, height), color)
                else:
                    self.tri(p, q, (0, 0, height), color)
            r0, z0 = radius, height

    def fittings(self, count, radius, z, size, tint=EDGE):
        """Расставляет шестигранные головки с тёмным ободком по контуру крышки."""
        if self.low:
            return
        for i in range(count):
            center = polar(radius, i * tau / count, z)
            self.cone(center, size * 1.32, size * 1.32, 0.005, IRON, 9)
            self.cone((center[0], center[1], z + 0.005), size, size * 0.86, 0.011, tint, 6)

    def lens(self, z, frame):
        """Формирует утопленное красное стекло с ярким бликом и приподнятой окантовкой."""
        self.profile(
            (0.128, z),
            [
                (0.107, z + 0.023, frame),
                (0.083, z + 0.023, IRON),
                (0.063, z + 0.051, RED),
                (0, z + 0.057, 0x9EFF0302),
            ],
            8 if self.low else 24,
        )
        if not self.low:
            self.cone((-0.018, 0.023, z + 0.057), 0.014, 0.011, 0.004, 0x89FF9279, 9)

    def stud(self, angle, tilt):
        """Рисует округлый выступ по локальной оси сферического корпуса."""
        c, s = cos(angle), sin(angle)
        h, v = cos(tilt), sin(tilt)

        def ring(d, r, i, n):
            across = r * cos(tau * i / n)
            up = r * sin(tau * i / n)
            return (
                c * (d * h - up * v) - s * across,
                s * (d * h - up * v) + c * across,
                0.156 + d * v + up * h,
            )

        n = 5 if self.low else 10
        d, r = 0.238, 0.063
        levels = [(0.295, 0.045, BRASS), (0.385, 0.033, IRON), (0.396, 0, EDGE)]
        if not self.low:
            levels = [
                (0.271, 0.062, IRON),
                (0.285, 0.051, BRASS),
                (0.291, 0.05, EDGE),
                (0.3, 0.037, BRASS),
                (0.368, 0.034, 0x46545B),
                (0.378, 0.039, BRASS),
                (0.393, 0.032, EDGE),
                (0.401, 0, BRASS),
            ]
        for end, rim, tint in levels:
            for i in range(n):
                a, b = ring(d, r, i, n), ring(d, r, i + 1, n)
                if rim:
                    self.quad(a, b, ring(end, rim, i + 1, n), ring(end, rim, i, n), tint)
                else:
                    self.tri(a, b, ring(end, 0, i, n), tint)
            d, r = end, rim
