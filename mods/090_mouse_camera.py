#!/usr/bin/env python3
"""Simon the Sorcerer 3D Remastered · 090 · Orbit the outdoor camera with a right-button drag."""
from plus import cli, instalar


def ejecutar(juego, accion, **opciones):
    instalar(juego, 90, accion, **opciones)


if __name__ == "__main__":
    cli(90)
