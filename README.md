# Simon the Sorcerer 3D Remastered

**Work in progress · Unofficial fan mod for the Steam and GOG editions**

Play Simon 3D in widescreen with a mouse, a controller or the original keyboard controls. The launcher builds a separate, playable copy from **your installed game**. It leaves the original installation and its saves alone.

**Mouse and controller support are experimental.** Both still need improvement. There is also [no fix yet for the final puzzle](#game-ending).

![The Remastered title screen in ultrawide](mods/previews/loading.jpg)

[Windows](#windows) · [Linux](#linux) · [General improvements](#general-improvements) · [Artwork](#reworked-artwork) · [By chapter](#improvements-by-chapter) · [Game ending](#game-ending) · [Controls](#controls) · [Updating and saves](#updating-and-saves)

## Before you start

1. Install **Simon the Sorcerer 3D** from Steam or GOG. In Steam, select the language you want and let the download finish. Close the game.
2. [Download the project ZIP](https://github.com/gentakojima/simon-the-sorcerer-3d-remastered/archive/refs/heads/main.zip) and extract it, or clone this repository. Choose a short, writable path outside the game folder, such as `C:\Games\SimonRemastered`.
3. Install **Python 3.10 or later**. The launcher uses the standard library. The Windows game helpers are already built. Allow about **1.4 GB per edition or language** in addition to the download.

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

The gameplay clips below were recorded at 1280 × 720 (16∶9). Each comparison starts from the same save and repeats the same input. Click a clip to see it at full size.

### Widescreen and rendering

- **Widescreen support** expands the 3D view to 16∶9 and 21∶9. The menus, book, HUD, subtitles, credits and loading screens adapt to the selected aspect ratio.
- **Higher resolutions** start at 1280 × 720 by default. Presets go up to 5120 × 2160.
- **Full screen** is available in the book's Options tab.
- **Windowed play** keeps the selected rendering resolution and scales the picture to fit your desktop when needed. You can move the window using its title bar.
- **Proton support** lets the Linux Steam launcher start the game with the installed Steam runtime. It selects the active language automatically.
- **Optional Vulkan rendering** is available through D7VK on Linux. Use `--d7vk` to try it for one session.
- **Depth precision** improves on supported graphics drivers. This reduces flicker where surfaces overlap, especially around water and rocks.
- **Frame rate control** lets you cap the game at 30, 45, 60, 100 or 230 FPS, or leave it uncapped. You can change the limit during play.
- **An optional FPS counter** shows how the game runs on your system.

### Movement and controls

- **Camera-relative movement** makes Simon follow the direction you press on screen. Hold a direction through a fixed camera cut to keep moving along the same path. Release it or change direction to use the new view.
- **Classic tank controls** remain available under **Options → Movement**. While crouching, Simon always uses tank controls. Left and right turn him in place, and up and down move him forward and backward. Standing up restores your chosen mode.
- **Wall sliding** helps keyboard and controller players keep moving along walls and railings. In camera-relative mode Simon resumes the direction you are holding once the way is clear. On a head-on approach he brakes before impact.
- **Faster running** lets Simon cover ground 50% faster with the keyboard, mouse, D-pad or a fully tilted stick. Walking and crawling keep their original speeds.
- **Sprint** reaches 60% above the original sprint speed. Use Caps Lock on a keyboard, middle-click a destination with the mouse or press the left stick on a controller. Simon slows down as he approaches a mouse destination.
- **On-screen prompts** follow the device you last used. They disappear during conversations and scripted scenes.
- **Chakara aiming** keeps Simon's hand and the Chakara in view while you line up a shot. Move the mouse to aim and click to throw. His hand comes back into view so you can aim again. Right-click to leave aiming mode, even during a throw.

![Simon holds the Chakara in view, aims, throws it and gets ready for another shot](mods/previews/chakara.gif)

### Point-and-click controls · Experimental

Mouse controls still need work, especially in tight spaces and around doorways.

- **Click to move** sends Simon to the spot you choose. He runs on a single click and walks on a double-click by default. You can swap the two in Options.
- **Pathfinding** lets Simon plan a route around obstacles such as the altar in the first room. For open doors, he aims for a point beyond the threshold so he can keep moving through a camera change.

| Pathfinding off | Pathfinding on |
| --- | --- |
| ![Simon heads straight for the click and gets stuck at the altar](mods/previews/pathfinding-off.gif) | ![Simon goes around the altar to reach the same spot](mods/previews/pathfinding-on.gif) |

- **Smoother turns** let Simon walk or run around corners in one continuous movement. He starts turning before each bend and follows a tighter path when there is little room.
- **Object previews** let you explore a scene with the mouse, as in a classic point-and-click adventure. The hat lights up over interactive objects, and the eye in the top-right corner shows what you're pointing at. With a keyboard or controller, it follows Simon's gaze.
- **Click to interact** works from across the room. Simon finds a spot within reach, turns towards the object and performs its default action. If the object can only be examined, he examines it. Click elsewhere to cancel.
- **Contextual actions** appear when you hold the left button over a target. Drag to an action and release, or click a row. If Simon is already looking at a nearby object, you can also hold elsewhere to interact with it.

Watch the eye as the pointer moves from the altar to the gate, the fairy and the lever. Choosing **Action** on the lever sends Simon across the Chamber of Rebirth to pull it.

![The hat lights up and the eye previews each object. Simon walks over and pulls the lever after the player selects Action.](mods/previews/point-and-click.gif)

- **Wall targeting** takes the camera angle and zoom into account. Click a wall to approach the floor beneath it.
- **Mouse camera** lets you hold the right button and drag to look around the temple grounds and the open world. Release to keep that view. You can turn the camera while Simon follows a route.
- **First-person view** hides the pointer and follows the mouse as you look around or aim the Chakara. When crouching, drag with the right button to turn and look up or down. Release to point and click from that angle.
- **HUD shortcuts** let you examine Simon's nearby target from the eye or open Inventory from the hand. A quick right-click on the hand uses the selected item. You can start a camera drag over the hand without using it. Turn the wheel over either frame to cycle through available targets or items.

### Controller support · Experimental

Controller support still needs refinement, particularly around obstacles and transitions between camera types.

- **Gamepad input** works through XInput. Button prompts use the detected controller layout. You can choose Xbox, PlayStation, Nintendo or generic labels manually.
- **Instant steering** in third-person camera-relative mode turns Simon towards the left stick and starts him moving in the same step. You can reverse direction without waiting for him to turn in place.

| Original collision response | Instant steering and wall sliding |
| --- | --- |
| ![Simon turns slowly and stops against the railing](mods/previews/steering-off.gif) | ![Holding the same direction sends Simon along the railing and down the stairs](mods/previews/steering-on.gif) |

- **Analog speed** lets you ease from a walk into a run by tilting the stick further. Hold the right trigger to walk.
- **Independent outdoor camera** lets you orbit Simon with the right stick in the temple grounds and the open world when using camera-relative movement. The view stays where you leave it, even when Simon turns around. Fixed shots and scripted scenes keep their own cameras.

| Original automatic camera | Right-stick camera |
| --- | --- |
| ![The automatic camera swings around as Simon changes direction by the signpost](mods/previews/camera-auto.gif) | ![Simon turns independently and the player moves the camera with the right stick](mods/previews/camera-manual.gif) |

- **First-person look** uses the left trigger. Move the right stick to look around while holding it.
- **Stick buttons** put the sprint toggle on the left stick and crouch or stand on the right.

### Fast travel

- **Redrawn maps** of the forest and city use a rebuilt interface that makes destinations easier to find and select with a mouse, keyboard or controller. You can follow Simon's marker on the same map throughout the journey.
- **Shorter telephone box sequences** keep Simon's entrance, spin and disappearance. The exit animation is shorter too. Scene skipping is disabled during travel so the game can finish the trip safely.

| Faster telephone travel | [Choosing a destination](mods/previews/forest-map.jpg) |
| --- | --- |
| ![Simon enters the telephone box, spins, disappears and arrives at the other end](mods/previews/telephone.gif) | ![Moving between destinations on the redrawn forest map](mods/previews/travel-map.gif) |

### Menus and the book

- **Faster menu fades** shorten the wait when you open the title menu or select an entry.
- **The title menu** stays visible until you press Back or Esc. Settings opens the same options you can reach during play.
- **A new four-tab book** puts Inventory, Saves, History and Options together. Click the × in the top right to close it.
- **Book shortcuts** open Inventory with Space or take you straight to Saves with Esc.
- **In-game settings** mark changes that require a restart with an asterisk. Close the book to save your choices.
- **The launch preference** can take you straight to the Saves tab when a saved game is available.
- **Quit** in the book closes the game after confirmation.

![The English options book with the HD textures switch](mods/previews/book.jpg)

### Dialogue and cutscenes

- **Subtitles** use larger text on a full-width translucent background. You can change the size and background or turn subtitles off.
- **Dialogue choices** use the same text settings. Click anywhere on a reply to select it, including a wrapped line.
- **Dialogue history** keeps the last 200 lines from the current session, including lines you skipped. Open History in the book or press H.
- **Tap to advance** moves past one line of speech.
- **Hold to skip** fast-forwards to the next decision or playable section. A circular indicator appears after 300 ms and fills at 1.25 seconds. The original introductions play by default.

### Loading

- **Short loading audio** plays the last two notes of the theme by default. The opening screen plays the excerpt only once.
- **Other audio options** let you hear the theme at chapter starts, keep the original track, use the glass sound alone or choose silence.
- **Minimum display time** keeps each loading screen visible for at least half a second, even on a fast drive.

## Reworked artwork

Replacement artwork is being added in groups as development progresses. The [artwork notes](mods/recursos/plus/Art.md) list the individual assets and include [in-game views of the temple and opening flyby](mods/recursos/plus/Art.md#temple-walls-and-opening-scenery).

| Group | Reworked so far |
| --- | --- |
| Loading illustrations | The title screen and all six chapter pages have panoramic artwork with the main scene kept in the original 4∶3 area. Chapter titles follow the installed language. |
| Interface | The main menu lettering, four-tab book, wizard-hat pointer and HUD frames and digits have been redrawn for higher resolutions. |
| Maps | New illustrations cover the forest and city telephone networks. |
| Simon | Higher-resolution faces cover his expressions and blinks. His clothes, hat, hair and shoes have also been redrawn. |
| Opening flyby | The entrance gate carries the Remastered logo. The camera passes through restored arches and flies over the warrior's stone circle and the pillars of the rope bridge. Other work covers the hedges, pyramid, church, ravine and mountains. |
| Temple interiors | The Chamber of Rebirth has a new floor, carved altar and doorway. Restored stonework continues through the corridors, stairs and other chambers, including the floor mosaics and carved wall panels. |
| Temple grounds | Reworked stonework covers the exterior walls, paving and steps around the Tree of Life. |
| Village and forest | Reworked hut façades include doors, windows and nameplates. The forest has new rock and waterfall textures. |
| Signs and inscriptions | The wooden arrows, village welcome board, Gnome Firing Contest poster and four temple chamber inscriptions use the installed language. All seven languages are supported. |

**Planned artwork** will prioritize textures that look blurry in close-ups and surfaces that carry text, directions or clues. The plan is to translate readable in-world text into every language the game supports. Fictional writing that forms part of a puzzle, such as the gnomish sign, will keep its original script.

To use the original 3D textures, set **Settings → HD textures** to **Off** and restart. This keeps the new interface and loading illustrations in place.

## Improvements by chapter

### Chapter One

- In the **Chamber of Rebirth**, clicking the open doorway now takes Simon far enough into the corridor to trigger the next camera angle. He keeps moving through the doorway even if you click again before the camera switches.
- On the **temple ramps**, click the floor near the bottom of the screen to keep walking towards the camera, uphill or downhill. At the blind bend, Simon follows the corridor around the corner so you can see where to go next.
- In the **boulder chase**, the boulder falls as before and then rolls **20% more slowly**, giving roughly ten seconds along the full route. You can keep running through the camera cut.
- In the **eye room**, you can crawl behind a pillar and stand up without losing your bearings. Mouse clicks and camera-relative movement follow the new view when Simon stands up, returns to the rebirth pad or loads a save.
- **A visual cue for the eye puzzle** lets you play without sound. The room brightens as the eye opens and dims as it closes. You can watch the light on the floor even when Simon is crouching behind a pillar.

| [Chapter One](mods/previews/chapter-one.jpg) | [The temple](mods/previews/temple.jpg) |
| --- | --- |
| ![Chapter One loading page](mods/previews/chapter-one.jpg) | ![Carved altar and temple walls](mods/previews/temple.jpg) |

### Chapter Two

- Around the **Tree of Life**, the steps and stonework have been reworked.
- Entering **Judas's hut** refreshes the camera so the sides of the room remain visible on wide displays.
- The **forest signposts** use rounded medieval lettering. The welcome board at Acre Gap keeps its blackletter place name. The gnomish clue stays in its own script.
- The **Gnome Firing Contest poster** has been redrawn on parchment. The announcement for the fifth annual contest follows the installed language.
- At the **waterfall**, higher depth precision reduces flicker where the water meets the rocks.

| [Tree of Life](mods/previews/tree.jpg) | [Forest signposts](mods/previews/signs.jpg) | [Gnome Firing Contest](mods/previews/contest-es.jpg) |
| --- | --- | --- |
| ![Stonework and steps near the tree](mods/previews/tree.jpg) | ![New lettering on the forest arrows](mods/previews/signs.jpg) | ![The contest notice at Acre Gap](mods/previews/contest-es.jpg) |

### Chapters Three through Six

So far, Chapters Three through Six have only received the [general improvements](#general-improvements) described above. Development currently focuses on changes that benefit the whole game and on specific fixes for Chapters One and Two. Full playthrough testing of the later chapters is still pending.

## Game ending

No fix for the game's final puzzle has been implemented yet.

## Controls

| Action | Keyboard | Mouse or controller |
| --- | --- | --- |
| Show or hide the title menu | Enter or Esc | Click or use the bottom face button to show, Back to hide |
| Move | Arrow keys | Tilt the left stick or use the D-pad. Left-click to run or double-click to walk. |
| Walk | Hold Shift | Tilt the stick gently or hold RT / R2 |
| Sprint | Caps Lock | Middle-click the destination or press the left stick (L3 / LS) to toggle |
| Interact | Enter, X or Alt | Click an object for its default action. Hold the left button to choose an action. |
| Orbit outdoors | — | Drag with the right mouse button or move the right stick in camera-relative mode |
| Look in first person | Hold Tab | Hold the left mouse button over the eye and choose Look. Move the mouse to look around and click to finish. On a controller, hold LT / L2. |
| Crouch or stand up | Z | Hold the left mouse button over the eye and choose Crouch. Hold again to stand. On a controller, press the right stick (R3 / RS). |
| Throw the Chakara | Alt to aim, arrows, Enter | Right-click the equipped Chakara in the hand frame, move the mouse to aim, click to throw and right-click to finish |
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
- Each copy of this project has its own save folder. If your slots look empty after moving to another checkout, run `./steam.sh --status` or `.\steam.cmd --status` in each project and compare the reported paths. With the game closed, you can copy the save index and all matching pairs into an empty copy of the same edition and language. Back up both folders first. Replacing an index that already lists saves can hide them.
- If an executable or existing copy is unrecognized, the installer stops. Check the original installation and keep the old private folder backed up before preparing another one. To uninstall, save your backups elsewhere and remove the private copy and this project.

## Project status and credits

The remaster targets all seven languages supported by the game. Menus and chapter artwork cover English, German, French, Italian, Spanish, Polish and Russian. Speech and scripts come from the installed edition. In-game testing so far covers Steam build 6585067 in Spanish and GOG offline build 21971 in English. Other depots still need testing. Some obstructed paths may need a second click.

See the [numbered mod list, performance tests and build instructions](mods/README.md) and [artwork notes](mods/recursos/plus/Art.md). Please include your edition, language, chapter, resolution and steps to reproduce in [bug reports](https://github.com/gentakojima/simon-the-sorcerer-3d-remastered/issues).

Remastered by **Jorge Suárez de Lis**, with help from **GPT Astra 6.3**.

This independent project requires a copy of the game. It includes patching tools, compiled mod helpers, derivative artwork, edited loading clips and screenshots. Game executables, original data archives and saves are excluded. [D7VK 2.5](https://github.com/WinterSnowfall/d7vk) is included under its [own license](mods/recursos/d7vk-2.5/LICENSE). All game rights belong to their respective owners.
