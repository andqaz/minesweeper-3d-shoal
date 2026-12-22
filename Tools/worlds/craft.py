"""Детали для близких ракурсов камеры. Добавляет настил, ограждения, такелаж и отделку домов."""

from itertools import pairwise


def deck(model, hull):
    """Раскладывает доски и поручни по сужающимся шпангоутам, ставит орудия и люки."""
    for (a, w), (b, v) in pairwise(hull):
        for i in range(12):
            lo = i / 6 - 1
            hi = lo + 0.156
            model.quad(
                (a, lo * w, 0.557),
                (b, lo * v, 0.557),
                (b, hi * v, 0.557),
                (a, hi * w, 0.557),
                (0xB3692E, 0xD28D4A, 0xC37B37)[i % 3],
            )
        for side in [-1, 1]:
            model.pole((a, w * side, 0.79), (b, v * side, 0.79), 0.032, 0xD2A145)
            posts = max(2, round((b - a) / 0.18))
            for i in range(posts):
                u = i / posts
                x = a + (b - a) * u
                y = side * (w + (v - w) * u)
                model.pole((x, y, 0.56), (x, y, 0.79), 0.017, 0x472216)
    for side in [-1, 1]:
        for i in range(5):
            x = i * 0.42 - 0.88
            model.pole((x, 0.59 * side, 0.42), (x, 0.87 * side, 0.42), 0.056, 0x222734)
            model.pole((x, 0.82 * side, 0.42), (x, 0.85 * side, 0.42), 0.067, 0xC68C30)
        for mast, top in [(-0.28, 2.97), (0.98, 2.53)]:
            for dx in (-0.34, 0.19):
                model.pole((mast + dx, side * 0.57, 0.65), (mast, 0, top), 0.012, 0x291612)
            for n in range(8):
                u = n * 0.093
                model.pole(
                    (mast - 0.34 * (1 - u), side * 0.57 * (1 - u), 0.65 + (top - 0.65) * u),
                    (mast + 0.19 * (1 - u), side * 0.57 * (1 - u), 0.65 + (top - 0.65) * u),
                    0.009,
                    0x814722,
                )
    for x in [-0.77, 0.42]:
        model.box((x, 0, 0.594), (0.46, 0.44, 0.065), 0x1D1512)
        for j in range(5):
            model.box((x - 0.17 + j * 0.085, 0, 0.64), (0.033, 0.42, 0.024), 0x955126)
    model.box((-1.91, 0, 0.74), (0.045, 1.04, 0.46), 0x4C2415)
    for j in range(5):
        model.box((-1.94, j * 0.194 - 0.388, 0.8), (0.04, 0.14, 0.17), 0x54FF8B1D)


def cladding(model, winter):
    """Оформляет боковые окна, карнизы, дымоход и конёк крыши."""
    for side in [-1, 1]:
        for i in range(10):
            model.box((side * 1.303, 0, 0.066 + i * 0.135), (0.025, 1.8, 0.018), 0x341608)
        for i in [-1, 1]:
            x = side * 1.33
            y = 0.43 * i
            model.box((x, y, 0.83), (0.065, 0.55, 0.62), 0x281B17)
            model.box((x + 0.04 * side, y, 0.83), (0.03, 0.44, 0.51), 0x86FF970B if winter else 0x467484)
            model.box((x + 0.06 * side, y, 0.83), (0.03, 0.045, 0.54), 0xEBCC93)
            model.box((x + 0.06 * side, y, 0.83), (0.03, 0.45, 0.035), 0xEBCC93)
            model.box((x + 0.075 * side, y, 0.50), (0.18, 0.61, 0.065), 0xCA893D)
        model.pole((side * 1.53, -1.09, 1.23), (side * 1.53, 1.09, 1.23), 0.075, 0x633C20)
        for j in range(8):
            y = -0.97 + j * 0.28
            model.pole((0, y, 2.196), (side * 1.54, y, 1.252), 0.014, 0xADCDE7 if winter else 0x52616A)
    model.pole((0, -1.14, 2.21), (0, 1.14, 2.21), 0.082, 0xF3FCFF if winter else 0x495965)
    model.box((0.65, 0.34, 2.53), (0.28, 0.28, 0.03), 0x1A1210)
    for j in range(4):
        model.box((0.65, 0.34, 1.98 + j * 0.115), (0.324, 0.342, 0.012), 0xCDA67B)
