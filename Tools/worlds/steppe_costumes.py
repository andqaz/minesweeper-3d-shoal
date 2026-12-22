"""Праздничные костюмы детей для алтыбақана в казахстанской степи.
Геометрия привязана к пяти сегментам каждого ребёнка в SteppeSwing.
"""

from math import cos, sin, tau

from caravan import oval
from geometry import Model

GOLD = 0xFFC652
IVORY = 0xFFF1D4
SKIN = 0xEBA471
HAIR = 0x271820
RUBY = 0xAF1237
BLUE = 0x104F94
TURQUOISE = 0x17BAB6


def _braid(m, point, side):
    """Чередование прядей и подвески шолпы на концах кос."""
    for i in range(14):
        t = i / 13
        r = 0.035 - 0.014 * t
        oval(
            m,
            point(
                -0.071 - 0.116 * sin(t * 1.7),
                0.65 - 0.515 * t,
                side * (0.124 + 0.014 * (-1) ** i),
            ),
            (r, r, 0.039),
            HAIR if i % 2 else 0x40222A,
            sides=7,
        )
    for z, r, c in ((0.13, 0.028, GOLD), (0.096, 0.017, RUBY), (0.062, 0.026, IVORY)):
        oval(m, point(-0.185, z, side * 0.12), (r, 0.016, r), c, sides=8)


def _face(m, s):
    def p(x, z, y=0):
        return -s * x, y, z

    m.cone(p(0.014, 0.43), 0.066, 0.07, 0.12, SKIN)
    oval(m, p(0.029, 0.625), (0.148, 0.144, 0.164), SKIN, sides=20)
    oval(m, p(-0.017, 0.665), (0.147, 0.154, 0.157), HAIR, sides=18)
    oval(m, p(0.176, 0.597), (0.02, 0.019, 0.018), SKIN, sides=9)
    for side in (-1, 1):
        oval(m, p(0.012, 0.601, side * 0.14), (0.029, 0.021, 0.037), SKIN)
        oval(m, p(0.153, 0.624, side * 0.061), (0.017, 0.024, 0.021), 0x38202A)
        oval(m, p(0.169, 0.632, side * 0.057), (0.005, 0.006, 0.006), IVORY, sides=6)
        m.pole(p(0.161, 0.661, side * 0.04), p(0.139, 0.662, side * 0.09), 0.008, HAIR)
        m.pole(p(0.16, 0.552), p(0.159, 0.561, side * 0.035), 0.008, 0x993D34)
        if s > 0:
            _braid(m, p, side)
            oval(m, p(0.02, 0.562, side * 0.154), (0.014, 0.014, 0.023), GOLD, sides=8)
        else:
            oval(m, p(0.049, 0.686, side * 0.126), (0.054, 0.021, 0.052), HAIR)
    if s > 0:
        _taqiya(m)
    else:
        _borik(m)


def _taqiya(m):
    m.cone((0, 0, 0.695), 0.166, 0.157, 0.13, RUBY, 24)
    m.cone((0, 0, 0.825), 0.157, 0.04, 0.036, 0xD82045, 24)
    for z, r in ((0.695, 0.168), (0.796, 0.162)):
        m.cone((0, 0, z), r, r, 0.017, GOLD, 24)
    for i in range(12):
        a = i * tau / 12
        oval(
            m,
            (0.163 * cos(a), 0.163 * sin(a), 0.754),
            (0.017, 0.017, 0.028),
            GOLD if i % 2 else IVORY,
            sides=6,
        )
    # Короткий веер над девичьей тақия.
    for i in range(-2, 3):
        oval(
            m,
            (0.048, i * 0.032, 0.942 - abs(i) * 0.017),
            (0.034, 0.023, 0.125 - abs(i) * 0.013),
            IVORY if i % 2 else 0xFFFDF7,
            0.42 + i * 0.19,
            10,
        )
    oval(m, (0, 0, 0.86), (0.046, 0.045, 0.042), GOLD)


def _borik(m):
    m.cone((0, 0, 0.73), 0.173, 0.055, 0.158, BLUE, 20)
    for i in range(6):
        a = i * tau / 6
        m.pole(
            (0.16 * cos(a), 0.16 * sin(a), 0.758),
            (0.056 * cos(a), 0.056 * sin(a), 0.888),
            0.012,
            GOLD,
        )
    m.cone((0, 0, 0.69), 0.18, 0.187, 0.079, 0x532F28, 24)
    for i in range(24):
        a = i * tau / 24
        oval(
            m,
            (0.17 * cos(a), 0.17 * sin(a), 0.732),
            (0.024, 0.024, 0.049),
            0x623828 if i % 3 else 0x492622,
            sides=7,
        )
    m.cone((0, 0, 0.775), 0.152, 0.144, 0.012, TURQUOISE, 20)
    oval(m, (0, 0, 0.89), (0.047, 0.047, 0.026), GOLD)


