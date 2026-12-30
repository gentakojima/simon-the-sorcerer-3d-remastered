"""Transformación reversible del escritorio de Wine, común a 001, 002, 004 y 007."""

FIJO = b"/desktop=Simon3D,800x600 "
VARIABLE = b'"/desktop=Simon3D,$resolucion" '
COMENTARIO = "# El escritorio virtual ofrece al juego su resolución original.\n".encode()
BLOQUE = r'''# El escritorio virtual sigue la resolución elegida en Simon 3D.
# Mod 007 · La segunda línea de settings.txt contiene ancho * alto * profundidad.
resolucion=800x600
if [ -r settings.txt ]; then
    medida=$(sed -n '2{ s/[[:space:]]//g; p; }' settings.txt)
    case "$medida" in
        640\*480\*16|640\*480\*32) resolucion=640x480 ;;
        1024\*768\*16|1024\*768\*32) resolucion=1024x768 ;;
    esac
fi
'''.encode()


EXTENSION = b'''# Simon the Sorcerer 3D Remastered
if [ -f Remastered.json ] && [ -f ../mods/plus.py ]; then
    case "$WINEDLLOVERRIDES" in
        *ddraw=n,b*) exec python3 -B ../mods/plus.py "$resolucion" --jugar ;;
    esac
fi
'''


def english(datos):
    return datos.replace(b"--clasico) export", b"--classic|--clasico) export", 1).replace(
        b"Uso: ./Jugar.sh [--fps | --clasico]", b"Usage: $0 [--fps | --classic]", 1)


def dinamico(datos):
    return english(datos.replace(COMENTARIO, BLOQUE + EXTENSION, 1).replace(FIJO, VARIABLE, 1))


def fijo(datos):
    base = datos.replace(EXTENSION, b"", 1)
    anterior = base.replace(BLOQUE, COMENTARIO, 1).replace(VARIABLE, FIJO, 1)
    anterior = anterior.replace(b"--classic|--clasico) export", b"--clasico) export", 1).replace(
        b"Usage: $0 [--fps | --classic]", b"Uso: ./Jugar.sh [--fps | --clasico]", 1)
    expected = dinamico(anterior)
    legacy = anterior.replace(COMENTARIO, BLOQUE + EXTENSION, 1).replace(FIJO, VARIABLE, 1)
    if datos not in (expected, legacy, legacy.replace(EXTENSION, b"", 1)):
        raise ValueError("Preserved custom launcher settings")
    return anterior
