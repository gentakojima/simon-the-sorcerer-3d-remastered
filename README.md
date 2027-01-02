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
| Play in a 1920 × 1200 window for one session | `./steam.sh --windowed 1920x1200` |
| Show FPS and limit this session to 60 | `./steam.sh --fps --fps-limit 60` |
| Try Vulkan through D7VK with a 32-bit Vulkan driver | `./steam.sh --d7vk` |
| Use Wine's built-in renderer for GOG | `./gog.sh --builtin` |

If Steam detection fails, set `SIMON_STEAM_HOME` to the Steam client folder or `SIMON_STEAM_APPS` to the library's `steamapps` folder. Use `./steam.sh --proton` to require Proton explicitly.

## General improvements

The gameplay clips were recorded at 1280 × 720 (16∶9). Each pair starts from the same save. Click a clip to see it at full size.

### Widescreen and rendering

- **Widescreen support** expands the 3D view to 16∶10, 16∶9 and 21∶9. The menus, book, HUD, subtitles, credits and loading screens adapt to the selected aspect ratio.
- **Resolution presets** include 1280 × 720, 3840 × 2400 on 16∶10 laptops and 5120 × 2160 on ultrawide displays.
- **Full screen** follows the primary monitor. If the launcher cannot detect or support its resolution, it opens a window for that session and keeps your full-screen preference for the next launch.
- **Windowed play** lets you choose a rendering resolution and scales the picture to fit your desktop.
- **Proton support** lets the Linux Steam launcher start the game with the installed Steam runtime. It selects the active language automatically.
- **Optional Vulkan rendering** is available through D7VK on Linux. Use `--d7vk` to try it for one session.
- **Higher depth precision** reduces flicker between overlapping surfaces throughout the game on supported graphics drivers.
- **Frame rate control** lets you cap the game at 30, 45, 60, 100 or 230 FPS, or leave it uncapped. You can change the limit during play.
- **Show FPS** displays the current frame rate during play.

### Movement and controls

- **Automatic input switching** lets you move between mouse, keyboard and controller during play. Pick up a controller or move the mouse to use it.
- **Camera-relative movement** makes Simon follow the direction you press on screen. Hold a direction through a fixed camera cut to keep moving along the same path. Release it or change direction to use the new view.
- **Tank controls** apply automatically while Simon is crouching. Left and right turn him in place. Up and down move him forward and backward. Choose **Options → Movement → Tank** to use them while standing too.
- **Wall sliding** guides Simon along walls and railings when you approach at an angle with the keyboard or a controller.
- **Faster running** lets Simon cover ground 50% faster with the keyboard, mouse, D-pad or a fully tilted stick. Walking and crawling keep their original speeds.
- **Sprint** reaches 60% above the original sprint speed. Use Caps Lock on a keyboard, middle-click a destination with the mouse or press the left stick on a controller. Simon slows down as he approaches a mouse destination.
- **On-screen prompts** follow the device you last used. New movement shortcuts appear as Simon learns them. The prompts disappear during conversations and scripted scenes.
- **Chakara aiming** keeps Simon's hand and the Chakara in view. The sight turns gold and gains four ticks when you aim at a target within reach.

![The white sight turns gold over a peach. Simon throws the Chakara and the peach falls from the tree.](mods/previews/chakara.gif)

### Point-and-click controls · Experimental

- **Click to move** sends Simon to the spot you choose. He runs on a single click and walks on a double-click by default. You can swap the two in Options.
- **Pathfinding** guides Simon around obstacles such as the altar in the first room and through open doorways.

| Pathfinding off | Pathfinding on |
| --- | --- |
| ![Simon heads straight for the click and gets stuck at the altar](mods/previews/pathfinding-off.gif) | ![Simon goes around the altar to reach the same spot](mods/previews/pathfinding-on.gif) |

- **Smoother turns** let Simon round corners without stopping at each bend.
- **Object previews** let you explore a scene with the mouse, as in a classic point-and-click adventure. The hat lights up over interactive objects, and the eye in the top-right corner shows what you're pointing at. With a keyboard or controller, it follows Simon's gaze.
- **Click to interact** works from across the room. Simon walks within reach, faces the object and performs its default action. Click elsewhere to cancel.
- **Contextual actions** let you choose how to interact. Hold the left mouse button over an object, drag to an action and release.

