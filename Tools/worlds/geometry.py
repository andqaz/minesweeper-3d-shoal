"""Геометрия миниатюр в метрах. Единый формат треугольников для Unreal и Three.js."""

import struct
from enum import IntEnum
from math import cos, sin, tau
from pathlib import Path


class Motion(IntEnum):
    """Идентификаторы движений, одинаковые для двух реализаций сцены."""

    (
        STILL,
        SHIP,
        MILL,
        LIGHTS,
        STEAM,
        SNOW,
        BIRD,
        GRAZE,
        CARAVAN,
        DUST,
        MINE,
        MINE_LOW,
        CASK,
        CASK_LOW,
        NOD,
        LEFT_WING,
        RIGHT_WING,
        TAIL,
        SWING,
    ) = range(19)


class Model:
    """Собирает треугольники относительно центра движения и точки привязки на поле."""

    def __init__(self, x, y, z=0, motion=Motion.STILL, yaw=0):
        self.pose = x, y, z, yaw
        self.motion = motion
        self.data = bytearray()

    def tri(self, a, b, c, color):
        """Добавляет грань с цветом RGB и необязательной силой свечения в старшем байте."""
        self.data += struct.pack("<9fI", *a, *b, *c, color)

    def quad(self, a, b, c, d, color):
        """Разбивает четырёхугольник на пару треугольников."""
        self.tri(a, b, c, color)
        self.tri(a, c, d, color)

    def box(self, p, size, color, angle=0):
        """Строит брус с поворотом вокруг вертикали."""
        x, y, z = p
        dx, dy, dz = (v * 0.5 for v in size)

        def corner(i, j, k):
            return (
                x + i * dx * cos(angle) - j * dy * sin(angle),
                y + i * dx * sin(angle) + j * dy * cos(angle),
                z + k * dz,
            )

        rings = [
            [corner(i, j, k) for i, j in [(1, 1), (-1, 1), (-1, -1), (1, -1)]]
            for k in (-1, 1)
        ]
        self.quad(*rings[1], color)
        self.quad(*reversed(rings[0]), color)
        for i in range(4):
            self.quad(rings[0][i - 1], rings[0][i], rings[1][i], rings[1][i - 1], color)

    def cone(self, p, r, top, h, color, n=9, ratio=1):
        """Строит усечённый конус от основания p с растяжением по Y."""
        x, y, z = p

        def point(i, k):
            a = tau * i / n
            radius = top if k else r
            return x + radius * cos(a), y + radius * sin(a) * ratio, z + k * h

        for i in range(n):
            self.tri(point(i, 0), point(i + 1, 0), point(i, 1), color)
            if top:
                self.tri(point(i, 1), point(i + 1, 0), point(i + 1, 1), color)
                self.tri(point(i, 1), point(i + 1, 1), (x, y, z + h), color)

    def pole(self, a, b, r, color):
        """Соединяет две точки объёмной балкой с квадратным сечением."""
        from math import hypot

        x, y, z = [j - i for i, j in zip(a, b)]
        length = hypot(x, y, z)
        if length < 1e-6:
            return
        flat = hypot(x, y)
        u, v = (-y / flat, x / flat) if flat else (1, 0)

        def rim(p, i):
            c = r * cos(i * tau / 4)
            s = r * sin(i * tau / 4) / length
            return (
                p[0] + u * c - z * v * s,
                p[1] + v * c + z * u * s,
                p[2] + (x * v - y * u) * s,
            )

        for i in range(4):
            self.quad(rim(a, i), rim(a, i + 1), rim(b, i + 1), rim(b, i), color)


def save(name, models, *, native_only=False):
    """Пишет один и тот же поток в ресурсы пакета Unreal и локальный веб-каталог."""
    root = Path(__file__).resolve().parents[2]
    data = bytearray()
    for m in models:
        if m.data:
            data += struct.pack("<II4f", len(m.data) // 40, m.motion, *m.pose) + m.data
    for folder in ("Content/Worlds",) if native_only else ("Content/Worlds", "Web"):
        (root / folder / (name + ".bin")).write_bytes(data)
    print(name, len(models), len(data))
