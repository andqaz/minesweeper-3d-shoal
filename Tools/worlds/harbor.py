"""Бухта с парусниками, тропическими островами, волнорезами и деревянными причалами."""

from itertools import pairwise
from math import cos, pi, sin
from random import Random

from craft import deck
from geometry import Model, Motion
from ornaments import stern
from seasonal import rigging

WOOD = 0x492211
GOLD = 0xE09932
ROPE = 0x100D0B


def ship(x, y, yaw, red):
    """Создаёт парусник с килем, высоким кормовым замком, пушками и надутыми парусами."""
    m = Model(x, y, 0.04, Motion.SHIP, yaw)
    hull = [(-1.92, 0.38), (-1.6, 0.63), (-0.5, 0.69), (0.85, 0.63), (1.55, 0.44), (2.19, 0)]
    for (a, w), (b, v) in pairwise(hull):
        m.quad((a, -w, 0.55), (b, -v, 0.55), (b, v, 0.55), (a, w, 0.55), 0xA45A25)
        for side in [-1, 1]:

            def pt(s, r, k, side=side):
                return s * (0.88 + 0.12 * k), side * r * (0.72 + 0.28 * k), -0.08 + 0.7 * k

            for low, high, c in [
                (0, 0.49, 0x23140D),
                (0.49, 0.54, GOLD),
                (0.54, 0.92, WOOD),
                (0.92, 1, 0xF2B84D),
            ]:
                m.quad(pt(a, w, low), pt(b, v, low), pt(b, v, high), pt(a, w, high), c)
    deck(m, hull)
    stern(m)
    rigging(m)
    m.box((-1.48, 0, 0.71), (0.84, 1.05, 0.48), WOOD)
    m.box((-1.5, 0, 0.98), (0.93, 1.15, 0.08), GOLD)
    for side in [-1, 1]:
        for i in range(5):
            m.box((i * 0.42 - 0.88, 0.64 * side, 0.42), (0.19, 0.19, 0.17), 0x090807)
            m.box((-1.81 + 0.15 * i, 0.535 * side, 0.78), (0.095, 0.04, 0.13), 0x45FF991C)
        m.pole((-1.35, side * 0.44, 0.74), (1.13, side * 0.49, 0.75), 0.033, GOLD)
    m.pole((1.25, 0, 0.46), (2.93, 0, 1.0), 0.062, WOOD)
    m.pole((2.91, 0, 1.0), (0.92, 0, 2.69), 0.014, ROPE)
    m.tri((2.7, 0, 1.06), (1.22, 0, 2.32), (1.39, 0, 1.03), 0xF1D8A4)
    for mast, height, width in [(-1.39, 2.41, 0.56), (-0.28, 3.23, 1.08), (0.98, 2.8, 0.84)]:
        m.pole((mast, 0, 0.55), (mast, 0, height), 0.049, WOOD)
        m.cone((mast, 0, height - 0.29), 0.13, 0.19, 0.14, WOOD)
        for sign in [-1, 1]:
            m.pole((mast, 0, height - 0.15), (mast - 0.36, 0.61 * sign, 0.59), 0.014, ROPE)
        for level in range(2):
            top = height - 0.36 - level * (height - 1.22) * 0.47
            spread = width * (0.68 if level == 0 else 1)
            m.pole((mast, -spread, top), (mast, spread, top), 0.042, WOOD)

            def sail(u, v, mast=mast, spread=spread, top=top, height=height):
                return (
                    mast + 0.37 * sin(v * pi) + 0.16 * (1 - u * u) - u * 0.25,
                    spread * u * (0.94 + 0.08 * v),
                    top - v * ((height - 1.22) * 0.45 - 0.095 * u * u),
                )

            for j in range(8):
                for k in range(5):
                    u, v = j / 4 - 1, k / 5
                    tint = (
                        (0x941611 if red else 0x161921)
                        if (j in (0, 7) or (mast < 0 and level == 0 and mast > -1))
                        else 0xF7DDA8
                    )
                    m.quad(sail(u, v), sail(u + 0.25, v), sail(u + 0.25, v + 0.2), sail(u, v + 0.2), tint)
        if mast == -0.28:
            # Кости и череп повторяют кривизну нижнего марселя.
            for sign in (-1, 1):
                m.pole(sail(-0.31, 0.52 + sign * 0.22), sail(0.31, 0.52 - sign * 0.22), 0.04, 0xFFE2AF)
            u, v, z = sail(0, 0.44)
            m.cone((u + 0.01, v, z), 0.153, 0.139, 0.14, 0xFFEDCB)
            for sign in (-1, 1):
                m.box((u + 0.09, v + 0.063 * sign, z + 0.144), (0.052, 0.045, 0.016), 0x100909)
        m.quad(
            (mast, 0, height),
            (mast - 0.66, 0.08, height + 0.14),
            (mast - 0.59, 0.08, height - 0.22),
            (mast, 0, height - 0.3),
            0x0C0A0B,
        )
        for sign in [-1, 1]:
            m.pole(
                (mast - 0.48, 0.046, height - 0.12 * sign - 0.06),
                (mast - 0.2, 0.021, height + 0.12 * sign - 0.06),
                0.026,
                0xFFEFD4,
            )
    return m


