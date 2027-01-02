# Simon the Sorcerer 3D Remastered · Mod reference

This work in progress keeps the original mod numbers for compatibility. Start with the
[installation guide for Windows and Linux](../README.md). These notes
cover the controls, individual switches, local tests and asset builds.

## Play the Steam edition on Linux

Open a terminal in the project directory and run `./steam.sh`. The shortcut
checks which language Steam has finished installing for app 1417950. It launches
a private Remastered copy with Steam's Proton and the matching Steam Linux
Runtime. A working Steam installation of Simon 3D is required for this path.

| What you want | Command from the project directory |
| --- | --- |
| Play at the saved resolution | `./steam.sh` |
| Require Proton and display the frame rate | `./steam.sh --proton --fps` |
| Try a 100 FPS limit for one session | `./steam.sh --fps --fps-limit 100` |
| Measure uncapped performance | `./steam.sh --benchmark --fps-limit unlimited` |
| Try a 1920 × 1080 window for this session | `./steam.sh preview` |
| Use the saved window size for one session | `./steam.sh --windowed` |
| Try a 16∶10 window for one session | `./steam.sh --windowed 1920x1200` |
| Show the selected language, runtime, renderer and location | `./steam.sh --status` |
| Prepare the current language without playing | `python3 -B mods/steam.py install` |
| Compare renderers on the same save | `./steam.sh --proton --builtin --benchmark` and `./steam.sh --proton --d7vk --benchmark` |
| Try system Wine with its built-in renderer | `./steam.sh --wine --builtin` |
| Play without the controller helper once | `SIMON_MANDO=0 ./steam.sh` |

Use `./gog.sh "/path/to/Simon the Sorcerer 3D"` to create the English GOG
copy, then use `./gog.sh`. The private folder is `versions/gog/Game` under
`Simon the Sorcerer 3D Remastered`. Use `./steam.sh preview --gog` for a single
1080p session with this copy. Open **Settings** on the main menu or press
**F2** to change options in either edition.

Full screen follows the primary monitor at launch, including 3840 × 2400
laptop panels. If detection fails or the resolution is outside the supported
range, the launcher explains the problem and starts in a window at the saved
size. It tries full screen again next time. Use `--status` to check the
effective mode before launching. On Windows, `.\steam.cmd --windowed 1920x1200`
also overrides full screen for a single session.

Selecting a size in the book saves it and switches to a movable window on
restart. The first HD preset is 1280 × 720. The 16∶10 presets are 1280 × 800,
1440 × 900, 1680 × 1050, 1920 × 1200, 2560 × 1600 and 3840 × 2400.
The game renders at the selected resolution. If the window would exceed the
available desktop, the picture scales down to fit while keeping its proportions.
On Linux, the Remastered adapter uses the game's own window in both modes.
This keeps the mouse and keyboard responsive during right-button drags under
Proton and Wine.
Restart after a display change. The 3D camera expands horizontally. On
ultrawide displays the book stays in a centered 16∶9 area and the desk
extends to both edges. The title and all six chapters keep their main artwork
in a centered 4∶3 area, revealing more of the illustration up to 21∶9.
The installed language selects the chapter heading. The game still supplies
the loading progress. Mod 062 refreshes the camera's clipping planes on a
frustum change, including the cut to the interior of Judas's hut. Mod 077
selects a higher precision depth buffer when the renderer supports one.
The original format remains available on older hardware.

The upper-right currency, eye and hand frames stay square at every aspect
ratio. 037 loads three 512 × 512 frames and ten 128 × 128 digits from its own
directory. The engine supplies the animated count, item icons and fades.
Click the hand frame to open Inventory, right-click to use a held item or
scroll over it to cycle items. Click the eye to examine Simon's nearby
target. When two objects are available, use the wheel away from the hand to
switch focus. Hold the left button over the eye for Look and Crouch. While
crouching, middle-click to stand up or hold the left button over the eye again.

### Frame rate

Open Options with F2. **FPS limit** is directly below **Show FPS**. Choose
30, 45, 60 (default), 100, 230 or Unlimited. The two settings are independent.
The limit changes immediately and closing the book saves your selection.
To override the stored limit for one launch, pass `--fps-limit` followed by a
number from the list or `unlimited`. An explicit change in the book is still saved.

Mod 036 schedules DirectDraw flips using a high-resolution timer, leaving
the simulation clock alone. It asks for unsynchronized swaps where supported
and removes the old default D7VK cap. An explicit driver or compositor limit
can still apply. The actual frame rate depends on the scene and hardware.
At high resolutions the adapter copies small regions for the guide, skip
indicator, menu and dialogue so that blending does not require reading back
the entire display. If a surface cannot be used, it falls back to direct access.

On x86-64, mod 036 uses Proton's WoW64 mode when the installed Proton launcher
supports it and DirectDraw is selected. This runs the 32-bit game with the
host's 64-bit graphics libraries. On the tested Intel GPU this avoided sporadic
split locks in the 32-bit graphics path. The launcher leaves the Linux
split-lock policy and Steam installation alone. Check `proton_wow64` with
`./steam.sh --status`. To test the previous path once, use
`PROTON_USE_WOW64=0 ./steam.sh`. The optional D7VK and system Wine modes keep
their existing defaults.

### Languages and files

Change the language in Steam, wait for the download to finish, then launch
again. The installer uses the active installed depot and waits up to two minutes
if the Steam manifest describes a pending update. It verifies the executable
before patching a copy. A different or unrecognized build in an existing folder
is preserved. Keep your saved games backed up before changing builds.

The project has menu artwork, chapter pages, signs, posters and UI text for English,
German, French, Italian, Spanish, Polish and Russian. Voices and game scripts come from the installed
depot. Spanish Steam and English GOG were tested with game data. Other UI
layouts were exercised using local test data. Individual depots can differ in
their scripts, file names and checksums.

- Each language has its own `Simon the Sorcerer 3D Remastered/versions/<language>/Game`.
  Spanish uses `es`. Its `Data/SaveGames.txt` and `Data/SimonSaveGameN.sim` and
  `.esd` pairs belong together. Native and Steam Cloud saves are kept separate.
- A new language inherits the most recent display and control preferences.
- Proton uses `$XDG_DATA_HOME/simon3d-remastered/proton`. System Wine uses
  `$XDG_DATA_HOME/simon3d-remastered/wine` for Steam and
  `$XDG_DATA_HOME/simon3d-remastered-gog/wine` for GOG. The default data directory is
  `~/.local/share`. The launcher leaves Steam's own Proton prefix alone.
- For a custom Steam installation set `SIMON_STEAM_HOME` to the client directory
  and, if needed, `SIMON_STEAM_APPS` to the library's `steamapps` directory.
  The launcher checks the most recent Proton path for this game, then tries
  Experimental and installed numbered releases. It reads each tool's runtime
  requirement. If no matching pair is available, automatic mode uses Wine.
  `--proton` makes that situation an explicit error.
