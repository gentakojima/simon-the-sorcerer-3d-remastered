#!/usr/bin/env python3
"""Simon the Sorcerer 3D Remastered · 077 · Higher precision depth buffer with automatic fallback."""
from plus import cli, instalar


def ejecutar(juego, accion, **opciones):
    instalar(juego, 77, accion, **opciones)


if __name__ == "__main__":
    cli(77)
