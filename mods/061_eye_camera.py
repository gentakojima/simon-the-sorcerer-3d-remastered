#!/usr/bin/env python3
"""Simon the Sorcerer 3D Remastered · 061 · Eye room camera recovery."""
from plus import cli, instalar


def ejecutar(juego, accion, **opciones):
    instalar(juego, 61, accion, **opciones)


if __name__ == "__main__":
    cli(61)
