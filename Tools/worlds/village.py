"""Архитектура фермы и зимней деревни, посадки, мельница, гирлянды и снег."""

from math import cos, sin
from random import Random

from craft import cladding
from geometry import Model, Motion
from ornaments import facade
from seasonal import branches, wheat

WOOD = 0x572811
SNOW = 0xBEDAFF
LIGHT = 0xD0FF8D10


def house(x, y, winter, yaw):
    """Собирает дом с двускатной крышей, фасадом и отдельной анимацией трубы."""
    m = Model(x, y, yaw=yaw)
    parts = [m]
    if winter:
        for j in range(14):
            for side in [-1, 1]:
                m.cone(
                    (side * 1.52, j * 0.16 - 1.03, 1.22), 0.04, 0, -0.13 - 0.12 * sin(j * 3.6) ** 2, 0xB2EAFF, 5
                )
    cladding(m, winter)
    facade(m, winter)
    wall = 0x653019 if winter else 0x9C1B0D
    roof = SNOW if winter else 0x172B35
    m.box((0, 0, 0.68), (2.6, 1.82, 1.42), wall)
    for side in [-1, 1]:
        b = 0.92 * side
        m.tri((-1.3, b, 1.36), (1.3, b, 1.36), (0, b, 2.13), wall)
        for i in range(17):
            m.box((-1.24 + i * 0.155, b, 0.7), (0.021, 0.05, 1.34), 0x36160B)
        m.box((1.27 * side, 0, 0.72), (0.11, 1.96, 1.45), 0xF2C584)
        for j in [-1, 1]:
            a = 0.85 * j
            m.box((a, b, 0.83), (0.49, 0.09, 0.57), 0x321709)
            m.box((a, b * 1.04, 0.83), (0.39, 0.07, 0.44), LIGHT if winter else 0x376176)
            m.box((a, b * 1.1, 0.83), (0.04, 0.04, 0.48), WOOD)
            m.box((a, b * 1.1, 0.83), (0.42, 0.04, 0.04), WOOD)
        m.box((0, b, 0.49), (0.83, 0.14, 1.01), 0x422112)
        for s in [-1, 1]:
            m.pole((-0.38, b * 1.09, 0.5 + s * 0.47), (0.38, b * 1.09, 0.5 - s * 0.47), 0.052, 0xF4DEAC)
        m.pole((-1.52, b * 1.17, 1.22), (0, b * 1.17, 2.17), 0.085, 0xF4E3BA)
        m.pole((1.52, b * 1.17, 1.22), (0, b * 1.17, 2.17), 0.085, 0xF4E3BA)
        for i in range(13):
            a = i / 13

            def pt(t, s, side=side):
                return 1.54 * t * side, s * 1.09, 2.19 - 0.94 * t

            m.quad(pt(a, -1), pt(a, 1), pt(a + 0.08, 1), pt(a + 0.08, -1), roof)
            m.pole(pt(a, -1), pt(a, 1), 0.027, 0xE9F5FF if winter else 0x304650)
    m.box((0.65, 0.34, 1.96), (0.31, 0.33, 0.97), 0x682F19)
    m.box((0.65, 0.34, 2.46), (0.44, 0.45, 0.12), roof)
    if winter:
        for i in range(4):
            smoke = Model(x, y, 0, Motion.STEAM, yaw)
            smoke.cone((0.65, 0.34, 2.42), 0.16, 0.1, 0.22, 0x8292A4, 7)
            parts.append(smoke)
        lights = Model(x, y, 0, Motion.LIGHTS, yaw)
        for k in range(23):
            a = (k - 11) * 0.14
            lights.cone(
                (a, -1.13, 2.11 - abs(a) * 0.61),
                0.061,
                0.04,
                0.11,
                [0xCAFF1004, 0x9CFFB91A, 0x9C03BAFF][k % 3],
                6,
            )
        parts.append(lights)
    return parts


def pine(x, y, h, winter, decor=False):
    """Строит ярусы хвои со снежными шапками и спиральной световой нитью."""
    m = Model(x, y)
    m.cone((0, 0, 0), h * 0.07, h * 0.04, h * 0.51, WOOD)
    parts = [m]
    lights = Model(x, y, 0, Motion.LIGHTS)
    for i in range(4):
        r = h * (0.34 - i * 0.056)
        z = h * (0.15 + i * 0.18)
        m.cone((0, 0, z), r, 0, h * 0.39, 0x063623 if winter else 0x205114, 10)
        if winter:
            m.cone((0, 0, z + h * 0.052), r * 0.91, 0, h * 0.37, SNOW, 10)
        branches(m, r, z, i, winter)
        if decor:
            for j in range(15):
                a = j * 0.419 + i
                lights.cone(
                    (cos(a) * r, sin(a) * r, z + 0.04),
                    0.075,
                    0.045,
                    0.1,
                    [0xF0FF1001, 0xBBFF9C00, 0x9C00F4F1][j % 3],
                    5,
                )
    if decor:
        for i in range(5):
            a = i * 1.2566
            lights.tri(
                (0, -0.1, h * 1.1),
                (0.29 * sin(a), -0.1, h * 1.1 + 0.29 * cos(a)),
                (0.29 * sin(a + 2.513), -0.1, h * 1.1 + 0.29 * cos(a + 2.513)),
                LIGHT,
            )
        parts.append(lights)
        for j in range(6):
            a = j * 1.047
            p = (cos(a) * 0.82, sin(a) * 0.82, 0.18)
            m.box(p, (0.45, 0.43, 0.39), [0xB90912, 0x066770, 0xC78818][j % 3])
            m.box(p, (0.075, 0.45, 0.41), 0xFFC229)
    return parts


