# Minesweeper 3D: SHOAL

**English** · [Русский](README.ru.md) · [Қазақша](README.kk.md)

[Play in your browser](https://andqaz.github.io/minesweeper-3d-shoal/play/) · [Download for Windows x64](https://github.com/andqaz/minesweeper-3d-shoal/releases/latest/download/SHOAL-Win64.zip) · [Explore the worlds](https://andqaz.github.io/minesweeper-3d-shoal/?lang=en)

[Windows ARM64](https://github.com/andqaz/minesweeper-3d-shoal/releases/latest/download/SHOAL-WinARM64.zip) · [Ubuntu DEB](https://github.com/andqaz/minesweeper-3d-shoal/releases/latest/download/SHOAL-Ubuntu-amd64.deb) · [Linux x86_64](https://github.com/andqaz/minesweeper-3d-shoal/releases/latest/download/SHOAL-Linux-x86_64.tar.gz) · [Ubuntu App Center](https://snapcraft.io/minesweeper-3d-shoal) · [Snap](https://github.com/andqaz/minesweeper-3d-shoal/releases/download/v1.0.5/minesweeper-3d-shoal_1.0.5_amd64.snap) · [SHA-256](https://github.com/andqaz/minesweeper-3d-shoal/releases/latest/download/SHA256SUMS.txt)

> **[SHOAL Source Available License 1.1](LICENSE.md)** — You may play, study the code, build for personal use and contribute fixes to SHOAL. Clones based on its code or assets, distribution of builds and commercial use require written permission from the author. This includes free clones.

SHOAL is a single-player take on classic Minesweeper. Open every safe square to win. A number tells you how many mines touch that square, including diagonally. Use flags to mark suspected mines. If you open a mine, the round ends.

The board stays on one plane as you rotate and zoom the camera. On the pier, every safe move sends a barrel tumbling into the bay. In Egypt, the wind sweeps sand off a carved stone slab.

[![A partly cleared pier in the pirate bay](bay.png)](https://andqaz.github.io/minesweeper-3d-shoal/play/?world=0&lang=en)

| [Farm](https://andqaz.github.io/minesweeper-3d-shoal/play/?world=1&lang=en) | [Winter village](https://andqaz.github.io/minesweeper-3d-shoal/play/?world=2&lang=en) | [Egypt](https://andqaz.github.io/minesweeper-3d-shoal/play/?world=3&lang=en) |
| --- | --- | --- |
| ![Clearing the grass](farm.png) | ![Ice beneath the snow](winter.png) | ![Carved sandstone beneath the dunes](egypt.png) |

**[1.0.5](https://github.com/andqaz/minesweeper-3d-shoal/releases/tag/v1.0.5) · Steppe · Windows / Linux / Browser**

In the Kazakh steppe, clear grass and sand to reveal ancient rock art. Horses graze beside yurts and children ride an altybakan swing.

[![Steppe](steppe.png)](https://andqaz.github.io/minesweeper-3d-shoal/play/?world=4&lang=en)

| Interactive tutorial | Altybakan |
| --- | --- |
| ![Interactive tutorial](lessons/en.webp) | ![Altybakan](altybakan.png) |

## Getting started

**Browser.** Open [the game](https://andqaz.github.io/minesweeper-3d-shoal/play/) in a browser with WebGL 2 and WebAssembly. Choose one of 21 languages. The 14-step tutorial uses speech bubbles and three 5 × 5 boards to teach you how to solve clues without affecting your records.

**Windows 10/11 x64.** Download **SHOAL-Win64.zip** from [Releases](https://github.com/andqaz/minesweeper-3d-shoal/releases/latest). Extract the entire archive into a writable folder. Run **Shoal.exe** with the `Engine` and `Shoal` folders beside it. The game runs offline.

**Windows 11 ARM64.** Extract the ARM64 ZIP and run **Shoal.exe**. The architecture was verified, but the build has not been tested on ARM hardware.

**Linux x86_64.** Use a Vulkan driver. Extract the TAR.GZ and run `./SHOAL/Shoal.sh`. On Ubuntu, install the DEB and open SHOAL from Applications.

Choose **9 × 9** with 10 mines, **16 × 16** with 40 or **30 × 16** with 99. Custom boards support 5–40 columns, 5–30 rows and 1 to `width × height − 9` mines.

| Action | Controls |
| --- | --- |
| Open a square | Left-click or tap |
| Place or remove a flag | Right-click, hold for 450 ms or use flag mode |
| Open the neighbors of a number | Click the number when the adjacent flag count matches it. A misplaced flag can still cost you the game. |
| Rotate | Drag with the left mouse button or one finger |
| Zoom | Scroll over a square or pinch around it with two fingers |
| Pan | Drag with the middle mouse button or slide two fingers together |
| Reset camera / restart / pause | **F** or **Home** / **R** / **Esc** |

## How the game works

Both editions run the same C++ board logic. The Windows build runs it natively in Unreal Engine. The browser loads the compiled module and renders the scene with Three.js.

| | Windows / Linux | Browser |
| --- | --- | --- |
| Worlds | 5 | 5 |
| Runtime | Unreal Engine 5.9.0, C++ Shipping | JavaScript modules, WebAssembly, Three.js r180, WebGL 2 |
| Distribution | GitHub Releases · ZIP, TAR.GZ, DEB, Snap | Static files on GitHub Pages |
| Local data | Unreal SaveGame slot `ShoalProfile` | Browser `localStorage` |

The five fastest wins are saved for each combination of width, height and mine count. Paused time is excluded. Changing worlds keeps the same leaderboard. Records stay local to each edition.

### From a click to an open square

1. **Hit testing.** [view.js](play/view.js) casts a ray through the pointer onto the board. On the pier, `pickCargo` also checks the barrel shapes. At a low camera angle the barrel under the pointer can sit in front of a completely different square.
2. **Mine placement.** [game.js](play/game.js) passes a random seed to [field.wasm](play/field.wasm). The first reveal excludes the chosen square and all its neighbors. Mines are drawn without replacement from the remaining cells.
3. **Clearing an area.** The C++ model uses a fixed queue of up to 1,200 cells to expand empty regions until it reaches numbered squares. Clicking a number with matching flags uses the same reveal logic.
4. **Chain reactions.** The model orders unflagged mines by squared distance from the first blast. The next detonation starts 970 ms later. The sequence accelerates and finishes within nine seconds, even on dense boards. Correctly flagged mines remain intact.

### Rendering and audio

[world.js](play/world.js) loads each world's binary geometry into Three.js buffers. [pier.js](play/pier.js) uses instanced meshes for repeated objects. GLSL shaders draw [water](play/ocean.glsl), [flag emblems](play/cloth.glsl) and [smoke](play/plume.glsl). [music.js](play/music.js) maintains separate shuffled playlists for the menu and each world, with a three-second crossfade between tracks.

## Repository contents

Explore the [game module for Unreal Engine 5.9](Source/Shoal/), the [website](index.html) and the [playable web build](play/). Download the packaged game from Releases to play the native version. The public tree omits the Unreal project file, configuration and Content assets.

- [Field.cpp](Source/Shoal/Field.cpp) handles mine placement, revealing cells and chain reactions. [FieldCheck.cpp](Tools/FieldCheck.cpp) tests the rules without Unreal.
- [CameraInput.cpp](Source/Shoal/CameraInput.cpp) and [Orbit.h](Source/Shoal/Orbit.h) handle rotation, zoom at the pointer and two-finger gestures.
- [Lesson.h](Source/Shoal/Lesson.h) defines the tutorial exercises. [WebField.cpp](Tools/WebField.cpp) exposes the shared C++ rules to WebAssembly.
- [World generators](Tools/worlds/) and [material scripts](Tools/shaders.py) show how the scenery and shaders are built. The scripts use private project paths and require the corresponding project layout.

To run the rules test with a C++17 compiler from the repository root, use

```sh
c++ -std=c++17 -O2 Tools/FieldCheck.cpp Source/Shoal/Field.cpp -o field-check
./field-check
```

To preview the published files locally, run `python -m http.server 8000 --bind 127.0.0.1` in the repository root and open [localhost:8000](http://127.0.0.1:8000/). HTTP is needed because the game fetches its WASM module, shaders and scene data at runtime.

---

© 2026 Andrey Komarov. All rights reserved.
Third-party licenses · [Three.js](play/LICENSE-three.txt) · [Noto Sans Bengali](play/notosansbengali-OFL.txt) · [Noto Sans Devanagari](play/notosansdevanagari-OFL.txt)
