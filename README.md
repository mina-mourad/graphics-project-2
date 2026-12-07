# Abandoned Haunted House (DMET 502, Project 2)

An explorable two-room haunted house in OpenGL 4.3 core. It is built only from the
course labs (Lab 2, Lab 3, Lab 4, Lab 4 3D-models template and Lab 5 Lighting).

## Build and run

1. Open `HauntedHouse.sln` in Visual Studio 2022 (toolset v143).
2. Choose **Debug | x64** or **Release | x64** and press **F5**.
   Visual Studio runs the program from this folder, so `models/` is found.
   The build copies `assimp-vc143-mt.dll` next to the .exe.

To run the .exe outside Visual Studio, start it from this folder
(the working directory must contain `models/`).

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
| F | Flashlight on/off |
| Mouse click | The four view buttons at the top |
| Esc | Quit |

The window title shows the room, view, horror state, the `[E]` prompt and the controls,
because the labs have no on-screen text rendering.

## Files

| File | What it is | Lab source |
|------|------------|------------|
| `main.cpp` | Everything: input, player/camera, rooms, interactions, horror, lights, GUI | Labs 2–5 (see comments) |
| `shaders.h` | GLSL: lighting shader, light-cube shader, GUI shader | Lab 5 `6_multiple_lights.cpp`, Lab 2, Lab 3 |
| `shader.h` | Shader class (compiles GLSL strings) | Lab 5 `shader.h` (unchanged) |
| `model.h`, `mesh.h`, `stb_image.h` | Assimp model loading | Lab 4 3D-models template (unchanged) |
| `include/`, `External/`, `lib/`, `src/glad.c`, `assimp-vc143-mt.dll` | GLAD, GLM, GLFW, Assimp | Lab 4 3D-models template |
| `models/` | 23 low-poly `.obj` models + textures | made by `tools/generate_models.py` |
| `tools/generate_models.py` | Offline helper (Python + Pillow) that wrote the models and textures | not part of the C++ program |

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

## Horror mode (H)

The camera shakes. The lamp/candle flickers and turns red. The moon dims. The flashlight
trembles. The painting and clock swing, the door creaks, the TV flashes, the bookshelf
and wardrobe shake, the chair rocks, the doll turns and the mirror pulses red. The
top-right square turns red. Press H again and everything goes back to normal.

## Interactions (E)

Each interactive object has its own range (metres), viewing angle (degrees), camera
position and animation. When you press E in range, the camera flies to the object.
The object animates and returns to its first state, and then the camera flies back
(4 seconds in all). If you press E out of range, nothing happens.
