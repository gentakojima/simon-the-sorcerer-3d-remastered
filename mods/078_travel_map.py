#!/usr/bin/env python3
"""Simon the Sorcerer 3D Remastered · 078 · Illustrated travel maps with aspect-correct navigation."""
from plus import cli, instalar


def ejecutar(juego, accion, **opciones):
    instalar(juego, 78, accion, **opciones)


if __name__ == "__main__":
    cli(78)
