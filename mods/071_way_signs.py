#!/usr/bin/env python3
"""Simon the Sorcerer 3D Remastered · 071 · Readable signposts in the installed game language."""
from plus import cli, instalar


def ejecutar(juego, accion, **opciones):
    instalar(juego, 71, accion, **opciones)


if __name__ == "__main__":
    cli(71)