- The runtime prints its name, the Steam Linux Runtime and the renderer in the
  terminal. With Proton, `DirectDraw (built-in)` is the default even when the
  optional D7VK library is installed. `--builtin` and `--d7vk` select the
  renderer for one session. D7VK requires mod 002 and a 32-bit Vulkan driver.
  Wine uses D7VK when installed. `--classic` is an alias for `--builtin` on
  either Linux shortcut. Use `./gog.sh --builtin` to run the mod without Vulkan.

### Frame limit measurements

[Local runs with the limiter](fps-limits.csv) used Proton Experimental at
3440 × 1440, with the FPS counter and keyboard guide on in the temple
corridor facing the open doorway. Run `./steam.sh --proton --fps --benchmark --fps-limit 60`
with the desired limit. Load the same slot and leave the
camera still for at least seven seconds. The benchmark reports completed
DirectDraw flips, which can exceed the monitor's refresh rate.

| FPS limit | 30 | 45 | 60 | 100 | 230 | Unlimited |
| --- | ---: | ---: | ---: | ---: | ---: | ---: |
| Mean FPS with WoW64 | 30.0 | 44.6 | 59.8 | 99.9 | 226.3 | 486.1 |
| 95th percentile frame time (ms) | 33.5 | 22.4 | 16.8 | 10.2 | 4.8 | 2.7 |

Before enabling WoW64 the same save averaged 227.0 FPS on one launch at
a limit of 230 and 34.6 on another. The slower run coincided with split locks
reported by Linux. None were recorded during the six WoW64 runs. The CSV
includes the original trials for comparison. These are short local measurements
on an isolated Weston desktop. Frame rates will vary by scene and system.

### Renderer measurements before mod 036

The table shows mean frames per second on this machine's Intel integrated GPU
in an isolated, hardware-accelerated Weston/Xwayland session with Proton
Experimental. Keep the resolution and controller settings identical when
comparing the two runs. Lower frame times are better.

| Scene | Resolution | Proton DirectDraw | Proton + D7VK |
| --- | --- | ---: | ---: |
| Main menu | 1920 × 1080 | 39.6 | 14.7 |
| Temple, mouse and hints | 1920 × 1080 | 39.7 | 20.3 |
| Main menu | 3440 × 1440 | 39.7 | 9.2 |
| Temple, mouse and hints | 3440 × 1440 | 39.7 | 11.9 |

The [full comparison](renderer-benchmark.csv) includes frame counts, medians,
95th percentiles and controls with hints on and off. In the 3440 × 1440 temple
the 95th percentile with mouse and hints was 27.0 ms for DirectDraw and
97.2 ms for D7VK. The comparison used an instrumented build that cycled the
input and hint states for the same stationary scene. It timed completed
DirectDraw flips, excluding loads and transitions. FPS varies with the scene,
the compositor and other work on the system.

To repeat the test during normal play, run each command in the comparison row
above. Keep the main menu visible for about ten seconds, load the same save,
move the mouse once and spend at least ten seconds in the same room. Exit via
the book. The terminal prints the mean FPS and median and 95th percentile frame
times by scene, input and hint state. This option leaves the controls alone.
It skips loading, book browsing, inactive windows and short samples, trimming
450 ms at the start and 250 ms at the end of each continuous sample. Timing
files are temporary and contain only frame intervals and category numbers.

[Additional runs with the regular launcher](renderer-replays.csv) include a
slow first DirectDraw sample of 24.2 FPS with the mouse. Two repeats of the
same save reached 39.8 FPS with the mouse, compared with 15.4 for D7VK.
A second route started at the main menu, loaded the temple, approached the
grate and lever, chose a response and opened history. DirectDraw averaged
39.7 FPS during movement, 39.7 for replies and 39.8 during speech. D7VK
averaged 18.1, 13.0 and 17.1 FPS respectively. These samples are local
measurements and can differ on another desktop.

## Controls

Click, press Enter or use the bottom face button to reveal the main menu.
Press Esc or Start / Options to hide it. Select **Settings** to open the book.

Mouse, keyboard and controller input are available together. To review the
controls, open **Options → Control guide** at the top of **Controls & game**.
During play you can also press **F2**, then **Enter**. The camera moves to
a second book on the desk. Choose Mouse, Keyboard
or Controller to compare bindings on the same page. Use Left and Right to
change tabs and Up and Down or the wheel to turn pages. Click the arrow
on the seal or press Esc to return to the first book.

The title screen shows the basic controls. During play the guide checks
the current save each time it opens. Sprint, Look and Crouch appear after
their lessons. The Fairy Godmother shortcut appears from Chapter Two.
The Chakara and metal detector instructions appear while Simon carries
the corresponding item, including when it is in his hand.

| During play | Keyboard | Mouse | Controller |
| --- | --- | --- | --- |
| Move | Arrows | Click to run, double-click to walk by default | Left stick or D-pad |
| Walk at reduced speed | Hold Shift | Double-click by default | Hold RT or R2 |
| Sprint | Caps Lock | Middle-click the destination | Press the left stick (L3 / LS) to toggle |
| Orbit outdoors | — | Drag with the right button | Right stick in camera-relative mode |
| Action | Enter | Click an active object, or hold the left button to choose | Bottom face button |
| Examine | X | Click an examine-only object, choose Examine or click the eye for Simon's nearby target | Left face button |
| Use | Alt | Use in the panel or right-click the hand frame | Right face button |
| Cycle items | Shift+C or C | Scroll over the hand frame | LB or RB |
| Look around | Tab and arrows | Hold the left button over the eye, choose Look, move the mouse and click to finish | Hold LT or L2 and move a stick |
| Crouch or stand up | Z | Hold the left button over the eye, then choose Crouch. Middle-click to stand up | Press the right stick (R3 / RS) |
| Inventory | Space | Click the hand frame | Top face button |
| Saved games | Esc | Open Inventory and select Saves | Start or Options |
| Dialogue history | H | Hold the middle button during play or tap it during dialogue | View / Share |
| Call the Fairy Godmother | G | Hold the left button and choose Call the Fairy Godmother | Hold RT and tap View / Back, R2 + Create / Share or ZR + Minus |
| Settings | F2 | Options tab | Use the book tabs |

The original keyboard mapping appears on page 7 of the GOG manual.
The first XInput device is used. Release the controls after connecting or
returning to the game. The bottom-right guide follows the last input and uses
the reported controller identity. If the device appears as a generic pad,
select the layout in Options.

### Camera and movement

Choose **Movement** on the **Options** tab of the book.
**Camera relative** is the Remastered default. Press a direction to move
toward that side of the screen. On a camera cut, keep holding the same
direction to carry on along the original path. Release it or change the
stick angle by at least 22.5° to follow the new view. **Tank** restores
the original turn and forward/back controls.

While Simon is crouching, the arrow keys, left stick and D-pad always
use tank controls. Left and right turn him in place. Up crawls forward
and down backs up. Standing up restores the movement mode you selected
in the book. First-person look and Chakara aiming keep their own controls.

With mod 082 and camera-relative movement, use the right stick to orbit
Simon in the outdoor areas around the temple and in the open world.
The view keeps its heading when you release the stick. The left stick
follows the view as you pan. The camera moves closer and rises when an
obstacle blocks the view. Other playable shoulder shots retain the small
temporary pan from 069. Fixed shots, conversations and scripted cameras
keep their own framing. Hold the left trigger for first person.

