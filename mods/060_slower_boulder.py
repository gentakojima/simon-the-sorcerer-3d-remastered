#!/usr/bin/env python3
"""Simon the Sorcerer 3D Remastered · 060 · Slower temple boulder."""
from plus import cli, instalar


def ejecutar(juego, accion, **opciones):
    instalar(juego, 60, accion, **opciones)


if __name__ == "__main__":
    cli(60)
