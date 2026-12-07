# Abandoned Haunted House (DMET 502, Project 2)

An explorable two-room haunted house in OpenGL 4.3 core. It is built only from the
course labs (Lab 2, Lab 3, Lab 4, Lab 4 3D-models template and Lab 5 Lighting).

## Build and run

1. Open `HauntedHouse.sln` in Visual Studio 2022 (toolset v143).
2. Choose **Debug | x64** or **Release | x64** and press **F5**.
   Visual Studio runs the program from this folder, so `models/` is found.
   The build copies `assimp-vc143-mt.dll` next to the .exe.

### With CMake (any IDE or the command line)

`CMakeLists.txt` builds the same program. The prebuilt GLFW and Assimp libraries from the
Lab 4 template are Visual Studio 2022 x64 libraries, so use the Visual Studio generator
(MinGW is not supported):

```powershell
cmake -S . -B build -G "Visual Studio 17 2022" -A x64
cmake --build build --config Release
build\Release\HauntedHouse.exe
```

After each build, CMake copies `assimp-vc143-mt.dll`, `models/` and `sounds/` next to the .exe.
In Visual Studio you can also use *File → Open → Folder* on this folder.

### Running the .exe from the .sln build

To run the .exe outside Visual Studio, start it from this folder
(the working directory must contain `models/` and `sounds/`).

## Controls

| Key | Action |
|-----|--------|
| W / A / S / D | Move |
| Arrow keys | Look around |
| E | Interact with the object you are looking at (only when close enough) |
| 1 / 2 / 3 | Top / Front / Side view (the player still moves in every view) |
| 4 | Perspective view; press again to toggle first ↔ third person |
| F1 / F2 | Living room / Bedroom (any time) |
| H | Horror mode on/off |
| F | Flashlight (spotlight) on/off |
| L | Lamp / candle (point light) on/off |
| M | Moonlight (directional light) bright / dim |
| Mouse click | The four view buttons at the top |
| Esc | Quit |

The window title shows the room, view, horror state, the `[E]` prompt and the controls,
because the labs have no on-screen text rendering.

## Files

| File | What it is | Lab source |
|------|------------|------------|
| `main.cpp` | Everything: input, player/camera, rooms, interactions, horror, lights, GUI | Labs 2–5 (see comments) |
| `shaders.h` | GLSL: lighting shader, light-cube shader, GUI shader | Lab 5 `6_multiple_lights.cpp`, Lab 2, Lab 3 |
| `sound.h`, `sound.cpp` | Bonus sound effects (Windows `winmm`, `mciSendString`) | **not from the labs** (see below) |
| `shader.h` | Shader class (compiles GLSL strings) | Lab 5 `shader.h` (unchanged) |
| `model.h`, `mesh.h`, `stb_image.h` | Assimp model loading | Lab 4 3D-models template (unchanged) |
| `include/`, `External/`, `lib/`, `src/glad.c`, `assimp-vc143-mt.dll` | GLAD, GLM, GLFW, Assimp | Lab 4 3D-models template |
| `models/` | 23 low-poly `.obj` models + textures | made by `tools/generate_models.py` |
| `tools/generate_models.py` | Offline helper (Python + Pillow) that wrote the models and textures | not part of the C++ program |
| `sounds/` | 16 `.wav` sound effects | made by `tools/generate_sounds.py` |
| `tools/generate_sounds.py` | Offline helper (Python standard library only) that wrote the sounds | not part of the C++ program |
| `VIDEO_SCRIPT.md` | Plan and voice-over text for the 2–5 minute video | — |

### About the models

The labs only include the backpack model. So the furniture is made of simple
boxes, cylinders and spheres, and saved as `.obj` + `.mtl` files with `.jpg` textures.
The program loads these files at run time with the Lab 4 `Model` class (Assimp), just
like the backpack. You can replace any model with a downloaded one if you keep the
same path (for example `models/living_sofa/living_sofa.obj`).

## What is in each room

**Living room (F1):** door, wall clock, bookshelf, sofa, floor lamp, painting, rug,
coffee table, old TV, window (10 models).
Interactive: door (rotation), floor lamp (colour + light colour), painting (translation),
wall clock (scaling).

**Bedroom (F2):** bed, doll, chest, wardrobe, mirror, desk, chair, alarm clock,
candle, boarded window (10 models).
Interactive: doll (rotation), chest (translation), mirror (colour + light colour),
alarm clock (scaling).

No model is used twice. The player model is drawn in third person and in the top,
front and side views.

## Lighting (Lab 5)

* Directional: dim blue moonlight (weaker in horror mode)
* Point light 0: warm lamp (living room) / candle (bedroom), flickers slightly
* Point light 1: cold TV glow (living room) / ghost glow by the mirror (bedroom)
* Spotlight: the player's flashlight, pointing where the player looks

All lights use the `6_multiple_lights.cpp` shader functions, with diffuse + specular maps.
The light intensities change automatically (flicker, horror) and with the keyboard
(F flashlight, L lamp, M moon). The lamp and mirror interactions also turn their light red.

## Horror mode (H)

The camera shakes. The lamp/candle flickers and turns red. The moon dims. The flashlight
trembles. Point light 1 becomes a pale "ghost light" (a small glowing cube) that leaves its
place and drifts slowly around the room, lighting the walls as it moves. The painting and clock swing, the door creaks, the TV flashes, the bookshelf
and wardrobe shake, the chair rocks, the doll turns and the mirror pulses red. The
top-right square turns red. Press H again and everything goes back to normal.

## Interactions (E)

Each interactive object has its own range (metres), viewing angle (degrees), camera
position and animation. When you press E in range, the camera flies to the object.
The object animates and returns to its first state, and then the camera flies back
(4 seconds in all). If you press E out of range, nothing happens.

The focus camera of each object is placed so the object fills most of the screen
(the camera uses a 45° field of view, so the distance is chosen from the object's size).

## Bonus: sound effects

The labs have no audio, so this part is **not from the labs**. The project PDF allows
"any additional libraries"; we use the Windows multimedia API (`winmm.lib`,
`mciSendString`), which is part of Windows itself (nothing is downloaded).
`tools/generate_sounds.py` builds every sound from sine waves and noise.

| When | Sound |
|------|-------|
| Walking (player movement) | `footstep` every 0.42 s |
| Walking into a wall or furniture (boundaries) | `bump` |
| Changing the camera view (keys 1–4 or buttons) | `view_click` |
| Switching rooms (F1 / F2) | `whoosh` |
| Light keys F / L / M | `light_click` |
| Always (background music) | `ambience` (16 s seamless loop) |
| Horror mode on | `horror_sting` + looping `heartbeat` (stops when horror is off) |
| Interactions | door `door_creak`, lamp `lamp_buzz`, painting `thud`, clock `clock_chime`, doll `music_box`, chest `chest_open`, mirror `whisper`, alarm clock `alarm_ring` |

If the computer has no sound device the game still runs, just silently.

## Submission

The PDF asks for only the code files in a `.zip` named `[Team name]-[Name of one team member].zip`
(no models or sounds). From this folder, in PowerShell:

```powershell
Compress-Archive -Path main.cpp, sound.cpp, sound.h, shaders.h, shader.h, model.h, mesh.h, stb_image.h, src\glad.c -DestinationPath "TeamName-MemberName.zip"
```

The deadline is **Saturday, December 12, 2026 @ 11:59 PM**. Submit the video as a separate link
in the same form and give the graders access to the drive link.