With mod 083, the left stick and D-pad turn Simon instantly in
camera-relative mode. Tilt the stick gently to walk and further to run.
Hold the right trigger to walk. The D-pad retains digital speed control.

Mod 083 also increases the top speed for every input method. Keyboard,
mouse, D-pad and full stick input all reach 150% of the original running
speed and 160% of the original sprint speed. This works with both tank
and camera-relative controls. Simon slows down near mouse waypoints.
Walking, crawling and scripted movement retain their original speed limits.

Mod 085 helps with wall collisions on a keyboard or controller. Approach
a wall diagonally to follow its edge. Simon brakes on a head-on approach.
In camera-relative mode he resumes your original heading after the wall
ends. In tank mode he keeps facing along the wall until you turn.
Mouse routes use their own pathfinding.

L3 (LS on Xbox) toggles sprint for this session. R3 (RS on Xbox)
lets Simon crouch or stand up. A middle-click while crouched stands Simon up.
While standing, it starts a sprint and slows Simon down near the destination. Holding the
middle button for 430 ms opens History instead. These controls leave
the keyboard's Caps Lock state alone.

Mod 061 restores the moving camera near the eye on loading a save and
after a death at the third rebirth pad. The view looks down the corridor
toward the doorway. Mouse picking uses the view axes the engine renders.
Camera-relative movement follows those axes again when Simon stands up
or respawns, even if the camera is still panning.
Clicks account for the active zoom and extend through the open doorway.
As the camera moves, a high click over the entrance can still lead you
through it even if the ceiling behind Simon crosses the line of sight.

Mod 093 lets you follow the eye without sound. The light on the floor and
walls fades up and down with the eyelids, including when you crouch or
look away. The eye's timing, line of sight and sound cues are unchanged.
The effect works with both original and HD textures.

The temple boulder keeps its original fall. Mod 060 slows its roll by
20%, increasing the full path from 8.1 to about 10 seconds. Only the
boulder animation clock changes. The game still handles collision, the
end of the chase and the reset after a failed attempt. With camera-relative
movement you can keep running in the same direction through the cutscene.
Letting go during the cutscene resets the direction.

To restore the original speed, close the game and run
`python3 -B mods/remastered.py 060 revert`. Re-enable it with
`python3 -B mods/remastered.py 060 apply`. The setting works with existing
saves and takes effect on the next launch.

To compare the two speeds, start from the same save before the trap. Run
straight down the corridor and release the controls when the camera cuts.
Time from the return of control until impact. In a local Spanish Steam
test at 3440 × 1440 and 60 FPS this took about 2.1 seconds with 060 off
and 2.7 seconds with it on. The exact margin depends on where Simon stops.
The [timing test](test_boulder.c) checks the animation clock across all
fixed FPS presets and at a higher uncapped frame rate.

### Point and click

**Run on single click** starts enabled. Switch it off for single-click
walking and double-click running. A double-click changes speed only for
that destination. The guide follows the setting. The tip of the hat is
the click point, even when the rest of the cursor extends off the screen.

In the temple grounds and the open world, drag with the right button to
orbit Simon. The cursor returns to the start of the drag on release. The
camera stays where you leave it and can move during a walk. This works
with either movement setting. Fixed cameras and cutscenes keep their framing.

While crouching, drag with the right button to turn Simon and look up or
down. Release to click the ground or an object from the new angle. In
first person the cursor disappears and the view follows the mouse directly.
Click to finish looking, or release Tab if you used the keyboard to enter.

