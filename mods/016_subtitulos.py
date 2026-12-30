#!/usr/bin/env python3
"""Simon the Sorcerer 3D Remastered · 016 · Subtitles."""
from plus import cli, instalar


def ejecutar(juego, accion, **opciones):
    instalar(juego, 16, accion, **opciones)


if __name__ == "__main__":
    cli(16)
