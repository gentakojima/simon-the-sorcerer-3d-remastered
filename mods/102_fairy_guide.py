#!/usr/bin/env python3
"""Simon the Sorcerer 3D Remastered · 102 · Fairy Godmother forest guide."""
from plus import cli, instalar


def ejecutar(juego, accion, **opciones):
    instalar(juego, 102, accion, **opciones)


if __name__ == "__main__":
    cli(102)