Point at an active object to light up the hat and show its icon directly
in the eye frame. The frame clears when the pointer leaves the object.
Keyboard and controller input restore Simon's own focus icons. Click to
perform **Action**, or **Examine** if that is the only available verb.
For example, clicking the carved altar examines it. Clicking the lever by
the gate pulls it. Hold the left button for 350 ms to choose a verb first.
The brass frame, eye and hand match the HUD. The Fairy Godmother appears
in her own portrait, and **Use** shows the item Simon is holding. Click a row or
drag to it and release. Right-click, click outside or use Esc to dismiss
the list. Holding over empty ground shows actions if Simon is looking at
a nearby target. From Chapter Two you can also [call the Fairy Godmother](#objectives-and-puzzle-hints)
without a target.

Simon walks into range, turns and checks the target before acting. He can
only act on the object you chose, even if he passes another on the way.
If a large character such as the temple golem blocks the usual approach,
Simon looks for a reachable spot within that character's interaction range.
He finishes the last step and waits for the game to confirm the target.
Click somewhere else or move with the keyboard or controller to cancel
the order. The game still controls availability, collision and story
triggers. Some objects only become active after a story event.

The game traces the click through the current camera to the visible floor,
wall or object. A small tolerance helps on narrow handles. A wall click looks
for walkable ground on the near side and an object click uses the game's own
interaction distance. A* starts with a 193 × 193 grid and adds up to 352
cells on each axis toward distant goals. The route follows clear segments
around obstacles. If a door or character blocks the route, the
game can retry up to three times. An unreachable point can lead to a nearby
reachable spot. Unregistered scenery and a completely hidden floor can still
require another click.

Mod 087 rounds bends before Simon begins moving. It checks each curve
against the same walls, floor heights and gaps used by the route planner.
The mouse looks ahead along the path and keeps the current stride through
the bend. Simon can still turn on the spot at the start or to face a
clicked object at the end. Use `python3 -B mods/remastered.py 087 revert`
to restore the previous turns.

With 038, click inside an open doorway to walk across its threshold. The
planner checks the height of walls at each grid cell, looks for a lintel,
two posts and enough connected floor on both sides, then aims past the
opening. A visible object takes priority. A closed door still needs its
normal interaction. In the starting chamber, 055 uses the camera triggers
on both sides of the open doorway to carry Simon clear of the threshold.
After the boulder chase, clicks through the open doorway take Simon onto
the landing in the Chamber of Faith. The far side of the lava becomes a
separate destination once the camera changes.

In the first temple corridor, 046 extends floor clicks near the edge of
the screen. The closer you click to the edge, the farther Simon tries
to go. Click lower on the screen to keep moving toward the camera on
the ramps. When the camera sits over a bend, Simon follows the turn if
there is only one clear way out. Repeating the click as the camera turns
keeps that route. Click nearer the center for precise positioning.
Walls, doors and interactive objects keep their usual behavior.

### Forest guide

In either outdoor half of the forest, hold the left mouse button and
choose **Call the Fairy Godmother**, or press **G**. On a controller,
hold the right trigger and tap **View** (Xbox), **Create** or **Share**
(PlayStation), **Minus** (Nintendo) or **Back** (generic). Release both
before choosing a destination. The fairy appears
with her original Chapter One animation. Ask for a guide to start a trip.
Choose a reply with the mouse or use the arrows and Enter.
You can also use the D-pad and the action button. Choose **Back** to
return to the first question.

In Chapter Two the list of destinations follows the puzzles Simon has
discovered and still needs to solve. **More places** cycles through the
list. The nearest reachable **telephone box** in your half of the
forest is available on every page. On later visits the fairy can still
take you to Acre Gap, Poliganis or a telephone box.

Ask **Where could I go now?** for a direction to explore. **Any other
ideas?** cycles through suggestions without giving away what you'll
find. Choose **Take me there** to start a trip.

Simon runs after the fairy, following the terrain through the tunnel
or along the cliff walkway when you need to cross the forest. If you're
already there, she'll let you know. Simon faces the destination on
arrival and waits for you to act.

Click, press a key or move a stick to take control again. The fairy
says goodbye and you can call her back. Her new lines are text only.
The **History** tab records her lines and Simon's chosen replies.

### Objectives and puzzle hints

In Chapter Two, press **G** or hold the left mouse button and choose
**Call the Fairy Godmother**. Once Simon has discovered a subject,
ask **What should I do now?** This also works inside buildings and
while crouching. Stand up outdoors in the forest to follow the fairy.

Pick an unfinished objective for a clue. **Tell me exactly what to do**
reveals the next step for that puzzle. **Back** returns to the same
page of objectives. **More objectives** cycles through the other pages.
When the next step involves a journey, you can choose **Take me there**
directly from the clue or the detailed answer. You can reread hints in
the book's **History** tab.

The fairy checks the current chapter, story events, money and inventory
each time you ask. Her advice covers the road to Poliganis, earning the
entry fee, the witch's cottage, the dwarf prince, catching a gnome,
the contest at Acre Gap and crossing the gorge. If you have already
used an ingredient or spent the specimen jar, she accounts for that
when suggesting what to do next.

Chapter One keeps its original tutorial. In Chapters Three through Six
the fairy explains that hints for those chapters are still unavailable.

### Telephone boxes and the Chakara

The travel maps read visible points, names and availability from the live
game. Hover a point to read its name. Click an available point to travel.
Arrow keys and the controller keep their original navigation. Tab,
Shift+Tab and the mouse wheel cycle through visible points. Enter or the
bottom face button confirms. Use Back, right-click, Esc or the right face
button to return to the current booth.

Mod 084 speeds up the animations when entering and leaving a telephone
box. To restore the longer sequences, run `python3 -B mods/remastered.py 084 revert`.

With the Chakara equipped, give the hand frame a quick right-click to
start aiming. A hold or camera drag over the hand leaves the item alone.
Move the mouse to aim, click to throw and right-click to leave. On the
keyboard, use the arrows to aim, Enter to throw and Alt to leave.

Mod 106 shows a small pale ring while you aim. It turns gold and gains
four ticks over a visible Chakara target within reach. Once the peach
falls, aiming at the empty branch shows the pale ring again.

In the carnival shooting gallery, move the mouse to aim and click to
throw. The ring marks the duck’s current position. Allow time for the
Chakara to reach it before it drops back behind the waves.

Mod 105 makes it easier to reach the metal detector with the Chakara
from the rim of the treasure hunter’s pit in Chapter Two. Other Chakara
puzzles keep their usual range.

### Metal detector

Select the detector and press **Alt**, right-click the hand frame or
press the right face button on a controller. Walk slowly and watch the
gauge at the top of the screen. The jewel pulses with each beep, even
with the sound off. More segments light up on both sides as you get
closer. If they start going dark, try walking in another direction.
The gauge disappears when Simon puts the detector away.

### Conversations and cutscenes

Tap the left button, Enter or the lower face button to advance one spoken
line. With 040, hold for 1.25 seconds to fast-forward until the next decision
or playable section. After 300 ms a gold ring appears next to **Skip** in
the selected language. Release before it fills to cancel the full-scene skip.
You can review skipped lines on the History tab of the book.

On the first trip outside the temple, holding skips the flyover and gives
Simon time to walk clear of the doorway. It also cuts the camera waits
during the pizza delivery sequence.

The default text is Large on a full-width translucent Dark strip. Text size
and background apply to subtitles and replies. Hover a row and click anywhere
on that reply, including wrapped lines. Turning subtitles off still leaves
choices available. History keeps the last 200 messages of this session, marks
skipped lines and excludes replies that were never spoken.

### One book with four tabs

Use Inventory, Saves, History and Options across the top. Only the selected
tab has a colored fill. Hovering underlines the option. Click the clasp at
the upper right or use Esc to close. Tab and Shift+Tab or the shoulder buttons
switch tabs. Arrows navigate and Enter confirms. The mouse wheel and Page Up
or Page Down turn pages. Tabs that require a playable scene are unavailable
during dialogue or on the title screen.

- **Inventory** shows a large preview of the highlighted item. Drag one item
  onto another to combine them. Release over empty space or press Esc during
  the drag to cancel. You can also click an item to hold it and right-click
  the second. The **Combine with** link still shows the item in Simon's hand.
  With the keyboard, press Enter to hold an item, highlight the second with
  the arrow keys and press X. The right page shows what the pair produced.
  Each new item gets a green check mark in the grid. If Simon comments on a
  pair, both items stay visible. Click or press Enter to skip his line.
- **Saves** lists all 42 slots in groups of six. Keep the suggested name or type
  your own. Overwriting, loading during play and quitting ask for confirmation.
  Quit returns to the desktop. On launch, the saved-games setting opens this tab
  only when a named slot has both files. It selects the most recent complete save.
- **History** opens on the latest spread. Use Older and Newer to browse
  the conversation.
- **Options** saves changes when you close the book. An asterisk marks each
  setting that requires a restart.

| When changes from the book take effect | Settings |
| --- | --- |
| During this session | Subtitles, text size, text background, Show FPS, FPS limit, control hints, button layout, Movement and Run on single click |
| On the next launch (`*`) | Resolution, full screen, HD textures, on launch and loading audio |

**HD textures** controls the 3D surface replacements in 047, 049, 050,
054, 057, 063–068, 071–076, 086, 088, 089, 094–099, 101, 104, 111 and 115, plus
the inventory and world icons in 108 and 112. Turning it off keeps each individual selection for the
next time you turn it on. HUD frames, menus, subtitles and loading illustrations
keep their own settings.

### Loading audio

**Short** is the default for new Remastered profiles. It plays the last
two notes of the loading theme, about 1.3 seconds. **Chapter start**
plays a longer excerpt at the start of each chapter. Choose **Silent**
to mute loading screens, **Original** for the full track or **Glass only**
for just the glass effect. Restart the game after changing this setting.

### Screenshots and gameplay clips

[Title](previews/loading.jpg) · [English menu](previews/menu-en.jpg) ·
[Chapter One](previews/chapter-one.jpg) · [Chapter One in Spanish](previews/chapter-one-es.jpg) ·
[Opening gate](previews/gate.jpg) · [Pyramid](previews/pyramid.jpg) ·
[Spanish menu](previews/menu-es.jpg) · [Options](previews/book.jpg) ·
[Inventory in a test save](previews/inventory.jpg) · [Saves](previews/saves.jpg) ·
[History](previews/history.jpg) · [Temple](previews/temple.jpg) ·
[Ultrawide HUD](previews/hud.jpg) · [Doorway](previews/door.jpg) ·
[Hold to skip in Spanish](previews/skip.jpg) · [English](previews/skip-en.jpg) ·
[Dialogue](previews/subtitles.jpg) · [Responses](previews/choices.jpg) ·
[Credits](previews/credits.jpg) · [Temple chase](previews/boulder.jpg) ·
[Tree of Life](previews/tree.jpg) · [Signs](previews/signs.jpg) · [Contest poster](previews/contest-es.jpg) ·
[Forest map](previews/forest-map.jpg) ·
[Mouse actions](previews/actions.jpg) · [Chakara](previews/chakara.gif) ·
[Automatic camera](previews/camera-auto.gif) · [Right-stick camera](previews/camera-manual.gif) ·
[Eye puzzle](previews/eye-puzzle.gif)

## Install, check or revert one mod

Close the game before changing installed mods. From the project root, run
`python3 -B mods/remastered.py --help` to list all numbers. The numbered
scripts also retain their original command names for automation.

```bash
python3 -B mods/remastered.py 008 apply --resolution 1920x1080
python3 -B mods/remastered.py 010 apply --layout auto
python3 -B mods/remastered.py 016 status
python3 -B mods/remastered.py 021 revert
python3 -B mods/remastered.py 021 apply
```

The numbered launcher defaults to the current private Steam copy if available.
Use `--game "./Simon the Sorcerer 3D Remastered/versions/gog/Game"` for GOG or
specify another private copy explicitly. On Windows use `py -3` in place of
`python3`. Mods 002 and 007 are Linux-specific. Number 013 is retired.
Use the in-game book for preferences on both platforms.

| Mod | Behavior |
| --- | --- |
| 001 | Allows empty command lines and still accepts `-snafu`. |
| 002 | Installs the 32-bit D7VK 2.5 Vulkan translation library. |
| 003 | Moves the original loading track into the backup folder. |
| 004 | Enables XInput with keyboard input still available. |
| 005 | Skips both opening sequences for new games. Add `--keep-temple` to keep the awakening. |
| 006 | Plays the short theme once per chapter and removes the glass effect. |
| 007 | Reads `settings.txt` for original modes and integrates the Remastered launcher. |
| 008 | Enables widescreen and high resolutions. |
| 009 | Uses the primary monitor's resolution in full screen. Turn it off to play in a window at the selected size. |
| 010 | Shows input hints. Layouts are `auto`, `xbox`, `playstation`, `nintendo` and `generic`. |
| 011 | Quits to the desktop after confirmation in the book. |
| 012 | Opens the load page on launch when complete saves exist. |
| 014 | Adds point-and-click movement and an action panel. |
| 015 | Accelerates the menu fades independently of the rest of the animation. |
| 016 | Shows full-width subtitles. Text size and opacity are shared with 021. |
| 017 | Provides the original Remastered settings interface, also used by 033. |
| 018 | Opens the book with Esc during play. With 027 this opens Saves. |
| 019 | Removes the main menu timeout. |
| 020 | Centers View Credits. |
| 021 | Renders selectable replies. Enable 014 for mouse selection. |
| 022 | Renders six localized main-menu labels and marks the selected row with a diamond. |
| 023 | Builds a local collision grid and plans mouse routes around obstacles. Requires 014. |
| 024 | Hides gameplay hints and the action panel outside playable scenes. |
| 025 | Lets you tap to advance a line or hold to skip a scene. |
| 026 | Connects the inventory, save and settings pages. |
| 027 | Maps Esc to Saves and Space to Inventory. |
| 028 | Shows compact bottom-right hints with device-specific button colors. Movement hints follow the tutorial. |
| 029 | Adds the Remastered logo to the high-resolution loading artwork. |
| 030 | Adds the Remastered credits in the installed game language. |
| 031 | Records up to 200 recent dialogue lines in memory, including skips. |
| 032 | Turns Simon faster only during mouse navigation. |
| 033 | Replaces the original book with the four-tab journal and a [control guide](previews/control-guide.jpg) that follows the current save. Includes 026 and 027 at runtime. |
| 034 | Keeps each loading screen visible for at least 500 ms after its first successful frame. |
| 035 | Uses the object, wall or floor under a click and turns toward the target. Requires 014 and 023. |
| 036 | Adds a live frame rate limit and reduces the cost of blending interface elements. |
| 037 | Uses high-resolution HUD frames and digits, anchored at the upper right with square proportions. |
| 038 | Detects open doorways and navigates to the other side. Requires 014 and 023. |
| 039 | Supplies a 313 ms silent clip when Loading audio is set to Silent. Uses 006. |
| 040 | Shows a progress ring and localized Skip label during a 1.25-second hold. Requires 025. |
| 041 | Opens Inventory by clicking the hand frame. Requires 014. |
| 042 | Gives the journal paper tabs and highlights the active page. |
| 043 | Examines the clicked object in the eye frame and cycles two visible targets with the mouse wheel. |
| 044 | Extends the desk around the centered book on ultrawide displays. |
| 045 | Extends the original title illustration to the edges of widescreen displays. Uses 029. |
| 046 | Expands mouse routes to distant floors and walls in long corridors. Uses 023. |
| 047 | Replaces both animated panels of the opening gate with 512 × 1024 textures. |
| 048 | Plays the last two notes of the loading theme. Select Short in Options. |
| 049 | Restores detail to the carving on the starting altar. |
| 050 | Improves the gate stones and hedge textures in the opening. |
| 051 | Runs on one click and walks on a double-click. Toggle in Options. |
| 052 | Uses a high-resolution hat cursor anchored at its tip. |
| 053 | Keeps the title flyby synchronized when you return from the book. |
| 054 | Replaces six textures on the walls, mural and doorway of the first room. |
| 055 | Extends routes past the camera change in the opening room and through the doorway after the boulder chase. |
| 056 | Enables camera-relative movement in third person with a keyboard or controller. Crouching always uses tank controls. |
| 057 | Matches the [pyramid steps](previews/pyramid.jpg) in the title flyby to the six flights at the Temple Grounds. |
| 058 | Loads the localized panoramic Chapter One page with a working glass indicator. |
| 059 | Moves the Adventure Soft emblem lower on the main loading image. Uses 029. |
| 060 | Slows the rolling boulder in the temple by 20% after the fall. |
| 061 | Recovers the eye-room camera on respawn or reload. Adjusts movement to the tracking camera. |
| 062 | Refreshes the scene clipping planes after a widescreen camera cut. |
| 063 | Replaces the paving and coping around the Tree of Life. |
| 064 | Reworks the temple's exterior walls and side panels. |
| 065 | Updates Simon's face textures across expressions and blinks. |
| 066 | Redraws Simon's outfit, hat, shoes and hair. |
| 067 | Adds more detailed steps leading to the Tree of Life. |
| 068 | Replaces walls, door and window textures at Judas's hut. |
| 069 | Adds a small right-stick camera pan in shoulder view. Use the left trigger for first person. |
| 070 | Loads the localized panoramic illustrations for Chapters Two to Six. |
| 071 | Restores period lettering on the wooden directions and the Acre Gap welcome sign. The gnomish clue stays in its original script. |
| 072 | Adds the Spanish inscription to the Chamber of Rebirth. |
| 073 | Redraws the mountains and sky behind the tower in the flyby. |
| 074 | Adds the village façades and the Killah, High and Max nameplates. |
| 075 | Reworks the church walls, stained glass, slate and bell tower. |
| 076 | Restores detail to the flyby and forest ravine rock walls. |
| 077 | Increases depth precision on supported graphics drivers to reduce flicker between overlapping surfaces throughout the game. |
| 078 | Redraws both travel maps with new markers, readable names and scaled input. |
| 079 | Adds sprint on middle-click and L3. R3 crouches or stands up. |
| 080 | Shows Simon's raised hand while aiming and catching the Chakara. |
| 081 | Adds a short action list, view controls on the eye and item shortcuts on the hand. Uses 014, 041 and 043. |
| 082 | Gives the right stick independent control of the outdoor camera. Uses 056 with a controller. |
| 083 | Speeds up running and sprinting on every input device. With 056, adds instant steering and analog speed on a controller. |
| 084 | Shortens telephone box entrances and exits in the forest and city. |
| 085 | Guides keyboard and controller movement along walls and brakes at a head-on approach. |
| 086 | Redraws the Gnome Firing Contest poster in the installed language. Works independently of the direction signs in 071. |
| 087 | Rounds turns on point-and-click routes and keeps Simon moving. Uses 014, 023 and 032. |
| 088 | Restores the floors, passage walls, stairs and chamber inscriptions inside the temple. The murals use the installed language. |
| 089 | Reworks the archways, the warrior's stone circle and the suspension bridge pillars in the opening flyby. |
| 090 | Adds right-button camera control outdoors and reserves the action list for a long left press. Uses 014. |
| 091 | Previews active objects under the cursor and lets Simon walk up to perform the chosen action. Uses 014, 023, 035 and 081. |
| 092 | Adds relative mouse aiming in first person and lets you turn and look around while crouching. Uses 014 and 090. |
| 093 | Brightens the temple room as the eye opens and dims it as the eye closes. |
| 094 | Redraws [Tomb Trader](recursos/plus/Art.md#tomb-trader), the merchant and his stock. The sign, postcard rack, packaging and animated cash register support all seven languages. |
| 095 | Restores the [temple exterior](recursos/plus/Art.md#temple-grounds), including the arcades, pyramid steps, rooftop, bell ringer and telescope. |
| 096 | Redraws the [Gnome Firing Contest at Acre Gap](recursos/plus/Art.md#acre-gap). The banners and scoreboard support all seven languages. The invitation at the entrance remains separate in 086. |
| 097 | Restores the [opening crawl and tower](recursos/plus/Art.md#opening-cinematics), including the painted star field, Sordid’s portrait, banners, workshop, armour and Runt. The recap supports all seven languages. |
| 098 | Restores the [ceremony on the pyramid](recursos/plus/Art.md#opening-cinematics), with closely spaced steps, a redrawn summit, bell, costumes and animated faces. |
| 099 | Replaces the two animated flame sequences in the introductions, menu flyby and six other models that use them. |
| 100 | [Smooths camera motion](#camera-motion) in the flyby, cutscenes and scripted transitions during play. |
| 101 | Restores the [grass and worn paths at Acre Gap](recursos/plus/Art.md#acre-gap) and aligns the ground textures from the telephone box to the firing range. |
| 102 | Adds the [Fairy Godmother as a forest guide](#forest-guide). She leads Simon to destinations that change with his progress in Chapter Two. |
| 103 | Adds [questions about discoveries and two levels of hints](#objectives-and-puzzle-hints) for Chapter Two in all seven languages. |
| 104 | Redraws [grass, banks and vegetation](recursos/plus/Art.md#landscape-and-vegetation) and aligns adjoining stretches of ground across the forest and Temple Grounds. |
| 105 | Adds a [sight and aiming assistance](#telephone-boxes-and-the-chakara) for the treasure hunter’s metal detector in Chapter Two. |
| 106 | Extends the [Chakara sight](#telephone-boxes-and-the-chakara) to active targets throughout the game. |
| 107 | Shows the [metal detector’s signal strength](#metal-detector) and pulses while Simon searches. |
| 108 | Redraws [inventory icons](recursos/plus/Art.md#inventory-icons) for the book, item combinations and HUD. Printed labels follow the installed language. |
| 109 | [Revises the Spanish translation](#spanish-script-revisions) in dialogue, replies, history, inventory descriptions and travel maps. |
| 110 | [Re-edits the opening scenes](#opening-scenes) and improves the robot’s eyes, fire, sparks and rain. |
| 111 | Restores the [Fairy Godmother](recursos/plus/Art.md#fairy-godmother) in the temple and forest, including all 16 speaking and blinking frames. |
| 112 | Redraws [world icons](recursos/plus/Art.md#world-icons) for people and objects that Simon looks at or you point to with the mouse. Localizes signs and notices in seven languages. |
| 113 | Shows new items flying into the inventory frame. Multiple pickups arrive in sequence, waiting for the HUD to return after dialogue. |
| 114 | Gives the High Priest time to lunge before Simon reacts in their first conversation. |
| 115 | Restores the [High Priest and his throne](recursos/plus/Art.md#temple-grounds), with a new edition of Calypso’s letter for each language. |

To prepare without launching, run `./steam.sh --install-only` for Steam or
`./gog.sh "/path/to/game" --install-only` for GOG. The Windows equivalents
are `steam.cmd --install-only` and `gog.cmd "D:\path\to\game" --install-only`.

Features that share the same interface have dependencies. With 033 enabled the
journal uses 026 and 027, and a streamlined book always uses 011, 015, 018, 019
and 020. The original switches remain stored, so disabling dependent features
restores the individual choices. Only the original development shortcut
`Jugar.sh` needs 002 and 007 to launch Remastered.

### Spanish script revisions

Mod 109 is enabled by default for the Spanish Steam edition. It corrects
spelling, punctuation and mistranslations throughout the game. Subtitles
(016), replies (021) and History (031) share the same corrections, including
skipped lines. The book (033) and travel maps (078) use the revised item
descriptions and place names. Audio, dialogue timing, response order, game
scripts and save files stay intact.

Wordplay follows the whole exchange, from the reply you select to the
punchline. In the Gnome Firing Contest, the clerk reads Simon’s alias back
with the first name first. The Spanish announcements and the HD scoreboard
(096) use the same alias.

To contribute a correction, put the installed Spanish line and your revision
in a private UTF-8 file, separated by a tab, with one pair per line and no
header. Run `python3 -B mods/spanish.py --update /path/to/changes.tsv` from
the project root, then rebuild with `sh mods/recursos/plus/compilar.sh`.
The [catalogue](recursos/plus/spanish.tsv) stores a lookup key, the line
length and the edits for each correction. To remove an edit, put the
installed line in both columns. Keep the input file out of Git.

### Opening scenes

Mod 110 runs independently of camera smoothing and HD textures. In the tower,
[Sordid’s eyes](sordid_wake.py) light up during the final 0.6 seconds of
Runt’s pause. The [particle effects](intro_particles.py) still disappear
behind solid objects. Transparent parts of each sprite leave the flames
and glass behind them visible.

At the end of the tower scene, Runt laughs once and Sordid joins in.
The game now plays Sordid’s missing laugh and shows its subtitle.

The [pyramid ceremony](ceremony.py) cuts 732 frames from the original
30-frame-per-second script. The camera follows Simon into the chamber
in three shots lasting 14.5 seconds in total. The first priest gets a
close-up, the two priests share the response and a view from above follows
the soul into the chamber. The chant uses each distinct recording and the
lightning now lasts 3.2 seconds. Mod 100 smooths the retained shots.

### Camera motion

Mod 100 lets the camera build up speed gradually, round bends and slow
down as each shot comes to rest. You can see it bank through the arches
in the title flyby, pull back from the stars in the opening scene and
move in on the lever in the first room.
Hard cuts and still shots keep their timing. You retain direct control
of the camera when using the mouse or right stick.

On widescreen displays, the opening camera takes a wider turn as it
pulls back from the portrait. It passes beside the nearest candle and
eases into the tilt towards Runt. The shot ends on the original cue.

[camera_tracks.py](camera_tracks.py) reads the animation cues for each
scene. It follows each camera to its controller and interpolates position
and rotation between the original timed poses. [camera_models.py](camera_models.py)
adds the new samples to the private models, reusing HD copies where
available. Both scene loaders consult `Data/CameraMoves/index.txt` for the
remaining models. The launcher builds these from the installed game.
Actor animation, dialogue and scene scripts keep their original clocks.

For moves that start from the current view, the engine calculates the
path during play. [camera_glide.h](recursos/plus/camera_glide.h) adjusts
how much of the remaining distance the camera travels on each update of
`GlideToPoint`, `GlideToCamera` and `GlideToDistance`. The arrival time
stays the same.

## Files and reproducibility

`Remastered.json` stores each copy's options. The launcher merges changed
book values from `LibroRemastered.ini` on exit or on the next launch.
Backups are under `originales` beside each game directory.

The launcher builds `SimonPlus.exe`, `SimonMod.txt` and the selected resources
in the private game folder. It checks generated files against
`.remastered-huellas.json` before updating them. `Data/plus.sim` and
`Data/Openingfolio` carry the book, startup and credit changes without editing
the source archives. The journal uses the native serializers. It stages both
save files before replacing the pair and updating the slot index. An I/O error
triggers rollback. If the OS cannot restore a file, keep any
`.journal-backup` copies for recovery.

[Adapter source](recursos/plus/adapter.c) · [Mouse targets](recursos/plus/picking.h) ·
[Route planner](recursos/plus/pathfinding.h) · [Temple ramps](recursos/plus/corridor.h) · [Dialogue](recursos/plus/dialogue.h) ·
[Book](recursos/plus/journal.h) · [Artwork](recursos/plus/Journal.png) ·
[Book art prompt](recursos/plus/Journal.txt) · [Control guide](recursos/plus/GuideBook.png) ·
[Guide art prompt](recursos/plus/GuideBook.txt) · [Languages](recursos/plus/strings.tsv)

[Frame limiter](recursos/plus/frame_limit.h) · [HUD layout](recursos/plus/hud.h) ·
[HUD artwork](recursos/plus/Hud.png) · [HUD art prompt](recursos/plus/Hud.txt) ·
[Skip indicator](recursos/plus/skip_ring.h)

[Camera controls](recursos/plus/camera_motion.h) · [Boulder timing](recursos/plus/boulder.h) ·
[Outdoor camera](recursos/plus/orbit.h) · [Analog movement](recursos/plus/analog.h) ·
[Wall sliding](recursos/plus/wall_slide.h) · [Telephone boxes](recursos/plus/booths.h) ·
[Eye camera](recursos/plus/eye_camera.h) ·
[Eye lighting](recursos/plus/eye_light.h) ·
[New artwork, prompts and build instructions](recursos/plus/Art.md)

The flyby uses a private `Data/Openingfolio/openfly.nif`. The adapter
redirects the temple model read to `Data/Z1Temple/altarHD.nif` when 049,
054, 088 or the Spanish inscription from 072 is active. Both files are built from the installed originals.
The packer identifies each source image by dimensions and SHA-256. It
preserves the rest of the scene, including animation and collision data.
The save still refers to the original scene name.

Run [pack-temple.sh](recursos/plus/pack-temple.sh) to rebuild the panels
and lettering for 088 and 089. This requires ImageMagick 7, a C compiler,
`pkg-config`, Cairo development files and DejaVu Sans. Players can use
the included RGB files directly.

For 094, [trader.py](trader.py) identifies the shop and vendor textures
in the installed game. The launcher builds `groundsHD.nif` and
`vendorHD.nif` in the private copy. On two-sided surfaces such as the
door, the two faces use separate lettering so the words read correctly
from either side. See the [artwork notes](recursos/plus/Art.md#tomb-trader)
to change a translation or rebuild the textures.

For 057 and 095, [summit.py](summit.py) fits the treads from the peach tree
stairs to the six sloping surfaces on each version of the pyramid. The
title flyby and playable temple use separate models with matching tread
spacing and rail positions. The walking surfaces and collision geometry
stay intact.
With 076 enabled, it also adjusts the texture around the bend in the
cliff that faces the telescope.
For 095 the launcher builds `groundsHD.nif` and `ringerHD.nif` from the installed
models. The vendor and the bell ringer share part of their wardrobes.
Both mods can be enabled independently.

For 096, [acre_gap.py](acre_gap.py) assembles the five scoreboard states
and maps two versions of the banner onto the original signs in `lowerHD.nif`.
Edit [the competition text](recursos/plus/acre/labels.h) to update a translation.
Run [pack-summit.sh](recursos/plus/pack-summit.sh) and
[pack-acre.sh](recursos/plus/pack-acre.sh) to rebuild the two sets of textures.
Both use ImageMagick 7. The contest lettering also needs a C compiler,
Cairo, FreeType and `pkg-config`. The Windows and Linux launchers use the
included textures directly.

For 097–099, [prologue.py](prologue.py) checks the structure of the original
opening models and prepares `Data/OpeningStory` in the private game folder.
The normal and streaming scene loaders both read this copy. The original
`OpeningScene` directory stays intact. The widescreen correction in 062
keeps the edges of the portrait outside the frame until the camera pulls
back. This also works with the original artwork.

Edit [recap.h](recursos/plus/prologue/recap.h) to update the yellow text.
[pack-prologue.sh](recursos/plus/pack-prologue.sh) rebuilds the seven
sets of lettering, animated faces and textures from the
[saved artwork](recursos/plus/prologue/Prompts.md). It requires ImageMagick 7,
a C compiler, `pkg-config`, Cairo, FreeType, zlib and DejaVu Sans Condensed
Bold. Set `CRAWL_FONT` if the font is installed in a different location.
The launchers use the included files directly.

To rebuild the 13 SGI textures from the supplied atlas with ImageMagick 7,
run `mods/recursos/plus/pack-hud.sh`. The atlas is the reproducible input for
the packer. The game loads generated textures from `HUD-HD` and leaves
`Icons` intact. The graphics were made with the built-in image generator
using the original frames and digits from this installation as references.

Use Python 3.10 or later for the launcher,
a C compiler for geometry tests and the i686 MinGW-w64 POSIX compiler for
Windows builds. On Linux, run these commands from the project root.
The tests for the installer, settings, Steam detection and native C calculations
work in a clean checkout. Tests that require local GOG development backups in
`originales` skip when those files are absent. Rebuilding the adapter also
builds the matching controller helper.

```bash
python3 -B -m unittest discover -s mods -b
mods/recursos/plus/compilar.sh
```

### Rebuilding the Acre Gap ground

Mod 101 works independently of the contest signs and scenery in 096.
[acre_floor.py](acre_floor.py) gives the meadow and the firing range their
own materials in `lowerHD.nif`. The Windows and Linux launchers use the
included textures and coordinates directly.

To rebuild them from the [two paintings](recursos/plus/meadow/Prompts.md),
run this command from the repository root with the original GOG or Steam
model. The build uses Python 3 with NumPy, ImageMagick 7 and a C11 compiler.

```sh
sh mods/recursos/plus/pack-meadow.sh "/path/to/Game/Data/Zone2Forest/Z2LOWERLAND.NIF"
```

[mesh.py](recursos/plus/meadow/mesh.py) aligns the texture coordinates
along shared edges. [bake.c](recursos/plus/meadow/bake.c) uses the old
ground texture to locate the worn areas, then blends the mown stripes into
the meadow around the edge of the range.

### Rebuilding landscape textures

Mod 104 works with or without the dedicated Acre Gap ground in 101.
Both launchers use the included textures. To rebuild them, use ImageMagick 7,
Python 3 and a C11 compiler from the repository root.

```sh
sh mods/recursos/plus/nature/pack.sh
sh mods/recursos/plus/nature/pack-paths.sh "/path/to/Game/Data"
```

The first script packs the [paintings](recursos/plus/nature/Prompts.md).
The second reads the original path layouts from your GOG or Steam installation
and blends grass, turf and earth along the same routes. The launcher checks
each material against [the list of model records](recursos/plus/nature/Materials.tsv)
before applying changes to private copies. **HD textures** controls the whole
set on the next launch.

## Compatibility notes for the original seven mods

### Executable and graphics

The original 1,949,696-byte `Simon3D.exe` has SHA-256
`ed193746c27946dd908dca7de4813ce299e7e9ea89ad7b030e7eb1b42fc4b67b`.
With only 001 installed the expected hash is
`a1bae8da0901dd242097bc759c12caadcc4d667cd84d14fd4baf43e9c21a2c5f`.
It accepts an empty argument list at `0x064F56`, `0x10AE77` and `0x10CCED`
while retaining the original settings check. The installer can reconstruct the
original executable. The tests use the backup in `originales/001_sin_snafu`.

The [D7VK 2.5 release](https://github.com/WinterSnowfall/d7vk/releases/tag/v2.5)
and its [license](recursos/d7vk-2.5/LICENSE) are kept locally for offline use.
The SHA-256 of the archive is
`f566ea13179309ddf334e155fa29ae624d937ed88a4874a5dacb7ba61e76eedb`.
The 32-bit `ddraw.dll` has SHA-256
`44ac0da4579d77107deb62a10e9ef8ad53e90c83e21499af4229b6a00a4e4245`.

[Startup measurements](002_mediciones.csv) on Intel Graphics, Mesa 26.0.8,
Wine 10 and accelerated Xwayland under Weston averaged 1.8 FPS with WineD3D
and 37.4 FPS with D7VK on the original GOG build. The measurements cover seconds 15–42 of the original
800 × 600 startup and menu. Gameplay and larger resolutions vary. Without 036, the D7VK launcher
caps rendering at 60 FPS with VSync off. To enable VSync for a session, use
`DXVK_CONFIG='d3d9.presentInterval = 1; d3d9.maxFrameRate = 60' ./Jugar.sh`
from the game directory.

### Audio and new games

Keep `originales/003_carga_silenciosa/Music/loading.mp3` to restore the
original soundtrack. Its SHA-256 is
`f904e19f983f3e298ecd7ed98db4a3987dbf5dbdbd2778573ea6b3848c2fa673`.

With 039 active, the **Silent** setting plays 12 silent MP3 frames at 44.1 kHz
(about 313 ms) on each load. The silence overlaps the 500 ms minimum in 034.
With 034 disabled the Silent option keeps the loading image up for at least
300 ms. To regenerate this
asset locally, run [silence.sh](recursos/carga-capitulo/silence.sh) with
FFmpeg and libmp3lame.

048 uses [short.sh](recursos/carga-capitulo/short.sh) to extract the ending
from the local `Music/loading.mp3`. It accepts an output filename and an
optional source filename, and checks that the original matches this build.
The launcher uses `Music/s3dshort.mp3` in the private copy and applies the
audio change to `SimonPlus.exe` only.

005 only redirects the new-game path in `Openingflyby.sim` and prepares the
temple's lights, camera and character position in `Z1Temple.sim`. Original
script lengths and offsets are preserved. Keep `originales/005_inicio_directo`
for restoration.

006 installs the 2.43 s excerpt derived from this copy of the game as
`Music/capitulo.mp3`. The [local edit script](recursos/carga-capitulo/recortar.sh)
uses FFmpeg with libmp3lame. It writes `capitulo-nuevo.mp3` beside the script.
The original effect file `SFX/x0724.mp3` remains intact. 006 controls chapter
audio even when the long track exists. Removing 006 restores the glass effect
and leaves music selection to 003 when the Short override is disabled.

006 changes the loading progress code at `0x43FA3`, reads flag 198 at chapter
transitions at `0x43FF5` and `0x44A38`, sets the track at `0x47241` and handles
restored chapters at `0x52A7E` and `0x52BD5`. The highest visited chapter is
kept in memory, reset at chapter zero and initialized from restored games.
A test sequence across the six chapters opened the short file six times and
the glass effect zero times. 001 and 006 can be applied and removed in either order.

### Controller and original display settings

004 uses [SimonMando.c](recursos/mando/SimonMando.c) and a 32-bit executable.
Rebuild with `mods/recursos/mando/compilar.sh`. The original controller helper
built with Ubuntu GCC 13.2.0 has SHA-256
`7b5a415d2f1ad5083602d8d7f0b1394d38515b92eaee10d9e8b8332f4161dfff`.
The Remastered helper targets `SimonPlus.exe`. Wine must expose a compatible
XInput device. Xbox, DualSense and Switch Pro identities were also tested using
virtual SDL devices.

When explicitly given a Wine prefix, the standalone mod 004 sets `DisableHidraw=1` under
`HKLM\System\CurrentControlSet\Services\winebus` only if missing. The
`.simon3d-004-sdl` marker records ownership of the change in the dedicated
prefix. Existing and subsequently customized settings are preserved.
If the prefix was just created, close the game and apply 004 again.
For a separate installation use `--prefix /path/to/its/wine-prefix`.

007 recognizes 640 × 480, 800 × 600 and 1024 × 768 in 16- or 32-bit color
on the second line of `settings.txt`. Its fallback for an unknown original
setting is 800 × 600. Widescreen uses the separately stored Remastered resolution.
