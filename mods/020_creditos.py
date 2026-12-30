#!/usr/bin/env python3
"""Simon the Sorcerer 3D Remastered · 020 · Centered credits."""
from plus import cli, instalar


def ejecutar(juego, accion, **opciones):
    instalar(juego, 20, accion, **opciones)


if __name__ == "__main__":
    cli(20)