def harbor():
    """Располагает суда и острова по периметру свободной акватории."""
    rng = Random(761)
    models = [ship(-6.99, -1.63, 1.01, False), ship(7.02, 1.15, 2.21, True), ship(-1, 9.8, 0.22, False)]
    for x, y, r in [
        (-10, 4.1, 3.3),
        (10, -5.8, 3.6),
        (-11, -6, 2.7),
        (11, 7, 3.2),
        (-5, 8, 2.4),
        (5, 9, 3.1),
        (0, -10, 3.7),
    ]:
        m = Model(x, y)
        models.append(m)
        m.cone((0, 0, -0.32), r * 1.1, r * 0.8, 0.58, 0xFAC36A, 17, 0.83)
        m.cone((0, 0, 0.24), r * 0.7, r * 0.54, 0.26, 0x3A7C22, 13, 0.82)
        for i in range(17):
            a = i * 6.28 / 17
            # Оставляем проход к настилу без валунов.
            if (x == -10 and y > 0 and cos(a) > 0.72) or (x == 10 and y < 0 and cos(a) < -0.68):
                continue
            m.cone(
                (cos(a) * r * 1.015, sin(a) * r * 0.834, -0.09),
                rng.uniform(0.18, 0.56),
                0.16,
                rng.uniform(0.23, 0.77),
                rng.choice([0x564533, 0x877459, 0x706058]),
                6,
            )
        for i in range(5):
            a, b = rng.uniform(-1.2, 1.2), rng.uniform(-0.8, 0.8)
            h = rng.uniform(1.1, 2.28)
            m.pole((a, b, 0.3), (a + 0.35, b, h), 0.114, WOOD)
            for j in range(9):
                c = j * 0.698

                def leaf(t, d, a=a, b=b, c=c, h=h):
                    return (
                        a + 0.35 + cos(c) * t - sin(c) * d,
                        b + sin(c) * t + cos(c) * d,
                        h + sin(t * 3.5) * 0.36 - 0.12 * t,
                    )

                for sign in [-1, 1]:
                    m.quad(
                        leaf(0, 0),
                        leaf(0.49, 0.18 * sign),
                        leaf(1.16, 0),
                        leaf(0.6, 0),
                        rng.choice([0x146329, 0x529932, 0x8CAD28]),
                    )
    for side in [-1, 1]:
        m = Model(side * 7.1, -side * 4.55, 0, yaw=-0.2 * side)
        models.append(m)
        # Настил выше верхней кромки дёрна (0.50), опоры вынесены за его края.
        for j in range(18):
            t = (j - 8.5) * 0.19
            m.box((t, 0, 0.598), (0.18, 0.99, 0.105), rng.choice([0x713815, 0x985325, 0xBC7432]))
            for sign in (-1, 1):
                m.cone((t, 0.382 * sign, 0.65), 0.022, 0.017, 0.012, 0x2B2017, 6)
        for sign in (-1, 1):
            m.box((0, 0.37 * sign, 0.49), (3.39, 0.115, 0.11), WOOD)
            for j in range(5):
                t = j * 0.781 - 1.562
                m.cone((t, 0.551 * sign, -0.19), 0.092, 0.08, 1.15, WOOD, 12)
                m.cone((t, 0.551 * sign, 0.959), 0.072, 0.064, 0.016, 0xBE8041, 12)
                for z in (0.83, 0.863, 0.895):
                    m.cone((t, 0.551 * sign, z), 0.091, 0.091, 0.026, 0xB48948, 12)
                if j:
                    for k in range(8):
                        a = k / 8
                        b = (k + 1) / 8
                        m.pole(
                            (t - 0.781 * a, 0.551 * sign, 0.86 - 0.13 * sin(pi * a)),
                            (t - 0.781 * b, 0.551 * sign, 0.86 - 0.13 * sin(pi * b)),
                            0.022,
                            0xD2AD6E,
                        )
        for j in range(3):
            t = j * 0.43 - 0.59
            for z, lo, hi in [(0.65, 0.155, 0.193), (0.88, 0.193, 0.155)]:
                m.cone((t, 0.21, z), lo, hi, 0.23, 0x934921, 14)
            for z in (0.707, 0.858, 1.014):
                m.cone(
                    (t, 0.21, z),
                    0.188 if z != 0.858 else 0.202,
                    0.187 if z != 0.858 else 0.202,
                    0.037,
                    0x362F27,
                    14,
                )
            m.cone((t, 0.21, 1.111), 0.139, 0.139, 0.012, 0xC58D51, 14)
        m.box((1.15, -0.12, 0.837), (0.39, 0.39, 0.37), 0xA66523)
        for n in (-1, 1):
            m.pole((0.98, -0.12 + 0.17 * n, 1.03), (1.32, -0.12 - 0.17 * n, 1.03), 0.022, 0x633011)
    return models
