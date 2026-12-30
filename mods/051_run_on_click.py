#!/usr/bin/env python3
"""Simon the Sorcerer 3D Remastered · 051 · Run on single click."""
from plus import cli, instalar


def ejecutar(juego, accion, **opciones):
    instalar(juego, 51, accion, **opciones)


if __name__ == "__main__":
    cli(51)
