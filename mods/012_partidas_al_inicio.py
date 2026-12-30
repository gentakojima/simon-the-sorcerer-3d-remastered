#!/usr/bin/env python3
"""Simon the Sorcerer 3D Remastered · 012 · Saved games on launch."""
from plus import cli, instalar


def ejecutar(juego, accion, **opciones):
    instalar(juego, 12, accion, **opciones)


if __name__ == "__main__":
    cli(12)
