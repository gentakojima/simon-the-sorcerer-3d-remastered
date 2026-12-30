#!/usr/bin/env python3
"""Simon the Sorcerer 3D Remastered · 064 · Temple grounds side walls."""
from plus import cli, instalar


def ejecutar(juego, accion, **opciones):
    instalar(juego, 64, accion, **opciones)


if __name__ == "__main__":
    cli(64)
