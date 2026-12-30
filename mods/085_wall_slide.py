#!/usr/bin/env python3
"""Simon the Sorcerer 3D Remastered · 085 · Steer along walls with a keyboard or controller."""
from plus import cli, instalar


def ejecutar(juego, accion, **opciones):
    instalar(juego, 85, accion, **opciones)


if __name__ == "__main__":
    cli(85)
