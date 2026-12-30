#!/usr/bin/env python3
"""Simon the Sorcerer 3D Remastered · 081 · Contextual mouse actions and HUD shortcuts."""
from plus import cli, instalar


def ejecutar(juego, accion, **opciones):
    instalar(juego, 81, accion, **opciones)


if __name__ == "__main__":
    cli(81)
