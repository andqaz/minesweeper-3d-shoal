"""Степное стадо для генератора Steppe.bin. Головы вращаются вокруг плеча
отдельно от туловища и копыт, закреплённых на земле.
"""

from math import cos, sin, tau

from caravan import oval
from geometry import Model, Motion

DARK = 0x321E1C


def ram(x, y, angle, horned):
    """Моделирует курчавую шерсть и спиральные рога барана."""
    body = Model(x, y, yaw=angle)
    oval(body, (0, 0, 0.49), (0.47, 0.273, 0.297), 0xE6D2AF, sides=8)
    for end in (-1, 1):
        for side in (-1, 1):
            body.pole(
                (0.26 * end, 0.13 * side, 0.44),
                (0.3 * end, 0.144 * side, 0.023),
                0.061,
                DARK,
            )
    for i in range(28):
        a = i * 2.4
        oval(
            body,
            (0.33 * cos(a), 0.185 * sin(a), 0.51 + 0.115 * cos(i * 6.7)),
            (0.142, 0.114, 0.132),
            0xFFF0CF if i % 2 else 0xF3E1BE,
            sides=6,
        )
    # Светлая полоса шерсти на спине и более тёмные кончики на курдюке.
    for i in range(13):
        oval(
            body,
            (-0.299 + 0.049 * i, 0.071 * cos(3.6 * i), 0.699 - 0.047 * cos(0.525 * i)),
            (0.108, 0.114, 0.093),
            0xFFEDD1 if i % 3 else 0xF7DFBC,
            sides=7,
        )
    oval(body, (-0.432, 0, 0.455), (0.118, 0.164, 0.169), 0xCEAE83, -0.32)
    for end in (-1, 1):
        for side in (-1, 1):
            oval(
                body,
                (end * 0.264, side * 0.13, 0.338),
                (0.084, 0.076, 0.137),
                0xCEB591,
                sides=7,
            )
            body.cone(
                (end * 0.30 + 0.013, side * 0.144, 0.008),
                0.064,
                0.049,
                0.086,
                0x1B1412,
                8,
                0.79,
            )
    head = Model(x, y, 0.52, Motion.NOD, angle)
    oval(head, (0.43, 0, -0.125), (0.255, 0.158, 0.17), 0x613B25, -0.67, sides=8)
    oval(head, (0.586, 0, -0.309), (0.115, 0.116, 0.099), DARK, sides=6)
    for side in (-1, 1):
        head.pole((0.42, 0.12 * side, -0.091), (0.35, 0.30 * side, -0.16), 0.054, DARK)
        oval(
            head,
            (0.528, 0.135 * side, -0.158),
            (0.031, 0.022, 0.024),
            0x140C0C,
            sides=5,
        )
        oval(
            head, (0.621, 0.068 * side, -0.32), (0.045, 0.023, 0.037), 0x130E0D, sides=7
        )
        oval(
            head,
            (0.346, 0.271 * side, -0.144),
            (0.091, 0.074, 0.041),
            0x865039,
            -0.25,
            sides=7,
        )
        if horned:
            _horn(head, side)
    oval(head, (0.501, 0, -0.014), (0.078, 0.086, 0.055), 0xFDE9BF, -0.86, sides=7)
    return body, head


def _horn(head, side):
    """Рельефные роговые кольца сужаются вдоль объёмной спирали."""
    prev = []
    for i in range(33):
        t = i / 32
        a = 0.83 + 6.13 * t
        r = 0.211 - 0.136 * t
        size = (0.076 - 0.065 * t) * (1 if i % 2 else 0.89)
        ring = []
        for j in range(9):
            b = j * tau / 9
            radial = r + size * cos(b)
            ring.append(
                (
                    0.395 + radial * cos(a),
                    side * (0.14 + 0.149 * t + size * sin(b)),
                    -0.064 + radial * sin(a),
                )
            )
        if prev:
            for j in range(9):
                corners = (prev[j - 1], prev[j], ring[j], ring[j - 1])
                head.quad(
                    *(corners if side > 0 else reversed(corners)),
                    0xD5A461 if i % 2 else 0xB67D3C,
                )
        prev = ring