def mill(x, y):
    """Ставит мельницу с отдельным ротором и решёткой на лопастях."""
    m = Model(x, y)
    m.cone((0, 0, 0), 0.84, 0.52, 2.17, 0xFFEDCA, 12)
    m.cone((0, 0, 2.13), 0.72, 0, 0.85, 0x923018, 12)
    m.box((0, -0.78, 0.38), (0.43, 0.15, 0.76), WOOD)
    for k in range(3):
        m.cone((0, 0, 0.44 + 0.62 * k), 0.805 - 0.09 * k, 0.805 - 0.09 * k, 0.086, WOOD, 12)
    blades = Model(x, y, 2.09, Motion.MILL)
    for i in range(4):
        a = i * 1.5707963

        def pt(r, w, a=a):
            return cos(a) * r - sin(a) * w, -0.88, sin(a) * r + cos(a) * w

        blades.pole(pt(0, 0), pt(1.75, 0), 0.066, WOOD)
        blades.quad(pt(0.45, 0), pt(1.75, 0), pt(1.75, 0.34), pt(0.45, 0.34), 0xFFDA87)
        for j in range(7):
            blades.pole(pt(0.46 + j * 0.21, 0), pt(0.46 + j * 0.21, 0.34), 0.026, WOOD)
    return [m, blades]


def village(winter):
    """Размещает группы объектов по краям поля, оставляя центр доступным для игры."""
    rng = Random(913)
    models = house(-6.95, 1.35, winter, 0.27) + house(8.9, -3.7, winter, -0.53) + house(1, 8.54, winter, 0.15)
    models += pine(6.77, 1.26, 3.63, True, True) if winter else mill(6.88, 1.33)
    models += pine(2.6, -8.1, 2.51, True, True) if winter else mill(-2.53, -8.7)
    for x, y in [(-9, 3.8), (-6.3, 4.6), (6.1, -3.51), (10.1, 2.41), (-7.5, -3.31), (-2, -8.6), (4, 7.6)]:
        for j in range(4):
            models += pine(
                x + rng.uniform(-0.6, 0.6), y + rng.uniform(-0.95, 0.95), rng.uniform(1.2, 2.62), winter
            )
    for side in [-1, 1]:
        fence = Model(side * 5.43, 0)
        for j in range(13):
            fence.box((0, j * 0.78 - 4.68, 0.33), (0.13, 0.13, 0.68), WOOD)
            if j < 12:
                for z in [0.19, 0.48]:
                    fence.box((0, j * 0.78 - 4.29, z), (0.09, 0.79, 0.09), 0xB58142)
                if winter:
                    fence.box((0, j * 0.78 - 4.29, 0.55), (0.11, 0.79, 0.062), SNOW)
        models.append(fence)
        if winter:
            cable = Model(side * 5.43, 0, 0, Motion.LIGHTS)
            for j in range(49):
                cable.cone(
                    (0, j * 0.195 - 4.68, 0.64 - 0.14 * abs(sin(j * 0.785))),
                    0.044,
                    0.041,
                    0.086,
                    [LIGHT, 0xAAFF1504, 0xBD05B8FF][j % 3],
                    5,
                )
            models.append(cable)
        else:
            crops = Model(side * 9.8, side * 1.1)
            for row in range(6):
                crops.box((row * 0.52 * side, 0, 0.026), (0.44, 10, 0.09), 0x663813)
                for j in range(26):
                    wheat(
                        crops,
                        row * 0.52 * side,
                        j * 0.38 - 4.8,
                        rng.uniform(0.25, 0.61),
                        rng.choice([0xFFB523, 0xD39A21, 0xB99212]),
                    )
            models.append(crops)
            hay = Model(side * 6.7, -1.45)
            for j in range(3):
                hay.cone((j * 0.67 * side, 0, 0), 0.32, 0.32, 0.51, 0xE09B24, 10)
                hay.cone((j * 0.67 * side, 0, 0.24), 0.33, 0.33, 0.051, WOOD, 10)
            models.append(hay)
    if winter:
        for i in range(10):
            flakes = Model(0, 0, 0, Motion.SNOW)
            for j in range(64):
                a, b = rng.uniform(-16, 16), rng.uniform(-12, 12)
                if abs(a) < 5.3 and abs(b) < 5.3:
                    continue
                r = rng.uniform(0.018, 0.064)
                flakes.tri((a - r, b, 0), (a, b + r, 0), (a + r, b, 0), 0x53FFFFFF)
            models.append(flakes)
    return models
