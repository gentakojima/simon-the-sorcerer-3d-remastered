#!/usr/bin/env python3
"""Simon the Sorcerer 3D Remastered · 100 · Smooth scripted camera motion."""
from plus import cli, instalar


def ejecutar(juego, accion, **opciones):
    instalar(juego, 100, accion, **opciones)


if __name__ == "__main__":
    cli(100)
