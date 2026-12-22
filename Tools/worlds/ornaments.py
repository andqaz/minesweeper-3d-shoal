"""Объёмные детали кораблей, домов и египетских ворот для общей геометрии.
Фонарь помечает светящееся стекло для ореола в WebGL и эмиссии в Unreal.
"""

from math import cos, pi, sin, tau


def lantern(model, x, y, z):
    """Крепит шестигранный светильник к основанию с заданными координатами."""
    model.cone((x, y, z), 0.099, 0.087, 0.045, 0x533525, 8)
    model.cone((x, y, z + 0.045), 0.074, 0.084, 0.16, 0xEFFF9D2D, 6)
    for i in range(4):
        a = i * pi / 2
        dx, dy = 0.081 * cos(a), 0.081 * sin(a)
        model.pole(
            (x + dx, y + dy, z + 0.03), (x + dx, y + dy, z + 0.21), 0.012, 0x39241D
        )
    model.cone((x, y, z + 0.205), 0.122, 0.038, 0.082, 0x995626, 8)
    model.cone((x, y, z + 0.287), 0.034, 0.013, 0.04, 0xEAB85A, 8)


def stern(model):
    """Добавляет кормовую галерею с переплётами, фонарями и штурвалом."""
    for side in (-1, 1):
        lantern(model, -1.82, side * 0.47, 1.02)
        for z in (0.65, 0.915):
            model.box((-1.918, 0, z), (0.056, 1.12, 0.045), 0xF1AE43)
    for i in range(-2, 3):
        y = i * 0.19
        model.box((-1.916, y, 0.78), (0.025, 0.155, 0.188), 0x72FF9328)
        model.box((-1.935, y, 0.78), (0.025, 0.015, 0.19), 0x612C13)
    model.pole((-1.16, 0, 1.01), (-1.16, 0, 1.26), 0.04, 0x51301F)

    def wheel(angle, r):
        return (-1.12, r * cos(angle), 1.23 + r * sin(angle))

    for i in range(12):
        a = i * tau / 12
        model.pole(wheel(a, 0.157), wheel(a + tau / 12, 0.157), 0.022, 0xEEBA56)
        if i % 2 == 0:
            model.pole(wheel(a, 0), wheel(a, 0.215), 0.018, 0x9F5520)


def facade(model, winter):
    """Оформляет фронтоны, пороги, ставни и сезонные украшения домов."""
    for sign in (-1, 1):
        y = sign * 1.095
        model.box((0, y, 0.065), (1.08, 0.37, 0.13), 0xD5E7EF if winter else 0xAF8261)
        model.box((0.49, y, 1.015), (0.2, 0.25, 0.06), 0x512F1C)
        lantern(model, 0.49, y, 1.045)
        for side in (-1, 1):
            for dx in (-0.31, 0.31):
                x = 0.85 * side + dx
                model.box(
                    (x, sign * 0.99, 0.82),
                    (0.117, 0.044, 0.53),
                    0x20624E if winter else 0x2D5259,
                )
                for j in range(4):
                    model.box(
                        (x, sign * 1.019, 0.64 + j * 0.119),
                        (0.109, 0.018, 0.02),
                        0x629987,
                    )
        for i in range(16):
            a = i * tau / 16

            def ring(t, sign=sign):
                return (0.23 * cos(t), sign * 0.983, 1.54 + 0.23 * sin(t))

            model.pole(
                ring(a), ring(a + tau / 16), 0.044, 0x146037 if winter else 0xF6BB6D
            )
            if winter and i % 2 == 0:
                model.box(ring(a), (0.064, 0.096, 0.064), 0x5DFF4411)
        if not winter:
            for i in (-1, 0, 1):
                model.box(
                    (0, sign * 0.966, 1.54 + i * 0.086), (0.32, 0.047, 0.031), 0xF5CD80
                )


def portal(model, radius):
    """Собирает углублённый вход пирамиды с рельефным солнечным диском и парой огней."""
    y = -radius - 0.17
    model.box((0, y, 0.49), (1.14, 0.84, 0.98), 0xA56838)
    model.box((0, y - 0.43, 0.41), (0.58, 0.04, 0.82), 0x251722)
    for sign in (-1, 1):
        x = sign * 0.465
        model.box((x, y - 0.45, 0.46), (0.24, 0.22, 0.92), 0xE7B66A)
        for z in (0.14, 0.76, 0.83):
            model.box((x, y - 0.45, z), (0.26, 0.245, 0.04), 0x155C72)
        lantern(model, sign * 0.72, y - 0.43, 0)
    model.box((0, y, 0.99), (1.35, 1.18, 0.14), 0xEDB968)
    model.box((0, y - 0.601, 0.99), (1.22, 0.032, 0.066), 0x164E6C)
    model.pole((0, y - 0.62, 0.99), (0, y - 0.67, 0.99), 0.126, 0xF6AA23)
