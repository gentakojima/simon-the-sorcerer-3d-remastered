"""Read the installed game options and persist changes from the in-game book."""
import hashlib
import runpy

from plus import MODS, leer, opciones, integrar, validar_opciones


def mod(n):
    return runpy.run_path(str(next(MODS.glob(f"{n:03}_*.py"))))


def detectar(juego):
    cfg = leer(juego)
    intro = mod(5)
    def activo(p):
        digest = hashlib.sha256((juego / p).read_bytes()).hexdigest()
        return any(digest in intro[key][p][1:] for key in ("HUELLAS", "SPANISH"))
    escena = "directo" if activo(intro["TEMPLO"]) else "templo" if activo(intro["MENU"]) else "original"
    exe = hashlib.sha256((juego / "Simon3D.exe").read_bytes()).hexdigest()
    if cfg["short_loading"] and not cfg["silencio"]:
        carga = "corto"
    elif any(exe == par[1] for par in mod(6)["HUELLAS"]):
        carga = "silencio" if cfg["silencio"] else "capitulo"
    else:
        carga = "original" if (juego / "Music/loading.mp3").exists() else "vaso"
    return cfg, escena, carga


def guardar(juego, cfg, escena, carga):
    _, antes, pista = detectar(juego)
    cfg = validar_opciones({**cfg, "silencio": carga == "silencio", "short_loading": carga == "corto"})
    if escena not in ("original", "templo", "directo") or carga not in ("original", "silencio", "capitulo", "vaso", "corto"):
        raise ValueError("Invalid game setting")
    integrar(juego)
    if escena != antes:
        mod(5)["ejecutar"](juego, "revertir" if escena == "original" else "aplicar", escena == "templo")
    if carga != pista and carga != "corto":
        mod(3)["ejecutar"](juego, "revertir" if carga == "original" else "aplicar")
        mod(6)["ejecutar"](juego, "aplicar" if carga in ("silencio", "capitulo") else "revertir")
    opciones(juego, cfg)
