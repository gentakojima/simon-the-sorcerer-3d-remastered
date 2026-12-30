"""GTK settings for Simon the Sorcerer 3D Remastered."""
import hashlib
import runpy
import subprocess
import sys

from plus import (MODS, TITULO, RESOLUCIONES, PERFILES, FPS_LIMITS, leer, opciones, integrar,
                  validar_opciones, guardados, monitor, language, translator)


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


def launch_command(juego):
    """Keep Save & play on the same renderer and prefix as the public launcher."""
    for marker, flags in ((".steam-edition.json", []), (".gog-edition.json", ["--gog"])):
        if (juego/marker).is_file():
            return [sys.executable, "-B", str(MODS/"steam.py"), "play", *flags]
    return [juego/"Jugar.sh"]


def ventana(juego):
    import gi
    gi.require_version("Gtk", "3.0")
    from gi.repository import Gtk, Gdk
    cfg, escena, carga = detectar(juego)
    tr = translator(language(juego))
    nativa = monitor()
    w = Gtk.Window(title=TITULO)
    w.set_position(Gtk.WindowPosition.CENTER)
    w.set_default_size(660, 570)
    w.connect("destroy", Gtk.main_quit)
    css = Gtk.CssProvider()
    css.load_from_data(b"""
    #cabecera {background: #211b32; color: #fff1cd; padding: 18px 22px;}
    #titulo {font-size: 22px; font-weight: bold; font-family: Georgia,serif;}
    #sub {color: #e4bb79; font-weight: bold; font-size: 12px; letter-spacing: 3px;}
    #pie {padding: 14px 20px;}
    #jugar {background: #593467; color: white; border: 0; font-weight: bold; padding: 9px 18px;}
    #jugar:hover {background: #704384;}
    #estado {font-size: 12px;}
    """)
    Gtk.StyleContext.add_provider_for_screen(Gdk.Screen.get_default(), css,
                                              Gtk.STYLE_PROVIDER_PRIORITY_APPLICATION)
    def caja(vertical=True, espacio=0, nombre=None):
        b = Gtk.Box(orientation=Gtk.Orientation.VERTICAL if vertical else Gtk.Orientation.HORIZONTAL,
                    spacing=espacio)
        if nombre:
            b.set_name(nombre)
        return b

    def etiqueta(texto, nombre=None):
        e = Gtk.Label(label=tr(texto), xalign=0)
        if nombre:
            e.set_name(nombre)
        return e

    raiz = caja()
    w.add(raiz)
    cabecera = caja(True, 4, "cabecera")
    cabecera.add(etiqueta("Simon the Sorcerer 3D", "titulo"))
    cabecera.add(etiqueta("REMASTERED", "sub"))
    raiz.pack_start(cabecera, False, False, 0)
    paginas = Gtk.Notebook()
    paginas.set_show_border(False)
    raiz.pack_start(paginas, True, True, 0)
    filas = {}
    valores = {}

    def pagina(titulo):
        p = Gtk.Grid(column_spacing=28, row_spacing=15, margin=22)
        paginas.append_page(p, etiqueta(titulo))
        filas[p] = 0
        return p

    def fila(p, texto, control, clave):
        i = filas[p]
        e = etiqueta(texto)
        if clave in ("resolucion", "completa", "hd_textures", "raton", "mando", "partidas", "carga"):
            e.set_text(e.get_text() + " *")
            e.set_tooltip_text(tr("* Restart required"))
        e.set_hexpand(True)
        p.attach(e, 0, i, 1, 1)
        p.attach(control, 1, i, 1, 1)
        filas[p] += 1
        valores[clave] = control
        return control

    def elegir(p, clave, titulo, lista, actual):
        c = Gtk.ComboBoxText()
        for v, texto in lista:
            c.append(v, tr(texto))
        c.set_active_id(actual)
        return fila(p, titulo, c, clave)

    def boton(p, clave, texto):
        c = Gtk.Switch(active=cfg[clave], halign=Gtk.Align.END)
        return fila(p, texto, c, clave)

    imagen = pagina("Display")
    completa = boton(imagen, "completa", tr("Full screen") + " · " + nativa.replace("x", " × "))
    medidas = list(RESOLUCIONES)
    if cfg["resolucion"] not in medidas:
        medidas.append(cfg["resolucion"])
    def etiqueta_res(medida):
        x, y = map(int, medida.split("x"))
        aspecto = "21∶9" if x/y>2 else "16∶9" if abs(x/y-16/9)<0.01 else "4∶3" if abs(x/y-4/3)<.01 else ""
        return f"{x} × {y}     {aspecto}"
    res = elegir(imagen, "resolucion", "Window resolution",
                 [("juego", "Use original game settings")] + [(m, etiqueta_res(m)) for m in medidas],
                 cfg["resolucion"] if cfg["hd"] else "juego")
    completa.connect("notify::active", lambda c, prop: res.set_sensitive(not c.get_active()))
    res.set_sensitive(not completa.get_active())
    dialogue = pagina("Dialogue")
    boton(dialogue, "subtitulos", "Subtitles")
    elegir(dialogue, "subtitle_size", "Text size", [
        ("medium", "Medium"), ("large", "Large"), ("extra", "Extra large")], cfg["subtitle_size"])
    elegir(dialogue, "subtitle_background", "Text background", [
        ("off", "Off"), ("light", "Light"), ("dark", "Dark"), ("solid", "Solid")],
        cfg["subtitle_background"])
    note = etiqueta("Text size and background apply to both subtitles and replies.\nEnable point and click in Controls to choose replies with the mouse.")
    if cfg["history"]:
        tip = ("Press H or hold the middle mouse button to open dialogue history."
               if cfg["sprint"] else "H or middle click opens dialogue history.")
        note.set_text(note.get_text() + "\n" + tr(tip))
    note.get_style_context().add_class("dim-label")
    dialogue.attach(note, 0, filas[dialogue], 2, 1)
    boton(imagen, "hd_textures", "HD textures")
    boton(imagen, "fps", "Show FPS")
    if cfg["frame_limiter"]:
        elegir(imagen, "fps_limit", "FPS limit",
               [(str(v), f"{v} FPS" if v else "Unlimited") for v in FPS_LIMITS],
               str(cfg["fps_limit"]))
    nota = etiqueta("Full screen uses your monitor’s native resolution.\nResolution changes take effect on the next launch.")
    nota.get_style_context().add_class("dim-label")
    imagen.attach(nota, 0, filas[imagen], 2, 1)
    partida = pagina("Game")
    boton(partida, "partidas", "Open saved games on launch if available")
    elegir(partida, "carga", "Loading audio", [
        ("corto", "Short"),
        ("capitulo", "Short theme at chapter start"), ("silencio", "Silent"),
        ("original", "Original"), ("vaso", "Glass only")], carga)
    control = pagina("Controls")
    mando = boton(control, "mando", "Enable controller (mod 004)")
    perfil = elegir(control, "perfil", "Button layout",
                    zip(PERFILES, ("Auto-detect", "Xbox", "PlayStation", "Nintendo", "Generic gamepad")),
                    cfg["perfil"])
    perfil.set_sensitive(mando.get_active())
    mando.connect("notify::active", lambda c, prop: perfil.set_sensitive(c.get_active()))
    boton(control, "guia", "Show control hints")
    elegir(control, "camera_controls", "Movement",
           [("camera", "Camera relative"), ("tank", "Tank")],
           "camera" if cfg["camera_controls"] else "tank")
    boton(control, "raton", "Point and click")
    boton(control, "run_on_click", "Run on single click")
    nota = etiqueta("Double-click to use the other speed.\nRight-click during play for actions. Space opens Inventory. Esc opens Save/Load.")
    if cfg["sprint"]:
        nota.set_text(nota.get_text() + "\n" + tr("Sprint with middle click or toggle it with R3."))
    nota.get_style_context().add_class("dim-label")
    control.attach(nota, 0, filas[control], 2, 1)
    raiz.pack_start(Gtk.Separator(), False, False, 0)
    pie = caja(False, 10, "pie")
    raiz.pack_start(pie, False, False, 0)
    cantidad = len(guardados(juego))
    estado = etiqueta(f'{tr("Saved games")} · {cantidad}', "estado")
    info = caja(True, 3)
    info.add(estado)
    info.add(etiqueta("* Restart required", "estado"))
    pie.pack_start(info, True, True, 0)

    def aplicar(_, jugar):
        nonlocal cfg, escena, carga
        nuevas = cfg.copy()
        for k, control in valores.items():
            if k in ("carga", "resolucion"):
                continue
            if k == "fps_limit":
                nuevas[k] = int(control.get_active_id())
                continue
            if k == "camera_controls":
                nuevas[k] = control.get_active_id() == "camera"
                continue
            nuevas[k] = control.get_active_id() if k in ("perfil","subtitle_size","subtitle_background") else control.get_active()
        nuevas["hd"] = res.get_active_id() != "juego"
        if nuevas["hd"]:
            nuevas["resolucion"] = res.get_active_id()
        try:
            if (cfg, escena, carga) != detectar(juego):
                raise ValueError("Settings changed. Please reopen this window.")
            guardar(juego, nuevas, escena, valores["carga"].get_active_id())
            cfg, escena, carga = detectar(juego)
            estado.set_text(tr("Saved for next launch"))
            if jugar:
                subprocess.Popen(launch_command(juego), cwd=juego, start_new_session=True)
                w.destroy()
        except (ValueError, OSError) as exc:
            aviso = Gtk.MessageDialog(transient_for=w, modal=True, message_type=Gtk.MessageType.ERROR,
                                      buttons=Gtk.ButtonsType.NONE, text=tr(str(exc)))
            aviso.add_button(tr("Close"), Gtk.ResponseType.CLOSE)
            aviso.run()
            aviso.destroy()
    for nombre, jugar in (("Save", False), ("Save & play", True)):
        b = Gtk.Button(label=tr(nombre))
        b.connect("clicked", aplicar, jugar)
        if jugar:
            b.set_name("jugar")
        pie.add(b)
    w.show_all()
    Gtk.main()
