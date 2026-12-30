#!/usr/bin/env python3
"""Simon the Sorcerer 3D Remastered · 046 · Long-distance point and click."""
from plus import cli, instalar


def ejecutar(juego, accion, **opciones):
    instalar(juego, 46, accion, **opciones)


if __name__ == "__main__":
    cli(46)
