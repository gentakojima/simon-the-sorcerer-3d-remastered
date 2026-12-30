#!/usr/bin/env python3
"""Simon the Sorcerer 3D Remastered · 040 · Hold to skip ring."""
from plus import cli, instalar


def ejecutar(juego, accion, **opciones):
    instalar(juego, 40, accion, **opciones)


if __name__ == "__main__":
    cli(40)
