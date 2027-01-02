#!/usr/bin/env python3
"""Simon the Sorcerer 3D Remastered · 105 · The treasure hunter."""
from plus import cli, instalar


def ejecutar(juego, accion, **opciones):
    instalar(juego, 105, accion, **opciones)


if __name__ == "__main__":
    cli(105)
