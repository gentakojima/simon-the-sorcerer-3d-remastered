#!/usr/bin/env python3
"""Simon the Sorcerer 3D Remastered · 110 · Tighter opening scenes and improved effects."""
from plus import cli, instalar


def ejecutar(juego, accion, **opciones):
    instalar(juego, 110, accion, **opciones)


if __name__ == "__main__":
    cli(110)
