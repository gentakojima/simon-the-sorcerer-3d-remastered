# Simon the Sorcerer 3D Remastered

**Work in progress · Unofficial fan mod for the Steam and GOG editions**

Play Simon 3D in widescreen with a mouse, a controller or the original keyboard controls. The launcher builds a separate, playable copy from **your installed game**. It leaves the original installation and its saves alone.

![The Remastered title screen in ultrawide](mods/previews/loading.jpg)

[Windows](#windows) · [Linux](#linux) · [General improvements](#general-improvements) · [By chapter](#improvements-by-chapter) · [Controls](#controls) · [Updating and saves](#updating-and-saves)

## Before you start

1. Install **Simon the Sorcerer 3D** from Steam or GOG. In Steam, select the language you want and let the download finish. Close the game.
2. [Download the project ZIP](https://github.com/gentakojima/simon-the-sorcerer-3d-remastered/archive/refs/heads/main.zip) and extract it, or clone this repository. Choose a short, writable path outside the game folder, such as `C:\Games\SimonRemastered`.
3. Install **Python 3.10 or later**. The launcher uses the standard library. The Windows game helpers are already built. Allow about **1.1 GB per edition or language** in addition to the download.

The first launch copies and prepares the game. Later launches reuse that copy. Start Remastered from this directory each time. Steam's normal Play button continues to launch the original.

On both platforms, select **Settings** on the title screen, open the book's **Options** tab during play or press **F2**. Close the book to save changes. Options marked with an asterisk take effect on the next launch.

## Windows

Install [Python for Windows](https://www.python.org/downloads/windows/) with the Python launcher or add Python to PATH. If you prefer the official embeddable distribution, create a `runtime` folder next to `steam.cmd` and extract it there. The launcher checks for `runtime\python.exe` first.

| Edition | First launch | Next time |
| --- | --- | --- |
| Steam | Double-click **`steam.cmd`**. It reads Steam's registry entry, library list and selected language. | Double-click `steam.cmd`. |
| GOG, English | Drag the installed **folder** containing `Simon3D.exe` onto **`gog.cmd`**. | Double-click `gog.cmd`. |

You can also run the following in PowerShell from the project directory. Choose the command for your edition.

```powershell
.\steam.cmd
.\gog.cmd "D:\GOG Games\Simon the Sorcerer 3D"
```

Use `.\steam.cmd --install-only` to prepare Steam without playing, `.\steam.cmd --status` to check detection, or `.\steam.cmd preview` to try 1920 × 1080 for one session. If Steam lives in a custom library, set `$env:SIMON_STEAM_APPS = 'D:\SteamLibrary\steamapps'` before running the launcher.

Windows runs the patched copy directly with DirectDraw. Display modes depend on your driver. The Windows launchers have been tested using Windows Python under Wine. Testing on a native Windows PC is still pending.

## Linux

For Steam, install a compatible Proton version and its Steam Linux Runtime. Launching the original once through Steam is a convenient way to set these up. The launcher can fall back to Wine. For GOG, install Wine with support for 32-bit Windows games. If you downloaded a ZIP, run `chmod +x ./*.sh` in the extracted directory first.

**Steam** uses the installed language and prefers Proton with built-in DirectDraw.

```sh
./steam.sh
```

**GOG** uses Wine. Supply the original folder once, then use `./gog.sh` on its own.

```sh
./gog.sh "/path/to/Simon the Sorcerer 3D"
```

An English offline GOG installer can also be extracted into an empty directory with `innoextract`. Pass the extracted folder containing `Simon3D.exe` to `gog.sh`.

| Task | Command |
| --- | --- |
| Check the Steam language, renderer and runtime | `./steam.sh --status` |
| Prepare Steam without launching | `./steam.sh --install-only` |
| Try 1080p once | `./steam.sh preview` |
| Show FPS and limit this session to 60 | `./steam.sh --fps --fps-limit 60` |
| Try Vulkan through D7VK with a 32-bit Vulkan driver | `./steam.sh --d7vk` |
| Use Wine's built-in renderer for GOG | `./gog.sh --builtin` |

If Steam detection fails, set `SIMON_STEAM_HOME` to the Steam client folder or `SIMON_STEAM_APPS` to the library's `steamapps` folder. Use `./steam.sh --proton` to require Proton explicitly.

## General improvements

| Area | Changes |
| --- | --- |
| Display | 1280 × 720 by default, HD and ultrawide presets up to 5120 × 2160, a wider 3D view, a proportionally scaled HUD, full-screen option, FPS counter and 30, 45, 60, 100, 230 or unlimited FPS. |
| Rendering | Wider camera coverage through scene changes, including indoor cutscenes. The game selects a higher-precision depth buffer if the driver supports it. |
| Movement | Camera-relative keyboard and controller movement, optional tank controls, a gentle right-stick look around the shoulder camera and sprinting with all three input methods. Click a wall to approach its base or an object to face it. |
| Interaction | Point-and-click paths around obstacles, a compact action menu and controller-specific hints. The travel maps keep their proportions and show the destination on a dark strip. |
| Menus | Faster fades, persistent main menu, integrated Settings, an inventory and save book with four tabs, and a close button. Quit from the book exits the game. The launcher can open your saves on startup. |
| Dialogue | Larger subtitles with adjustable backgrounds, clickable responses, a recent dialogue history including skipped lines, and a hold-to-skip indicator. The original introductions play by default. |
| Loading | Panoramic title art and six localized chapter pages. The minimum display time is 500 ms. Short audio plays the final two notes once at startup. Chapter-only, silent and original audio modes are also available. |
| Artwork | Redrawn menu lettering, wizard-hat pointer, HUD and book. Higher-resolution textures for Simon's expressions and clothes, the entrance gate, hedges, pyramid, church, ravine and mountain backdrop. |
| Credits | Centered credits include the fan project and the original Spanish translation. |

**To turn off the enhanced 3D textures**, open **Settings → HD textures**, choose **Off**, close the book and restart. This restores the original surfaces while keeping your resolution, HUD, menus and subtitles. An asterisk marks every option that needs a restart.

![The English options book with the HD textures switch](mods/previews/book.jpg)

## Improvements by chapter

### Chapter One

- **Arrival.** A new localized loading illustration keeps the action in the original 4∶3 area, extending the surroundings to 21∶9.
- **Chamber of Rebirth.** Higher-resolution altar carving, walls and door frame. Mouse paths can go around the altar, approach the lever and continue through the doorway beyond the camera change.
- **Boulder chase.** The boulder falls as before and then rolls **20% more slowly**, giving roughly ten seconds along the full route. You can keep running through the camera cut.
- **Eye room.** The camera recovers after death or reloading a save. Movement follows the moving view, and clicks account for the camera's zoom and the doorway threshold.

| [Chapter One](mods/previews/chapter-one.jpg) | [The temple](mods/previews/temple.jpg) |
| --- | --- |
| ![Chapter One loading page](mods/previews/chapter-one.jpg) | ![Carved altar and temple walls](mods/previews/temple.jpg) |

### Chapter Two

- **Tree of Life.** New floor, side walls, stone trim and closely spaced steps around the temple.
- **Village.** Reworked doors, windows, hut walls and nameplates. The view inside Judas's hut now fills a widescreen display.
- **Forest.** More legible signposts follow the installed language. The gnomish clue stays in its own script. Higher precision reduces flicker where the waterfall meets the rocks.
- **Telephone boxes.** A new map keeps the volcano and butterfly easy to recognize. Select a destination with the mouse, arrow keys or controller. The blue marker travels across the same map.
- **Chakara.** Simon holds it in view while aiming, including after each throw.

| [Forest travel map](mods/previews/forest-map.jpg) | [Tree of Life](mods/previews/tree.jpg) |
| --- | --- |
| ![Travel destinations in the forest](mods/previews/forest-map.jpg) | ![Stonework and steps near the tree](mods/previews/tree.jpg) |

### Chapters Three through Six

Each chapter has a new panoramic loading page in the installed language. The city also has a redrawn travel map. The later chapter illustrations have been checked in the game using test loads. Full playthrough testing is still pending.

## Controls

| Action | Keyboard | Mouse or controller |
| --- | --- | --- |
| Show or hide the title menu | Enter or Esc | Click or use the bottom face button to show, Back to hide |
| Move | Arrow keys | Left stick, D-pad or left-click to run. Double-click to walk. |
| Sprint | Caps Lock | Middle-click the destination or click the right stick to toggle |
| Interact | Enter, X or Alt | Right-click or hold the left button for Action, Examine and Use when holding an item |
| Look or crouch | Tab or Z | Right-click the eye frame. On a controller hold LT to look or click the left stick to crouch. |
| Throw the Chakara | Alt to aim, arrows, Enter | Use it, move the pointer to the edges to aim, click to throw and right-click to finish |
| Inventory | Space | Click the hand frame or press the top face button |
| Change item | C or Shift+C | Scroll over the hand frame or press LB or RB |
| Save, load or quit | Esc | Open the book's Saves tab or press Start on a controller |
| Dialogue history | H | Hold the middle button during play, middle-click during dialogue or select History in the book |
| Settings | F2 | Click Settings on the title screen or Options in the book |
| Advance speech | Tap Enter | Tap the left button or the bottom face button |
| Skip a scene | Hold Enter | Hold the same button until the ring fills |

The game uses XInput. If a controller reports a generic identity, select a button layout in Options. **Run on single click** exchanges the two mouse speeds. See the [full control guide](mods/README.md#controls) for item combinations, camera movement and more.

## Updating and saves

- Close the game and back up your private `Game` folder before updating this work in progress. Pull the latest changes or extract a new ZIP over the project files. Use the same launcher again.
- Look under `Simon the Sorcerer 3D Remastered/versions/<edition>/Game`. The folder is `es` for Spanish Steam, `en` for English Steam and `gog` for GOG. A language change creates or reuses its own copy. The launcher keeps existing saves separate from Steam Cloud.
- A backup of your saves needs `Data/SaveGames.txt` and **both** `Data/SimonSaveGameN.sim` and `Data/SimonSaveGameN.esd` for each slot. `Remastered.json` contains your settings. Cross-language save compatibility is unverified.
- If an executable or existing copy is unrecognized, the installer stops. Check the original installation and keep the old private folder backed up before preparing another one. To uninstall, save your backups elsewhere and remove the private copy and this project.

## Project status and credits

Development has focused on Steam build 6585067 in Spanish and GOG offline build 21971 in English. Menus and chapter artwork cover English, German, French, Italian, Spanish, Polish and Russian. Speech and scripts come from the installed edition. Other depots still need in-game testing. Some obstructed paths may need a second click.

See the [numbered mod list, performance tests and build instructions](mods/README.md) and [artwork notes](mods/recursos/plus/Art.md). Please include your edition, language, chapter, resolution and steps to reproduce in [bug reports](https://github.com/gentakojima/simon-the-sorcerer-3d-remastered/issues).

Remastered by **Jorge Suárez de Lis**, with help from **GPT Astra 6.3**. Original Spanish translation by **Robotnick**.

This independent project requires a copy of the game. It includes patching tools, compiled mod helpers, derivative artwork, edited loading clips and screenshots. Game executables, original data archives and saves are excluded. [D7VK 2.5](https://github.com/WinterSnowfall/d7vk) is included under its [own license](mods/recursos/d7vk-2.5/LICENSE). All game rights belong to their respective owners.
