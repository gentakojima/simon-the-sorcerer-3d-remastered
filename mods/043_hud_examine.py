#!/usr/bin/env python3
"""Simon the Sorcerer 3D Remastered · 043 · Examine and cycle focused objects with the mouse."""
from plus import cli, instalar


def ejecutar(juego, accion, **opciones):
    instalar(juego, 43, accion, **opciones)


if __name__ == "__main__":
    cli(43)
