#!/usr/bin/env python3
"""Simon the Sorcerer 3D Remastered · 041 · Open inventory from the hand icon."""
from plus import cli, instalar


def ejecutar(juego, accion, **opciones):
    instalar(juego, 41, accion, **opciones)


if __name__ == "__main__":
    cli(41)
