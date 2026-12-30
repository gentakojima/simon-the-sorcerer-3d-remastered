#!/usr/bin/env python3
"""Simon the Sorcerer 3D Remastered · 010 · Control hints."""
from plus import cli, instalar


def ejecutar(juego, accion, **opciones):
    instalar(juego, 10, accion, **opciones)


if __name__ == "__main__":
    cli(10)
