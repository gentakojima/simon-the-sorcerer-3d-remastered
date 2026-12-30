#!/usr/bin/env python3
"""Simon the Sorcerer 3D Remastered · 033 · Tabbed spellbook."""
from plus import cli, instalar


def ejecutar(juego, accion, **opciones):
    instalar(juego, 33, accion, **opciones)


if __name__ == "__main__":
    cli(33)
