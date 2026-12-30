#!/usr/bin/env python3
"""Simon the Sorcerer 3D Remastered · 059 · Lower the Adventure Soft emblem on the title splash."""
from plus import cli, instalar


def ejecutar(juego, accion, **opciones):
    instalar(juego, 59, accion, **opciones)


if __name__ == "__main__":
    cli(59)
