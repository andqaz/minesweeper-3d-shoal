"""Создаёт локальные наборы трёхмерных декораций для всех тем Shoal."""

from cargo import keg
from details import garden, lighthouse
from egypt import egypt
from geometry import Model, Motion, save
from harbor import harbor
from mines import miniatures
from village import village
from yard import wagon

for theme, models in [("Bay", harbor()), ("Farm", village(False)), ("Noel", village(True))]:
    models += [lighthouse()] if theme == "Bay" else garden(theme == "Noel")
    if theme != "Bay":
        models.append(wagon(-7.96, -1.6, theme == "Noel"))
        models.append(wagon(1.81, 6.2, theme == "Noel"))
    if theme != "Noel":
        for i in range(6):
            bird = Model(0, 0, 0, Motion.BIRD)
            for sign in [-1, 1]:
                bird.tri(
                    (0, -0.07, 0),
                    (0, 0.12, 0),
                    (sign * 0.24, 0.065, 0.086),
                    0xF4EED8 if theme == "Bay" else 0x28160B,
                )
            models.append(bird)
    if theme == "Bay":
        models.extend([keg(False), keg(True)])
    save(theme, models + miniatures(theme))
save("Dunes", egypt() + miniatures("Dunes"))
