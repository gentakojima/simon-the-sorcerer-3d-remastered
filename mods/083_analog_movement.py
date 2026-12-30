#!/usr/bin/env python3
"""Simon the Sorcerer 3D Remastered · 083 · Analog steering and faster running and sprinting on all devices."""
from plus import cli, instalar


def ejecutar(juego, accion, **opciones):
    instalar(juego, 83, accion, **opciones)


if __name__ == "__main__":
    cli(83)
