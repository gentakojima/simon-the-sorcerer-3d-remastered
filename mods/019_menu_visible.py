#!/usr/bin/env python3
"""Simon the Sorcerer 3D Remastered · 019 · Persistent menu."""
from plus import cli, instalar


def ejecutar(juego, accion, **opciones):
    instalar(juego, 19, accion, **opciones)


if __name__ == "__main__":
    cli(19)
