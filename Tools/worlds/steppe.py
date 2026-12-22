"""Создание локальной панорамы казахстанской степи для Unreal и Three.js.
Собирает аул, стадо и стаи птиц вокруг границ поля в Steppe.bin.
"""

from math import cos, sin
from random import Random

from altybakan import ANGLE, CENTER, altybakan
from geometry import Model, Motion, save
from mines import miniatures
from steppe_herd import ram
from steppe_horses import horse
from steppe_yurt import yurt

YURTS = [
    (-7.84, 2.35, 1.26, 0xA12D21),
    (-6.42, 5.78, 1.02, 0x116579),
    (7.38, 4.08, 1.19, 0x863126),
    (8.37, -3.17, 1.12, 0x197380),
]


def _inside_camp(x, y):
    """Оставляет место для войлока и ковра, направленного к центру поля."""
    dx, dy = x - CENTER[0], y - CENTER[1]
    if (
        abs(dx * cos(ANGLE) + dy * sin(ANGLE)) < 2.27
        and abs(dy * cos(ANGLE) - dx * sin(ANGLE)) < 1.23
    ):
        return True
    for cx, cy, r, _ in YURTS:
        dx, dy = x - cx, y - cy
        if dx * dx + dy * dy < (r + 0.12) ** 2:
            return True
        length = (cx * cx + cy * cy) ** 0.5
        along = -(dx * cx + dy * cy) / length
        across = abs(dx * cy - dy * cx) / length
        if 0 < along < r + 1.18 and across < 0.62:
            return True
    return False


def falcon(phase):
    """Создаёт корпус и два крыла с общей фазой полёта и раздельными взмахами."""
    body = Model(0, 0, motion=Motion.BIRD, yaw=phase)
    body.pole((0, -0.118, 0), (0, 0.106, 0.014), 0.033, 0x462712)
    body.tri((-0.064, -0.2, 0.017), (0.064, -0.2, 0.017), (0, -0.054, 0), 0x311D14)
    body.tri((-0.022, 0.105, 0.02), (0.022, 0.105, 0.02), (0, 0.159, 0.012), 0xE3AD54)
    wings = []
    for sign, motion in ((-1, Motion.LEFT_WING), (1, Motion.RIGHT_WING)):
        wing = Model(0, 0, motion=motion, yaw=phase)
        shoulder = (0, 0.068, 0)
        elbow = (sign * 0.164, 0.083, 0.052)
        wrist = (sign * 0.187, -0.035, 0.04)
        wing.quad(shoulder, elbow, wrist, (0, -0.08, 0), 0x573622)
        for i in range(5):
            u = i / 5
            wing.tri(
                elbow,
                (sign * (0.379 - 0.143 * u), -0.024 - 0.11 * u, -0.04),
                wrist,
                0x281913 if i % 2 else 0x382218,
            )
        wings.append(wing)
    return [body, *wings]


def prairie(rng):
    """Распределяет островки ковыля, маки и каменистые выходы за сеткой."""
    grass = [Model(0, 0) for _ in range(4)]
    for i in range(54800):
        x, y = rng.uniform(-21, 21), rng.uniform(-14, 14)
        # Край дальнего плана растворяется в рисунке материала без видимой полосы.
        border = min((21 - abs(x)) / 6, (14 - abs(y)) / 5)
        if rng.random() > border or _inside_camp(x, y):
            continue
        m = grass[i % len(grass)]
        # На коротких полях часть обычного газона оказывается под сеткой.
        # Ограничиваем высоту в этой зоне, чтобы трава не проходила сквозь камни.
        low = max(abs(x), abs(y)) < 4.82
        z = rng.uniform(0.09, 0.162 if low else 0.265)
        lean = 0.085 + 0.048 * sin(0.92 * x + 1.3 * y)
        for j in range(5):
            a = j * 2.4 + i * 0.713
            d = rng.uniform(0.015, 0.041)
            m.tri(
                (x - d * cos(a), y - d * sin(a), 0),
                (x + d * cos(a), y + d * sin(a), 0),
                (x + lean + 2.3 * d * cos(a), y + 2.2 * d * sin(a), z),
                rng.choice([0x81846D, 0x949979, 0xB1AF8D, 0xC8BE94, 0x69775E]),
            )
        if not low and i % 152 == 0:
            m.cone((x + 0.12, y, z * 0.65), 0.019, 0.061, 0.048, 0xE8421C, 5)
    for i in range(190):
        x, y = rng.uniform(-12, 12), rng.uniform(-10, 10)
        if max(abs(x), abs(y)) > 4.85 and not _inside_camp(x, y):
            m = grass[i % len(grass)]
            d = rng.uniform(0.05, 0.28)
            m.cone((x, y, 0), d, d * 0.56, d * 0.59, 0x928069, 6, 0.81)
    return grass


def steppe():
    """Размещает модели на отдельной от игровых клеток полосе пастбищ."""
    rng = Random(709)
    models = prairie(Random(870))
    for x, y, r, c in YURTS:
        models.append(yurt(x, y, r, c))
    for x, y, a, c in [
        (-8.79, -1.08, 0.42, 0xA54A22),
        (-6.62, -2.63, -0.81, 0xEBD8AD),
        (6.88, 1.22, -0.57, 0x662919),
        (9.54, 0.26, 2.15, 0xAA5221),
    ]:
        models.extend(horse(x, y, a, c))
    for i, (x, y) in enumerate(
        [
            (-6.07, 0.43),
            (-9.56, -3.59),
            (-3.12, 5.98),
            (-1.83, 6.32),
            (5.93, -2.08),
            (6.42, -3.84),
            (3.12, -5.89),
            (-4.85, -5.47),
        ]
    ):
        models.extend(ram(x, y, rng.uniform(-1.14, 1.14), i % 2 == 0))
    models.extend(altybakan())
    for phase in (-0.98, -0.84, -0.67, 2.26, 2.45, 2.61):
        models.extend(falcon(phase))
    return models + miniatures("Farm")


if __name__ == "__main__":
    save("Steppe", steppe())
