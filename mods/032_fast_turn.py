#!/usr/bin/env python3
"""Simon the Sorcerer 3D Remastered · 032 · Faster mouse turning."""
from plus import cli, instalar


def ejecutar(juego, accion, **opciones):
    instalar(juego, 32, accion, **opciones)


if __name__ == "__main__":
    cli(32)
