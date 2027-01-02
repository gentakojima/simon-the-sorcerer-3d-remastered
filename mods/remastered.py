#!/usr/bin/env python3
"""Manage the individual Simon the Sorcerer 3D Remastered mods."""
import argparse
from pathlib import Path
import subprocess
import sys

from plus import MODS, TITULO, PERFILES

ACTIONS = {"status": "estado", "apply": "aplicar", "revert": "revertir"}
# Keep retired numbers vacant so existing commands still address the same mods.
NAMES = (
    "Direct launch", "Vulkan", "Silent loading", "Controller", "Skip introduction",
    "Chapter audio", "Original resolution", "Widescreen", "Full screen", "Control hints",
    "Quit to desktop", "Saved games on launch", None, "Point and click",
    "Fast fades", "Subtitles", "Settings book", "Esc opens book", "Persistent menu",
    "Centered credits", "Dialogue choices",
    "Illuminated main menu",
    "Point and click pathfinding",
    "Gameplay controls in playable scenes",
    "Skip speech and cutscenes",
    "Inventory, saved games and settings",
    "Book shortcuts and streamlined settings",
    "Compact device hints",
    "Remastered loading artwork",
    "Remastered credits",
    "Dialogue history",
    "Faster mouse turning",
    "Tabbed spellbook",
    "Minimum loading screen time",
    "Approach and face clicked objects",
    "FPS limit",
    "High-resolution HUD",
    "Walk through open doorways",
    "Silent loading clip",
    "Hold to skip ring",
    "Open inventory from the hand icon",
    "Parchment book tabs",
    "Examine and cycle focused objects with the mouse",
    "Ultrawide book desk",
    "Panoramic title loading screen",
    "Long-distance point and click",
    "Remastered gate in the title flyby",
    "Short loading sound",
    "High-resolution carving on the first altar",
    "Opening gate masonry and hedges",
    "Run on single click",
    "High-resolution wizard hat cursor",
    "Keep the title camera in sync while browsing the book",
    "Chamber of Rebirth walls and door frame",
    "Walk clear of door thresholds",
    "Camera-relative movement for keyboard and controller",
    "High-resolution pyramid stair rails and steps",
    "Localized panoramic Chapter One artwork",
    "Lower the Adventure Soft emblem on the title splash",
    "Slower temple boulder",
    "Restore the camera by the temple eye after death and loading",
    "Update widescreen clipping when the camera changes",
    "Tree of Life paving and stone edging",
    "Temple grounds side walls and carved panels",
    "Simon’s facial expressions, ears and hair",
    "Simon’s robe, hat, striped shirt, jeans and shoes",
    "Tree of Life staircase and carved posts",
    "Judas’s hut, shutters, sign, beams and interior",
    "Look around with the right stick in third person",
    "Localized panoramic artwork for Chapters Two to Six",
    "Readable signposts in the installed game language",
    "Spanish inscription in the Chamber of Rebirth",
    "Night sky and mountain ridges behind the tower in the title flyby",
    "Village façades and the Killah, Max and High nameplates",
    "Church masonry, slate, bell tower and stained glass in the title flyby",
    "Rock walls in the flyby and forest ravine",
    "Higher precision depth buffer with automatic fallback",
    "Illustrated travel maps with mouse, keyboard and gamepad controls",
    "Sprint to a target with middle-click, or toggle sprint with L3",
    "Show Simon's hand and the Chakara while aiming",
    "Compact mouse actions and inventory shortcuts",
    "Orbit the outdoor camera with the right stick in camera-relative mode",
    "Steer with the analog stick and run and sprint faster with any input device",
    "Shorten the telephone box entrance and exit animations",
    "Glide along walls with a keyboard or controller",
    "Show the Gnome Firing Contest notice in HD in the installed game language",
    "Follow curves around obstacles with point-and-click movement",
    "Restore temple floors, walls and chamber inscriptions in HD",
    "Restore the arches, standing stones and bridge supports in the opening flyby",
    "Drag with the right mouse button to orbit Simon and hold left for actions",
    "Show active objects in the eye frame and approach them for the selected action",
    "Aim with the mouse in first person and turn the camera while crouching",
    "Light the temple as the eye opens so the puzzle can be played without sound",
    "Restore Tomb Trader, its souvenirs and signs in the installed game language",
    "Restore the temple arches, pyramid stairways and summit",
    "Redraw the Gnome Firing Contest at Acre Gap and localize its banners and scores",
    "Restore the animated opening recap, Sordid’s portrait, tower and apprentice",
    "Restore the temple ceremony, its characters, stairways and bell",
    "Redraw the animated flames in the flyby, both introductions and shared scenes",
    "Smooth scripted camera moves and turns throughout the game (experimental)",
    "Restore Acre Gap's grass, worn earth and contest lawn and align the entrance terrain",
    "Call the Fairy Godmother to guide Simon through the forest",
    "Ask the Fairy Godmother about current objectives and puzzles in Chapter Two",
    "Redraw the forest, grass, hedges, fields and riverbanks and align terrain edges",
    "Help the Chakara reach the metal detector from the rim of the hole",
    "Show a sight that turns gold over active Chakara targets",
    "Show the metal detector’s signal strength and pulses while searching",
    "High-resolution inventory icons",
    "Revise Spanish dialogue, replies and inventory descriptions",
    "Tighten the opening ceremony and refine Sordid’s awakening, rain and particle effects",
    "Restore the Fairy Godmother’s costume, wings and facial animation",
    "High-resolution icons for characters and interactive objects in the world",
    "Show new items flying into the inventory",
    "Time Simon’s reaction to the High Priest’s greeting",
    "The High Priest, his throne and Calypso’s letter in HD",
)


def main():
    parser = argparse.ArgumentParser(description=TITULO, formatter_class=argparse.RawDescriptionHelpFormatter,
        epilog="\n".join(f"{n:03}  {name}" for n, name in enumerate(NAMES, 1) if name))
    parser.add_argument("number", type=int, help="Mod number from the list below")
    parser.add_argument("action", choices=ACTIONS)
    parser.add_argument("--game", type=Path, help="Override the active Steam copy or the standalone GOG installation")
    parser.add_argument("--prefix", type=Path, help="Wine prefix for 004")
    parser.add_argument("--keep-temple", action="store_true", help="Keep the temple scene in 005")
    parser.add_argument("--resolution", help="Window resolution for 008, such as 1920x1080")
    parser.add_argument("--layout", choices=(*PERFILES[:-1],"generic"), help="Button labels for 010")
    args = parser.parse_args()
    if not 1 <= args.number <= len(NAMES):
        parser.error(f"Choose a mod from 001 to {len(NAMES):03}.")
    if NAMES[args.number-1] is None:
        parser.error(f"Mod {args.number:03} is retired. Press F2 in the game to change settings.")
    if args.game is None:
        from steam import active_game
        try:
            args.game = active_game()
        except (ValueError, KeyError, OSError) as exc:
            parser.error(str(exc))
    script = next(MODS.glob(f"{args.number:03}_*.py"))
    cmd = [sys.executable, "-B", str(script), ACTIONS[args.action], "--juego", str(args.game.resolve())]
    for num, name, value in ((4,"--prefijo",args.prefix), (5,"--solo-intro",args.keep_temple),
                             (8,"--resolucion",args.resolution), (10,"--perfil",args.layout)):
        if value:
            if num != args.number:
                parser.error(f"This option belongs to mod {num:03}.")
            cmd.append(name)
            if value is not True:
                cmd.append("generico" if value == "generic" else str(value))
    return subprocess.call(cmd)


if __name__ == "__main__":
    sys.exit(main())