![The hat lights up and the eye previews each object. Simon walks over and pulls the lever after the player selects Action.](mods/previews/point-and-click.gif)

- **Wall targeting** lets you click a wall to approach the floor beneath it.
- **Mouse camera** lets you drag with the right button to look around outdoors, even while Simon follows a route.
- **First-person view** hides the pointer and follows the mouse as you look around or aim the Chakara. When crouching, drag with the right button to turn and look up or down. Release to point and click from that angle. Middle-click to stand up.
- **HUD shortcuts** let you click the eye to examine a nearby target, click the hand to open Inventory or right-click the hand to use an item. Scroll over either frame to cycle through targets or items.

### Controller support · Experimental

- **Gamepad input** works through XInput. Button prompts use the detected controller layout. You can choose Xbox, PlayStation, Nintendo or generic labels manually.
- **Instant steering** lets you reverse direction in a single step with the left stick or D-pad while using camera-relative movement.

| Original collision response | Instant steering and wall sliding |
| --- | --- |
| ![Simon turns slowly and stops against the railing](mods/previews/steering-off.gif) | ![Holding the same direction sends Simon along the railing and down the stairs](mods/previews/steering-on.gif) |

- **Analog speed** lets you ease from a walk into a run by tilting the stick further. Hold the right trigger to walk.
- **Independent outdoor camera** lets you move Simon with the left stick and turn the camera with the right, even while walking. Choose **Camera relative** to use it in the temple grounds and the open world.

Watch the original automatic camera swing around when Simon changes direction. The circles show the stick inputs for movement (L) and camera control (R).

| Classic camera | Right-stick camera |
| --- | --- |
| ![The automatic camera swings behind Simon each time he reverses, briefly passing through him](mods/previews/camera-auto.gif) | ![Simon turns towards the viewer, then walks while the player rotates the camera a full 360 degrees with the right stick](mods/previews/camera-manual.gif) |

- **First-person look** uses the left trigger. Move the right stick to look around while holding it.
- **Stick buttons** put the sprint toggle on the left stick and crouch or stand on the right.

### The Fairy Godmother

Press **G**, hold **RT** and tap **View** on a controller (**R2 + Create/Share** on PlayStation), or hold the left mouse button and choose **Call the Fairy Godmother**. Her new guidance and puzzle hints currently cover **Chapter Two**.

