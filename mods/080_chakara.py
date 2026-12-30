#!/usr/bin/env python3
"""Simon the Sorcerer 3D Remastered · 080 · Keep the Chakara visible while aiming."""
from plus import cli, instalar


def ejecutar(juego, accion, **opciones):
    instalar(juego, 80, accion, **opciones)


if __name__ == "__main__":
    cli(80)
