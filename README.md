# GRIDLOCK '02

New York City, fall 2002. Skate through Hell’s Kitchen, take a cab through Midtown, or cross the bridge into New Jersey. There are twelve jobs to play through and a whole city to explore between them.

<p align="center">
  <a href="hells-kitchen.jpg"><img src="hells-kitchen.jpg" width="49%" alt="Skating toward a block party in Hell’s Kitchen"></a>
  <a href="midtown.jpg"><img src="midtown.jpg" width="49%" alt="Driving a yellow cab through Midtown at dusk"></a>
</p>

The original game is by Bijan Bowen: [OminousIndustries/gridlock-02](https://github.com/OminousIndustries/gridlock-02). This fork grows it into a full GTA-style open-world game in C++: better graphics that still run fast, a Windows port, recorded voices, and next Android, more weapons and missions. Skating stays.

State of the work: [docs/STATUS.md](docs/STATUS.md). How to work on it: [AGENTS.md](AGENTS.md).

The entire game lives in [`gridlock.cpp`](gridlock.cpp). It generates the streets, vehicles, people, music and most sound effects at startup; recorded voices and effects are CC0, see `voices/CREDITS.md` and `sounds/CREDITS.md`.

## Run it on macOS

You’ll need Apple’s Command Line Tools. If you don’t have them, run `xcode-select --install` in Terminal first.

Choose **Code → Download ZIP**, unzip the folder, then open Terminal in the folder containing `gridlock.cpp` and run

```sh
clang++ -std=c++17 -O2 gridlock.cpp -o gridlock \
  -framework Cocoa -framework OpenGL -framework CoreText \
  -framework CoreGraphics -framework AudioToolbox
./gridlock
```

The game uses macOS frameworks and needs no extra assets or libraries.

## Run it on Windows

You need Windows 10 or 11, a graphics card with OpenGL 4.1 and a processor with AVX2. Install the compiler once with

```bat
winget install MartinStorsjo.LLVM-MinGW.UCRT
```

then run `windows\build.bat` and start `gridlock.exe`. The Windows code is in the `windows` folder. The game itself is the same file as on macOS. Fonts come from the PC, so signs look slightly different from the Mac version.

**F11** or **Alt+Enter** switches full screen. **F3** shows or hides frame rate, the slowest frame of the last second as a rate, processor and graphics time per frame, and the height the city is drawn at. Progress is saved in `%APPDATA%\GRIDLOCK 02\save.txt`.

## First ride

Press **G** to grab your skateboard, **W** to push and **Space** to ollie. Land a trick or wreck a car, then hit **Z** to watch the replay.

| Key | Action |
| --- | --- |
| WASD or arrow keys | Move or steer |
| Mouse | Look around |
| F | Get in or out of a vehicle |
| G | Get on or off the skateboard |
| Space | Jump, ollie, hop or use the handbrake |
| Shift | Sprint, manual or wheelie |
| E | Talk, buy something or answer the phone |
| M | Open the city map |
| Z | Replay the last trick, stunt or crash |
| Tab | Show all controls |
| Esc | Pause |

On macOS, progress is saved in `~/Library/Application Support/GRIDLOCK 02/save.txt`.

The original game has no licence file, so its code remains the property of its author. The name GTA only describes the genre; this project has no connection with its owners and uses none of its content.
