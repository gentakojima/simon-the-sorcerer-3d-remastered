#!/usr/bin/env python3
"""Simon the Sorcerer 3D Remastered · 079 · Native sprint for mouse and controller."""
from plus import cli, instalar


def ejecutar(juego, accion, **opciones):
    instalar(juego, 79, accion, **opciones)


if __name__ == "__main__":
    cli(79)
