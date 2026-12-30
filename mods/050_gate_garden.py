#!/usr/bin/env python3
"""Simon the Sorcerer 3D Remastered · 050 · Opening gate masonry and hedges."""
from plus import cli, instalar


def ejecutar(juego, accion, **opciones):
    instalar(juego, 50, accion, **opciones)


if __name__ == "__main__":
    cli(50)
