# GRIDLOCK '02

New York City, fall 2002. Steal a cab in Hell’s Kitchen, outrun three police launches on the Hudson, jump out of a helicopter over Midtown, or cross the bridge into New Jersey and drive up a mountain. There are seventeen jobs to play through and a whole city to explore between them.

<p align="center">
  <a href="docs/pictures/times-square.jpg"><img src="docs/pictures/times-square.jpg" width="49%" alt="Times Square at night"></a>
  <a href="docs/pictures/harbor-regatta.jpg"><img src="docs/pictures/harbor-regatta.jpg" width="49%" alt="A boat race on the Hudson"></a>
  <a href="docs/pictures/empire-tower.jpg"><img src="docs/pictures/empire-tower.jpg" width="49%" alt="A scenic flight over Midtown"></a>
  <a href="docs/pictures/knuckle-mountain.jpg"><img src="docs/pictures/knuckle-mountain.jpg" width="49%" alt="The city seen from Knuckle Mountain, with Lake Wannago"></a>
</p>

The original game is by Bijan Bowen: [OminousIndustries/gridlock-02](https://github.com/OminousIndustries/gridlock-02). This fork grows it into a full GTA-style open-world game in C++, on Windows, macOS and Android. Two pictures of the original: [Hell’s Kitchen](hells-kitchen.jpg), [Midtown](midtown.jpg).

## What there is to do

- **Drive** eleven kinds of cars, from a taxi to a bus, that each handle in their own way, motorcycles and a BMX. Every parked car can be taken. Damage shows, and the car still drives.
- **Boats, a jet ski, a helicopter** and a parachute.
- **Fourteen weapons** with their own mechanics, from fists that parry to a scoped rifle and bottles that set the lawn on fire.
- **Police** with five stars: patrol cars, roadblocks, armoured vans, a helicopter, launches on the river. Get out of sight, then out of the circle on the map.
- **Seventeen jobs**, six races, taxi shifts, scenic flights, a shooting range, trick spots, tapes and jumps to find.
- **Skate**: flips, grinds, manuals, plywood ramps.
- **Outside the town** a mountain with a road, a lake, woods with deer and a bear that prefers to be left alone. In town cats, and they come if you stand still.
- Three qualities: High for gaming PCs, Medium, and Low for built-in graphics and phones. Low is still the whole game.

State of the work: [docs/STATUS.md](docs/STATUS.md). How to work on it: [AGENTS.md](AGENTS.md).

The entire game lives in [`gridlock.cpp`](gridlock.cpp). It generates the streets, vehicles, people, music and most sound effects at startup; recorded voices and effects are CC0, see `voices/CREDITS.md` and `sounds/CREDITS.md`.

## Download it

GitHub builds the game on every push. Open **Actions**, choose the newest run of **windows** (one file, `gridlock.exe`, nothing to install) or **android** (`gridlock02.apk`; the phone asks once whether it may install apps from there), and take the artifact at the foot of the page. Android needs version 8, a 64-bit processor and OpenGL ES 3.1.

## Run it on macOS

You’ll need Apple’s Command Line Tools. If you don’t have them, run `xcode-select --install` in Terminal first.

Choose **Code → Download ZIP**, unzip the folder, then open Terminal in the folder containing `gridlock.cpp` and run

```sh
clang++ -std=c++17 -O2 gridlock.cpp -o gridlock \
  -framework Cocoa -framework OpenGL -framework CoreText \
  -framework CoreGraphics -framework AudioToolbox
./gridlock
```

The game uses macOS frameworks and needs no extra assets or libraries. It has not been tried on a Mac since the work on Windows and Android began.

## Run it on Windows

You need Windows 10 or 11, a graphics card with OpenGL 4.1 and a processor with AVX2. Install the compiler once with

```bat
winget install MartinStorsjo.LLVM-MinGW.UCRT
```

then run `windows\build.bat` and start `gridlock.exe`. The Windows code is in the `windows` folder. The game itself is the same file as on macOS. Fonts come from the PC, so signs look slightly different from the Mac version.

**F11** or **Alt+Enter** switches full screen. **F3** shows or hides frame rate, the slowest frame of the last second as a rate, processor and graphics time per frame, and the height the city is drawn at. Progress is saved in `%APPDATA%\GRIDLOCK 02\save.txt`.

## First ride

Answer the phone with **E** and follow the line on the small map to Murray. **F** takes any car. Lose the police by getting out of their sight, then out of the circle on the map. **Z** shows the last stunt or crash again.

| Key | Action |
| --- | --- |
| WASD or arrow keys | Move or steer |
| Mouse | Look around; wheel: next weapon |
| Left click, right click | Fire, aim. Both work at the wheel as well |
| J | Punch; hold it for a heavy blow. Right click or Q with bare hands: guard |
| T, held | All weapons in a circle while time nearly stands still |
| R | Reload |
| F | Get in or out of a vehicle; in the air: jump |
| Space | Jump, climb, handbrake; helicopter: climb; falling: open the parachute |
| Shift | Sprint; helicopter: sink |
| X | Crouch, sneak |
| G | Get on or off the skateboard |
| E | Talk, buy something or answer the phone |
| M | City map |
| Tab | Every control for what you are doing now |
| Esc | Pause, options |

Gamepads work on Windows and Android; the hints then name their buttons. On a phone the buttons on the screen change with what you do.

On macOS, progress is saved in `~/Library/Application Support/GRIDLOCK 02/save.txt`.

The original game has no licence file, so its code remains the property of its author. The name GTA only describes the genre; this project has no connection with its owners and uses none of its content.
