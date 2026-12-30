#!/usr/bin/env python3
"""Simon the Sorcerer 3D Remastered · 024 · Gameplay controls in playable scenes."""
from plus import cli, instalar


def ejecutar(juego, accion, **opciones):
    instalar(juego, 24, accion, **opciones)


if __name__ == "__main__":
    cli(24)
