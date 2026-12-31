#!/usr/bin/env python3
"""Simon the Sorcerer 3D Remastered · 095 · Temple arcades, stairways and summit."""
from plus import cli, instalar


def ejecutar(juego, accion, **opciones):
    instalar(juego, 95, accion, **opciones)


if __name__ == "__main__":
    cli(95)
