#!/usr/bin/env python3
"""Simon the Sorcerer 3D Remastered · 011 · Quit to desktop."""
from plus import cli, instalar


def ejecutar(juego, accion, **opciones):
    instalar(juego, 11, accion, **opciones)


if __name__ == "__main__":
    cli(11)
