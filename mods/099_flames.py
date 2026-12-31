#!/usr/bin/env python3
"""Simon the Sorcerer 3D Remastered · 099 · Animated flames."""
from plus import cli, instalar


def ejecutar(juego, accion, **opciones):
    instalar(juego, 99, accion, **opciones)


if __name__ == "__main__":
    cli(99)
