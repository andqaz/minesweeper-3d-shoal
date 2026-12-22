"""Казахские качели алтыбақан для Steppe.bin. Треноги стоят на земле,
канаты и дети собраны в локальной системе координат оси перекладины.
"""

from math import cos, sin, tau

from caravan import oval
from geometry import Model, Motion
from steppe_costumes import dress_child

CENTER = (-11.22, 1.65)
ANGLE = 1.08
HEIGHT = 3.0
FOOT = -2.6
WOOD = 0x894424
CORD = 0xC78A43
GOLD = 0xF4BB46
HAIR = 0x281923


def _beam(m, a, b, radius, color):
    """Формирует круглую жердь с торцами и продольными светлыми волокнами."""
    from math import hypot

    dx, dy, dz = (v - u for u, v in zip(a, b))
    length = hypot(dx, dy, dz)
    dyz = hypot(dy, dz)
    uy, uz = (-dz / dyz, dy / dyz) if dyz else (1, 0)
    rings = []
    for end in (a, b):
        ring = []
        for i in range(10):
            c = radius * cos(tau * i / 10)
            s = radius * sin(tau * i / 10) / length
            ring.append(
                (
                    end[0] + s * (dy * uz - dz * uy),
                    end[1] + c * uy - s * dx * uz,
                    end[2] + c * uz + s * dx * uy,
                )
            )
        rings.append(ring)
    lo, hi = rings
    for i in range(10):
        m.quad(
            lo[i - 1],
            lo[i],
            hi[i],
            hi[i - 1],
            color if i % 4 or color != WOOD else 0xAE6633,
        )
        m.tri(a, lo[i], lo[i - 1], CORD)
        m.tri(b, hi[i - 1], hi[i], CORD)


def _frame():
    """Две связанные треноги с обмотками из цветной тесьмы."""
    m = Model(*CENTER, yaw=ANGLE)
    _beam(m, (0, -1.92, HEIGHT), (0, 1.92, HEIGHT), 0.084, WOOD)
    for s in (-1, 1):
        joint = 1.49 * s
        for i, (x, y) in enumerate(((-1.32, 1.23), (1.32, 1.23), (0, 2.56))):
            foot = (x, s * y, 0.005)

            # Жерди продолжаются над узлом, образуя развилку под поперечину.
            def point(t, x=x, y=y, s=s, joint=joint):
                return (x * (1 - t), s * y + (joint - s * y) * t, HEIGHT * t)

            _beam(m, foot, point(1.19), 0.068, WOOD)
            silk = (0x017C89, 0xB52D32, 0x1766AA)[i]
            for j in range(8):
                t = 0.038 + j * 0.105
                _beam(m, point(t), point(t + 0.104), 0.071, silk)
                for k, c in ((0, GOLD), (0.013, 0xFFF0BD), (0.085, GOLD)):
                    _beam(m, point(t + k), point(t + k + 0.009), 0.074, c)
                for side in (-1, 1):
                    diamond = []
                    for dx, dz in (
                        (0, 0.024),
                        (0.052, 0.05),
                        (0, 0.078),
                        (-0.052, 0.05),
                    ):
                        a, b, h = point(t + dz)
                        diamond.append((a + dx, b + side * 0.073, h))
                    m.quad(*diamond, GOLD)
        for i in range(7):
            m.cone(
                (0, joint, HEIGHT - 0.145 + i * 0.039),
                0.145,
                0.143,
                0.037,
                CORD if i % 2 else 0x935224,
                14,
            )
        for y in (0.225, 1.22, 1.76):
            for i in range(-2, 3):
                a = s * y + i * 0.032
                _beam(
                    m,
                    (0, a, HEIGHT),
                    (0, a + 0.032, HEIGHT),
                    0.108,
                    GOLD if i % 2 else 0x9F2822,
                )
    return m


def _part(index):
    # Порядок частей совпадает с SteppeSwing. У всех общий шарнир на перекладине.
    return Model(*CENTER, HEIGHT, Motion.SWING + index, ANGLE)


def _child(s, base):
    """Парные конечности вдоль локальной Z. Сгибы рассчитываются в SteppeSwing."""
    parts = [_part(base + i) for i in range(5)]
    dress_child(s, parts)
    return parts


def altybakan():
    """Доска поперёк бревна с четырьмя ветвями подвеса и парой стоящих детей."""
    m = _part(0)
    for i in (-1, 0, 1):
        m.box(
            (0, i * 0.159, FOOT - 0.033),
            (2.08, 0.157, 0.066),
            0xAB5E2D if i else 0xCB8144,
        )
    for s in (-1, 1):
        m.box((s * 0.76, 0, FOOT - 0.086), (0.11, 0.51, 0.044), WOOD)
        for side in (-1, 1):
            y = 0.20 * side
            _beam(m, (0, y, 0), (s * 0.76, y, FOOT - 0.08), 0.019, 0xE4B665)
            m.cone((s * 0.738, y, FOOT), 0.041, 0.032, 0.065, CORD)
            oval(
                m,
                (s * 0.77, side * 0.092, FOOT + 0.052),
                (0.12, 0.066, 0.058),
                0x382020,
            )
            m.box((s * 0.77, side * 0.092, FOOT + 0.009), (0.218, 0.12, 0.018), HAIR)
    return [_frame(), m, *_child(-1, 1), *_child(1, 6)]
