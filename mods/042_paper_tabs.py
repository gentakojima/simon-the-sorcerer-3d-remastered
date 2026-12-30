#!/usr/bin/env python3
"""Simon the Sorcerer 3D Remastered · 042 · Parchment book tabs."""
from plus import cli, instalar


def ejecutar(juego, accion, **opciones):
    instalar(juego, 42, accion, **opciones)


if __name__ == "__main__":
    cli(42)
