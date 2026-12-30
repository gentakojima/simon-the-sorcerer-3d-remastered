#!/usr/bin/env python3
"""Simon the Sorcerer 3D Remastered · 015 · Fast fades."""
from plus import cli, instalar


def ejecutar(juego, accion, **opciones):
    instalar(juego, 15, accion, **opciones)


if __name__ == "__main__":
    cli(15)