- **[Guided journeys](mods/README.md#forest-guide)** let you follow the fairy through both halves of the forest. She flies ahead and Simon runs after her. The destinations change as you explore and solve puzzles. You can always ask for the nearest reachable telephone box in your part of the forest. Click, press a key or move a stick to take over.

![The player chooses the nearest telephone box. Simon follows the fairy out of Acre Gap and stops facing the booth.](mods/previews/fairy-guide.gif)

- **Exploration tips** give you a direction without naming what you’ll find there. Ask **Where could I go now?** for a suggestion, then choose **Take me there** to follow her.
- **[Puzzle hints](mods/README.md#objectives-and-puzzle-hints)** start with what Simon has already discovered. Ask **What should I do now?** and pick a subject for a clue. You can ask for the exact next step or have the fairy lead you there. She checks your inventory and progress, even when you tackle puzzles out of order.

![The fairy gives Simon a clue about entering the contest at Acre Gap. He can ask for the next step or follow her there.](mods/previews/fairy-hint.jpg)

### Fast travel

- **Redrawn travel maps** make it easier to find and select destinations in the forest and city with a mouse, keyboard or controller.
- **Faster telephone travel** shortens the animations at both ends of each trip.

| Faster telephone travel | [Choosing a destination](mods/previews/forest-map.jpg) |
| --- | --- |
| ![Simon enters the telephone box, spins, disappears and arrives at the other end](mods/previews/telephone.gif) | ![Moving between destinations on the redrawn forest map](mods/previews/travel-map.gif) |

### Menus and the book

- **Faster menu fades** shorten the wait when you open the title menu or select an entry.
- **The title menu** stays open until you choose an entry or dismiss it. Settings opens the book's Options tab.
- **A redesigned book** brings Inventory, Saves, History and Options together in four tabs.
- **The in-game control guide** explains each action on separate Mouse, Keyboard and Controller tabs. Open **Options → Control guide** to review what Simon has learned in the current save. The instructions reflect your movement settings and button layout.
- **[Redrawn inventory icons](mods/recursos/plus/Art.md#inventory-icons)** make it easier to tell similar items apart. You can see which cans are open and which jars hold each species of butterfly, both in the book and in Simon’s hand.
- **New items** fly from Simon to the inventory frame, which lights up as they arrive. If you collect several items at once, their icons appear one after another.
- **Drag and drop** one inventory item onto another to combine them. If Simon is already holding the first item, right-click the second.
- **Combination results** show the original pair above the items they produced. Green check marks identify each new item in the inventory.
- **Book shortcuts** open Inventory with Space or take you straight to Saves with Esc.
- **In-game settings** mark changes that require a restart with an asterisk. Close the book to save your choices.
- **On launch** lets you start at the main menu or go straight to Saves when you have a saved game.
- **Quit** in the book closes the game after confirmation.

| [Book options](mods/previews/book.jpg) | [Control guide](mods/previews/control-guide.jpg) |
| --- | --- |
| ![The control guide at the top of Controls & game](mods/previews/book.jpg) | ![The Controller tab explains movement and shows the buttons for interacting, examining and using an item](mods/previews/control-guide.jpg) |

### Dialogue and cutscenes

- **Opening recap** retells the first two adventures in sharper yellow lettering in the installed language. On wide screens, the camera stays close to the stars until it pulls back to reveal the painting.
- **Sordid’s awakening** begins in darkness. As Runt finishes speaking, a flash runs across the robot’s eyes and they light up just before he moves.
- **The temple ceremony** cuts about 24 seconds of repeated chanting, camera travel and lightning. A new overhead shot follows the soul down to Simon. The remaining dialogue and animation play at their original speed.
- **Rain and magic** take the camera angle into account. Raindrops appear shorter when seen from overhead, and transparent edges on the sparks and rain no longer cut holes in the flames or the soul jar.
- **[Smoother camera motion](mods/README.md#camera-motion)** gives scripted shots gentler starts, turns and stops, from the title flyby to the ending. The same easing applies when the camera glides between views during play.
- **Subtitles** use larger text on a full-width translucent background. You can change the size and background or turn subtitles off.
- **Dialogue choices** use your subtitle size and background settings. Click a reply to select it.
- **Dialogue history** keeps the last 200 lines from the current session, including lines you skipped. Open History in the book or press H.
- **Revised Spanish translation** restores missing clues and adapts English wordplay to Spanish, from the fairground demons’ misunderstandings to the names Simon gives at the Gnome Firing Contest. Conversations, hints, inventory descriptions and travel maps use consistent terminology.
- **Tap to advance** moves past one line of speech.
- **Hold to skip** advances to the next choice or playable section once the ring fills.

### Loading

- **Short loading audio** reduces the theme to its last two notes. It's the default for new players.
- **Loading audio options** also let you play a longer excerpt at chapter starts, use the full theme, hear the glass effect alone or choose silence.

## Reworked artwork

Replacement artwork is being added in groups as development progresses. The [artwork notes](mods/recursos/plus/Art.md) list the individual assets and include [in-game views of the temple and opening flyby](mods/recursos/plus/Art.md#temple-walls-and-opening-scenery).

| Group | Reworked so far |
| --- | --- |
| Loading illustrations | The title screen and all six chapter pages have panoramic artwork with the main scene kept in the original 4∶3 area. Chapter titles follow the installed language. |
| Interface | The main menu lettering, four-tab book, wizard-hat pointer and HUD frames and digits have been redrawn for higher resolutions. |
| Inventory | Every collectible has a 256 × 256 icon. Magazine covers, packaging, letters and other inscriptions follow the installed language. |
| [World icons](mods/recursos/plus/Art.md#world-icons) | Redrawn portraits and objects appear when you point at something or Simon looks at it. Signs and notices use the installed language, while puzzle clues keep their original runes. |
| Maps | New illustrations cover the forest and city telephone networks. |
| Simon | Higher-resolution faces cover his expressions and blinks. His clothes, hat, hair and shoes have also been redrawn. |
| Opening flyby | The entrance gate carries the Remastered logo. The [pyramid steps](mods/previews/pyramid.jpg) match those at the Temple Grounds. The camera passes through restored arches and flies over the warrior's stone circle and the pillars of the rope bridge. Other work covers the hedges, church, ravine and mountains. |
| [Sordid’s tower](mods/recursos/plus/Art.md#opening-cinematics) | The portrait, banners, candles, machinery and Sordid’s armour have new artwork. Runt has a redrawn costume and ten facial expressions. |
| [Temple ceremony](mods/recursos/plus/Art.md#opening-cinematics) | The opening scene uses the restored pyramid steps, rooftop and bell. New faces, costumes and props bring out the characters’ expressions in close-ups. |
| [Fairy Godmother](mods/recursos/plus/Art.md#fairy-godmother) | Sixteen redrawn expressions animate her speech and reactions. Her hair, dress, wings, trainers and wand have new textures both in the temple and when she guides Simon through the forest. |
| Animated fire | Redrawn candle flames and fire retain their original animation timing in the opening, the menu flyby and other locations that use the same flames. |
| Temple interiors | The Chamber of Rebirth has a new floor, carved altar and doorway. Restored stonework continues through the corridors, stairs and other chambers, including the floor mosaics and carved wall panels. Torchlight flickers across the four carved pillars in the Chamber of Faith. |
| [Temple Grounds](mods/recursos/plus/Art.md#temple-grounds) | Restored stonework covers the walls, paving and steps around the Tree of Life. The High Priest wears the robes from the opening ceremony, seated on a carved throne above a turquoise mosaic. Calypso’s letter follows the installed language. Carved columns frame the arches below the pyramid. Closely spaced steps lead to the bell ringer and telescope at the summit. At [Tomb Trader](mods/recursos/plus/Art.md#tomb-trader), the shopkeeper, carved entrance, miniature pyramids, postcards and Choker Cola cans have new artwork. The shop sign, labels and till display follow the installed language. |
| Village and forest | Reworked hut façades include doors, windows and nameplates. The forest has new rock and waterfall textures. |
| [Landscape and vegetation](mods/recursos/plus/Art.md#landscape-and-vegetation) | Redrawn grass covers both halves of the forest and follows the worn paths through the Temple Grounds. The lane by the Acre Gap telephone box has new earthen banks and a leafy bush by the gate. Other work covers tree bark and canopies, flowering hedges, wheat fields and wetland plants. |
| [Acre Gap](mods/recursos/plus/Art.md#acre-gap) | New grass and patches of worn earth run from the telephone box through the entrance to the Gnome Firing Contest. The meadow blends into the striped lawn at the firing range. The contest has new fences, bunting, tents, prizes and a redrawn target. The invitation, banners and scoreboard use the installed language. The clerk chalks up the name Simon gives when he enters. |
| Signs and inscriptions | The wooden arrows, village welcome board and four temple chamber inscriptions support all seven game languages. |

**Planned artwork** will prioritize textures that look blurry in close-ups and surfaces that carry text, directions or clues. The plan is to translate readable in-world text into every language the game supports. Fictional writing that forms part of a puzzle, such as the gnomish sign, will keep its original script.

To use the original 3D textures, inventory icons and world icons, set **Settings → HD textures** to **Off** and restart. The new book, HUD frames and loading illustrations stay in place.

## Improvements by chapter

### Chapter One

- In the **Chamber of Rebirth**, one click on the open doorway takes Simon through to the next camera angle.
- In the **Chamber of Faith**, Simon walks along the invisible path when you click near it. You can click ahead without tracing each turn over the lava.
- At the **Life Pad**, click near the bottom or right edge of the view to head back into the corridor.
- On the **temple ramps**, click the floor near the bottom of the screen to keep walking towards the camera, uphill or downhill. At the blind bend, Simon follows the corridor around the corner so you can see where to go next.
- In the **boulder chase**, the boulder rolls **20% more slowly**, giving you more time to escape.
- After the chase, **click anywhere through the open doorway** to enter the Chamber of Faith. Simon stops on the landing before the lava, even if you click on the far wall.
- In the **eye room**, mouse clicks and camera-relative movement follow the view when Simon stands up behind a pillar, respawns or loads a save.
- **A visual cue for the eye puzzle** lets you play without sound. The room brightens as the eye opens and dims as it closes. Watch the floor when a pillar blocks your view.

![From Simon's crouched viewpoint, the stone floor brightens as the eye opens and darkens as it shuts](mods/previews/eye-puzzle.gif)

| [Chapter One](mods/previews/chapter-one.jpg) | [The temple](mods/previews/temple.jpg) |
| --- | --- |
| ![Chapter One loading page](mods/previews/chapter-one.jpg) | ![Carved altar and temple walls](mods/previews/temple.jpg) |

### Chapter Two

- Entering **Judas's hut** no longer leaves the sides of the room black or flickering on widescreen displays.
- Click the **High Priest** or the paving beside his throne to walk up the steps. His first greeting gives you a moment to see him lunge towards Simon before Simon jumps.
- At the **treasure hunter’s pit**, Simon can reach the metal detector with the Chakara from the rim more easily.
- **A visual signal for the metal detector** lets you search with the sound off. A jewel pulses with each beep, and more segments light up as you get closer to metal.

| [Tree of Life](mods/previews/tree.jpg) | [Forest signposts](mods/previews/signs.jpg) | [Gnome Firing Contest](mods/previews/contest-es.jpg) |
| --- | --- | --- |
| ![Stonework and steps near the tree](mods/previews/tree.jpg) | ![New lettering on the forest arrows](mods/previews/signs.jpg) | ![The contest notice at Acre Gap](mods/previews/contest-es.jpg) |

| [Temple Grounds](mods/previews/temple-arches.jpg) | [Tomb Trader](mods/previews/trader.jpg) | [Acre Gap](mods/previews/acre-gap.jpg) |
| --- | --- | --- |
| ![Steps and carved columns at the foot of the pyramid](mods/previews/temple-arches.jpg) | ![The shopkeeper with his souvenirs](mods/previews/trader.jpg) | ![The judge beside the redrawn scoreboard](mods/previews/acre-scores.jpg) |

### Chapters Three through Six

These chapters currently benefit from the [general improvements](#general-improvements). Work is focused on game-wide changes and specific fixes for Chapters One and Two. Full playthrough testing of the later chapters is still pending.

## Game ending

No fix for the game's final puzzle has been implemented yet.

## Controls

Press **F2** and **Enter** to open the control guide during play. Switch devices with Left and Right and turn pages with Up and Down or the mouse wheel. **Back** returns to Options.

| Action | Keyboard | Mouse or controller |
| --- | --- | --- |
| Show the title menu | Enter | Click or press the bottom face button |
| Hide the title menu | Esc | Press Start / Options |
| Move | Arrow keys | Tilt the left stick or use the D-pad. Left-click to run or double-click to walk. |
| Walk | Hold Shift | Tilt the stick gently or hold RT / R2 |
| Sprint | Caps Lock | Middle-click the destination or press the left stick (L3 / LS) to toggle |
| Interact | Enter, X or Alt | Click an object for its default action. Hold the left button to choose an action. |
| Orbit outdoors | — | Drag with the right mouse button or move the right stick in camera-relative mode |
| Look in first person | Hold Tab | Hold the left mouse button over the eye and choose Look. Move the mouse to look around and click to finish. On a controller, hold LT / L2. |
| Crouch or stand up | Z | Hold the left mouse button over the eye and choose Crouch. Middle-click to stand up. On a controller, press the right stick (R3 / RS). |
| Throw the Chakara | Alt to aim, arrows, Enter | Right-click the equipped Chakara in the hand frame, move the mouse to aim, click to throw and right-click to finish |
| Inventory | Space | Click the hand frame or press the top face button |
| Change item | C or Shift+C | Scroll over the hand frame or press LB or RB |
| Save, load or quit | Esc | Open the book's Saves tab or press Start / Options |
| Dialogue history | H | Hold the middle button during play, middle-click during dialogue or press View / Share on a controller |
| Settings | F2 | Click Settings on the title screen or Options in the book |
| Advance speech | Tap Enter | Tap the left button or the bottom face button |
| Skip a scene | Hold Enter | Hold the same button until the ring fills |

See the [full control guide](mods/README.md#controls) for item combinations, camera movement and more.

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
