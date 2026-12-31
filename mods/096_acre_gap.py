#!/usr/bin/env python3
"""Simon the Sorcerer 3D Remastered · 096 · Gnome Firing Contest at Acre Gap."""
from plus import cli, instalar


def ejecutar(juego, accion, **opciones):
    instalar(juego, 96, accion, **opciones)


if __name__ == "__main__":
    cli(96)
