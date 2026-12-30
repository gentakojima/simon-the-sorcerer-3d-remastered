#!/usr/bin/env python3
"""Simon the Sorcerer 3D Remastered · 025 · Skip speech and cutscenes."""
from plus import cli, instalar


def ejecutar(juego, accion, **opciones):
    instalar(juego, 25, accion, **opciones)


if __name__ == "__main__":
    cli(25)
