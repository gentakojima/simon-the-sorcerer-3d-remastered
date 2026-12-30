#!/usr/bin/env python3
"""Simon the Sorcerer 3D Remastered · 091 · Point at an active object and let Simon walk up to use or examine it."""
from plus import cli, instalar


def ejecutar(juego, accion, **opciones):
    instalar(juego, 91, accion, **opciones)


if __name__ == "__main__":
    cli(91)