def _skirt(m):
    """Три ряда сборок следуют за бёдрами при приседании."""
    for tier in range(3):
        z = 0.32 - 0.136 * tier
        r = 0.164 + 0.032 * tier
        for i in range(64):
            edge = []
            for j in (i, i + 1):
                a = tau * j / 64
                wave = cos(16 * a)
                for dr, h in (
                    (0, 0),
                    (0.068 + 0.016 * wave, -0.148 + 0.009 * wave),
                    (0.072 + 0.016 * wave, -0.162 + 0.009 * wave),
                ):
                    edge.append(((r + dr) * cos(a), (r + dr) * sin(a), z + h))
            m.quad(
                edge[1], edge[4], edge[3], edge[0], IVORY if tier % 2 == 0 else 0xFFD8C3
            )
            m.quad(edge[2], edge[5], edge[4], edge[1], 0xDE3652)


def _coat(m, s, coat):
    # Расклешённые полы и приталенный верх.
    m.cone((0, 0, -0.08), 0.206, 0.134, 0.231, coat, 18, 1.09)
    m.cone((0, 0, -0.08), 0.21, 0.204, 0.021, GOLD, 18, 1.09)
    m.cone((0, 0, 0.15), 0.135, 0.14, 0.25, coat, 18, 1.17)
    oval(m, (0, 0, 0.393), (0.14, 0.176, 0.077), coat, sides=16)
    m.cone((0, 0, 0.432), 0.097, 0.084, 0.041, IVORY if s > 0 else TURQUOISE, 16)
    for side in (-1, 1):
        m.pole(
            (-s * 0.137, 0.012 * side, 0.193),
            (-s * 0.122, 0.085 * side, 0.421),
            0.015,
            GOLD,
        )
        # Парные завитки вышивки на спине.
        last = (s * 0.142, 0, 0.214)
        for i in range(17):
            a = i * 0.32
            r = 0.069 - 0.0029 * i
            y = side * (0.056 - r * cos(a))
            pos = (s * 0.142 * (1 - (y / 0.163) ** 2) ** 0.5, y, 0.301 + r * sin(a))
            m.pole(last, pos, 0.011, GOLD)
            last = pos
    m.cone((0, 0, 0.117), 0.151, 0.145, 0.057, GOLD if s > 0 else 0x572C1B, 20, 1.13)
    oval(m, (-s * 0.153, 0, 0.147), (0.023, 0.048, 0.035), GOLD)
    oval(m, (-s * 0.172, 0, 0.147), (0.012, 0.025, 0.021), TURQUOISE)
    for z in (0.241, 0.302, 0.365):
        oval(m, (-s * 0.142, 0, z), (0.017, 0.016, 0.016), IVORY, sides=7)


def dress_child(s: int, parts: list[Model]) -> None:
    """Добавляет голову, одежду и конечности к пяти сегментам мальчика (-1) или девочки (+1)."""
    torso, shin, thigh, sleeve, cuff = parts
    coat = RUBY if s > 0 else BLUE
    cloth = IVORY if s > 0 else BLUE
    pants = 0x7D2438 if s > 0 else 0x182748
    _face(torso, s)
    _coat(torso, s, coat)
    if s > 0:
        _skirt(thigh)
    else:
        thigh.cone((0, 0, 0.104), 0.232, 0.179, 0.228, BLUE, 18)
        thigh.cone((0, 0, 0.104), 0.234, 0.229, 0.021, TURQUOISE, 18)
        thigh.cone((0, 0, 0.127), 0.23, 0.225, 0.014, GOLD, 18)
    for side in (-1, 1):
        y = side * 0.092
        shin.cone((0, y, 0), 0.055, 0.068, 0.325, pants, 12)
        shin.cone((0, y, 0), 0.067, 0.077, 0.208, 0x572622, 12)
        shin.cone((0, y, 0.183), 0.079, 0.081, 0.021, GOLD, 12)
        oval(thigh, (0, y, 0), (0.073, 0.073, 0.077), pants)
        thigh.cone((0, y, 0), 0.073, 0.087, 0.325, pants, 12)
        y = side * 0.2
        oval(sleeve, (0, y, 0), (0.082, 0.078, 0.088), cloth)
        sleeve.cone((0, y, 0), 0.076, 0.063, 0.255, cloth, 12)
        oval(cuff, (0, y, 0), (0.066, 0.065, 0.067), cloth)
        cuff.cone((0, y, 0), 0.062, 0.084 if s > 0 else 0.065, 0.18, cloth, 12)
        cuff.cone((0, y, 0.173), 0.084 if s > 0 else 0.066, 0.053, 0.052, coat, 12)
        cuff.cone((0, y, 0.192), 0.077 if s > 0 else 0.064, 0.061, 0.02, GOLD, 12)
        oval(cuff, (0, y, 0.255), (0.054, 0.052, 0.06), SKIN)
        oval(
            cuff, (0.032, y - side * 0.036, 0.248), (0.023, 0.024, 0.037), SKIN, sides=8
        )
