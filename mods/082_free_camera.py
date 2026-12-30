#!/usr/bin/env python3
"""Simon the Sorcerer 3D Remastered · 082 · Independent outdoor camera on the right stick."""
from plus import cli, instalar


def ejecutar(juego, accion, **opciones):
    instalar(juego, 82, accion, **opciones)


if __name__ == "__main__":
    cli(82)
