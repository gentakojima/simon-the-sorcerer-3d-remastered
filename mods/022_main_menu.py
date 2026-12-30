#!/usr/bin/env python3
"""Simon the Sorcerer 3D Remastered · 022 · Illuminated main menu."""
from plus import cli, instalar


def ejecutar(juego, accion, **opciones):
    instalar(juego, 22, accion, **opciones)


if __name__ == "__main__":
    cli(22)
