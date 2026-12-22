"""Объёмные фигуры одногорбых верблюдов с седельными попонами и проводников в лагере."""

from math import atan2, cos, pi, sin

from geometry import Model, Motion


def oval(model, center, radii, color, tilt=0, sides=10):
    """Строит эллипсоид по параллелям, с наклоном вдоль продольной оси."""
    x, y, z = center
    a, b, c = radii

    def point(i, j):
        u = i * 2 * pi / sides
        v = (j / 6 - 0.5) * pi
        dx = a * cos(u) * cos(v)
        dz = c * sin(v)
        return (
            x + dx * cos(tilt) - dz * sin(tilt),
            y + b * sin(u) * cos(v),
            z + dx * sin(tilt) + dz * cos(tilt),
        )

    for j in range(6):
        for i in range(sides):
            model.quad(point(i, j), point(i + 1, j), point(i + 1, j + 1), point(i, j + 1), color)


def camel(x, y, saddle):
    """Создаёт фигуру с характерным изгибом шеи, копытами, сбруей и поклажей."""
    m = Model(x, y, 0, Motion.CARAVAN, atan2(-y, -x))
    coat = 0xC8762C
    dark = 0x7B3B18
    oval(m, (0, 0, 1.01), (0.68, 0.268, 0.36), coat)
    oval(m, (-0.11, 0, 1.27), (0.354, 0.234, 0.31), coat)
    for side in (-1, 1):
        for leg in (-1, 1):
            hip = (leg * 0.45, side * 0.15, 0.98)
            knee = (leg * 0.42 + side * 0.095, side * 0.173, 0.54)
            hoof = (leg * 0.51 + side * 0.19, side * 0.19, 0.089)
            oval(m, hip, (0.181, 0.118, 0.273), coat)
            m.pole(hip, knee, 0.111, coat)
            oval(m, knee, (0.079, 0.067, 0.082), dark, sides=7)
            m.pole(knee, hoof, 0.063, coat)
            oval(m, hoof, (0.134, 0.077, 0.074), dark, sides=7)
    oval(m, (0.626, 0, 1.016), (0.33, 0.159, 0.172), coat, 0.17)
    oval(m, (0.871, 0, 1.33), (0.452, 0.127, 0.134), coat, 1.21)
    oval(m, (1.078, 0, 1.726), (0.222, 0.136, 0.15), coat)
    oval(m, (1.246, 0, 1.67), (0.15, 0.113, 0.096), 0xEFAD58, -0.27)
    for side in (-1, 1):
        oval(m, (0.98, 0.089 * side, 1.89), (0.057, 0.032, 0.098), dark, 0.52, 7)
        oval(m, (1.11, 0.127 * side, 1.761), (0.036, 0.021, 0.031), 0x140B06, sides=7)
        m.pole((1.22, 0.112 * side, 1.723), (0.99, 0.145 * side, 1.62), 0.022, 0x7E1208)
        m.pole((1.05, 0.134 * side, 1.596), (0.17, 0.288 * side, 1.246), 0.012, 0x431C0F)
        m.box((-0.105, side * 0.267, 1.045), (0.65, 0.077, 0.536), saddle)
        for height in (0.82, 0.917, 1.225):
            m.box((-0.105, side * 0.309, height), (0.651, 0.018, 0.033), 0xFFCF66)
        for i in range(4):
            m.box((i * 0.144 - 0.31, side * 0.322, 1.067), (0.075, 0.017, 0.081), 0xF8E7BE)
    oval(m, (-0.115, 0, 1.489), (0.321, 0.294, 0.117), saddle)
    for i in (-1, 1):
        m.box((i * 0.253 - 0.111, 0, 1.58), (0.049, 0.55, 0.089), 0xB4782B)
    m.pole((-0.642, 0, 1.13), (-0.768, 0.03, 0.65), 0.041, dark)
    oval(m, (-0.766, 0.026, 0.617), (0.048, 0.055, 0.103), 0x4F2008)
    return m


def guide(x, y, cloth):
    """Моделирует фигуру в длинной одежде, головной платок, пояс и посох."""
    m = Model(x, y, 0, Motion.STILL, atan2(-y, -x))
    for s in (-1, 1):
        m.box((0.037, s * 0.092, 0.055), (0.21, 0.104, 0.105), 0x431F0A)
    m.cone((0, 0, 0.092), 0.22, 0.139, 0.559, cloth, 12)
    m.cone((0, 0, 0.13), 0.219, 0.215, 0.029, 0xE8BD65, 12)
    m.cone((0, 0, 0.643), 0.139, 0.178, 0.335, cloth, 12, 1.18)
    m.cone((0, 0, 0.64), 0.153, 0.151, 0.077, 0xAD3F12, 12)
    oval(m, (0.011, 0, 1.133), (0.128, 0.128, 0.162), 0x8B4C2E)
    m.cone((-0.068, 0, 0.94), 0.187, 0.139, 0.291, 0xFFF0CB)
    oval(m, (-0.009, 0, 1.24), (0.183, 0.169, 0.105), 0xFFECCE)
    m.cone((0, 0, 1.208), 0.17, 0.17, 0.042, 0x15132A, 14)
    m.pole((0.242, -0.266, 0.012), (0.307, -0.266, 1.266), 0.021, 0x543317)
    for s in (-1, 1):
        hand = (0.26 if s < 0 else 0.08, s * 0.25, 0.78 if s < 0 else 0.532)
        m.pole((0, 0.16 * s, 0.93), hand, 0.098, cloth)
        oval(m, hand, (0.065, 0.061, 0.065), 0x8B4C2E, sides=7)
    return m
