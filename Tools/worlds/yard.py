"""Малые сюжетные сцены фермы и деревни для ближних планов."""

from geometry import Model


def wagon(x, y, winter):
    """Создаёт зимние сани со свёртками или хозяйственную повозку с тыквами."""
    m = Model(x, y, yaw=0.48)
    m.box((0, 0, 0.33), (1.64, 0.82, 0.12), 0x65301A)
    for side in [-1, 1]:
        for j in range(3):
            m.box((0, side * 0.404, 0.43 + j * 0.107), (1.72, 0.064, 0.098), 0x9C1412 if winter else 0xAD6421)
        for s in [-1, 1]:
            m.box((s * 0.75, side * 0.414, 0.54), (0.08, 0.101, 0.5), 0x55321C)
            if not winter:
                from math import cos, sin, tau

                for i in range(12):
                    a = i * tau / 12
                    b = (i + 1) * tau / 12
                    center = (0.586 * s, side * 0.503, 0.31)
                    rim = (center[0] + 0.303 * cos(a), center[1], center[2] + 0.303 * sin(a))
                    m.pole(center, rim, 0.024, 0x5A260E)
                    m.pole(
                        rim,
                        (center[0] + 0.303 * cos(b), center[1], center[2] + 0.303 * sin(b)),
                        0.048,
                        0x27180B,
                    )
        if winter:
            m.pole((-0.96, side * 0.31, 0.07), (0.93, side * 0.31, 0.07), 0.056, 0xE3AD43)
            m.pole((0.93, side * 0.31, 0.07), (1.22, side * 0.31, 0.414), 0.056, 0xE3AD43)
            m.box((0, side * 0.31, 0.197), (1.34, 0.085, 0.267), 0x96140C)
    for i in range(6):
        a, b = i % 3 * 0.524 - 0.524, i // 3 * 0.35 - 0.176
        if winter:
            m.box((a, b, 0.61), (0.421, 0.327, 0.446), [0x126341, 0xBB2415, 0x163D6A][i % 3])
            m.box((a, b, 0.62), (0.062, 0.332, 0.452), 0xFFAD17)
            m.box((a, b, 0.62), (0.43, 0.057, 0.459), 0xFFBC16)
        else:
            m.cone((a, b, 0.43), 0.132, 0.203, 0.16, 0xE15906)
            m.cone((a, b, 0.59), 0.203, 0.137, 0.169, 0xFF8004)
            m.cone((a, b, 0.76), 0.046, 0.02, 0.102, 0x446513)
    return m
