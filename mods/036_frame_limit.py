#!/usr/bin/env python3
"""Simon the Sorcerer 3D Remastered · 036 · FPS limit."""
from plus import cli, instalar


def ejecutar(juego, accion, **opciones):
    instalar(juego, 36, accion, **opciones)


if __name__ == "__main__":
    cli(36)
