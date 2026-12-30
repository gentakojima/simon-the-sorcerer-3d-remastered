#!/usr/bin/env python3
"""Simon the Sorcerer 3D Remastered · 023 · Point and click pathfinding."""
from plus import cli, instalar


def ejecutar(juego, accion, **opciones):
    instalar(juego, 23, accion, **opciones)


if __name__ == "__main__":
    cli(23)
