#!/usr/bin/env python3
"""Simon the Sorcerer 3D Remastered · 053 · Pause the flyby behind the book."""
from plus import cli, instalar


def ejecutar(juego, accion, **opciones):
    instalar(juego, 53, accion, **opciones)


if __name__ == "__main__":
    cli(53)
