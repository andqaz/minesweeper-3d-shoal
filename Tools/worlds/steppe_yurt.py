"""Юрта для генератора Steppe.bin. Формирует войлочный купол с открытым
шаныраком, наружную обвязку и свободный проход у двустворчатой двери.
"""

from math import atan2, cos, sin, tau

from geometry import Model


def yurt(x, y, r, accent):
    """Строит юрту с поясами баскур, шаныраком, расписной дверью и ковром."""
    m = Model(x, y, yaw=atan2(-y, -x) + tau / 4)
    felt = 0xFFF1D2
    wood = 0x803A21

    # Кольца без крышек оставляют настоящий проём под шаныраком.
    def at(a, d, z):
        return d * r * cos(a), d * r * sin(a), z

    def band(d1, z1, d2, z2, tint):
        for i in range(48):
            a, b = tau * i / 48, tau * (i + 1) / 48
            m.quad(at(a, d1, z1), at(b, d1, z1), at(b, d2, z2), at(a, d2, z2), tint)

    def roof(d):
        t = (d - 0.29) / 0.735
        return 1.49 - 0.385 * t - 0.215 * t**4

    band(1, 0, 1, 0.89, felt)
    for i in range(12):
        u = 0.29 + 0.735 * i / 12
        v = 0.29 + 0.735 * (i + 1) / 12
        band(v, roof(v), u, roof(u), felt if i < 10 else 0xEFE2C6)
    for height, width in [(0.04, 0.087), (0.61, 0.054), (0.79, 0.10)]:
        band(1.005, height, 1.005, height + width, accent)
    for d in (0.42, 0.758, 0.985):
        band(
            d + 0.011,
            roof(d + 0.011) + 0.008,
            d - 0.011,
            roof(d - 0.011) + 0.008,
            accent,
        )
    for i in range(32):
        a, b = tau * i / 32, tau * (i + 1) / 32
        mid = (a + b) / 2
        for d in (0.466, 0.717):
            for t in (a, b):
                m.pole(
                    at(t, 0.59, roof(0.59) + 0.012),
                    at(mid, d, roof(d) + 0.012),
                    0.017,
                    accent,
                )
        if i % 4 == 0:
            for j in range(6):
                d = 0.29 + 0.735 * j / 6
                e = d + 0.735 / 6
                m.pole(
                    at(a, d, roof(d) + 0.008), at(a, e, roof(e) + 0.008), 0.013, wood
                )
        if i % 2 == 0 and sin(a) > -0.918:
            m.pole(at(a, 1.02, 0.904), at(a, 1.24, 0), 0.012, wood)
    band(0.294, 1.447, 0.294, 1.527, wood)
    band(0.294, 1.527, 0.252, 1.527, 0xB46229)
    band(0.252, 1.527, 0.252, 1.436, wood)
    m.cone((0, 0, 1.298), 0.32, 0.32, 0.009, 0x311F19, 32)
    for j in (-1, 0, 1):
        for i in range(-5, 5):

            def arch(k, offset=j * 0.079):
                t = k / 5
                return (
                    offset,
                    t * ((0.274 * r) ** 2 - offset**2) ** 0.5,
                    1.506 + 0.093 * (1 - t * t),
                )

            a, b = arch(i), arch(i + 1)
            m.pole(a, b, 0.018, 0xD2863C)
            m.pole(
                (a[1], a[0], a[2] + 0.008), (b[1], b[0], b[2] + 0.008), 0.018, 0xD2863C
            )
    m.box((0, -r, 0.44), (0.617, 0.131, 0.88), wood)
    for sign in (-1, 1):
        m.box((sign * 0.127, -r - 0.073, 0.44), (0.208, 0.028, 0.742), accent)
        for z in (0.238, 0.615):
            m.box((sign * 0.127, -r - 0.097, z), (0.128, 0.016, 0.206), 0xEABE6E)
    m.box((0, -r - 0.48, 0.022), (0.86, 1, 0.036), accent)
    for j in range(3):
        m.box((0, -r - 0.26 - j * 0.24, 0.048), (0.152, 0.152, 0.01), 0xFFCF74, 0.785)
    for side in (-1, 1):
        for j in range(7):
            m.box(
                (side * 0.359, -r - 0.117 - j * 0.126, 0.045),
                (0.065, 0.065, 0.009),
                0xFFD383,
                0.785,
            )
        m.box((side * 0.316, -r - 0.07, 0.452), (0.056, 0.071, 0.903), 0xAD632F)
        m.box((side * 0.045, -r - 0.109, 0.437), (0.024, 0.036, 0.092), 0xE9AF46)
    m.box((0, -r - 0.062, 0.894), (0.737, 0.137, 0.072), wood)
    return m
