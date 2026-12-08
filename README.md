# Abandoned Haunted House (DMET 502, Project 2) - lab-only version

An explorable two-room haunted house in OpenGL 4.3 core. This branch
(`haunted-house-lab-only`) is a simplified rebuild of the `haunted-house-design`
branch. It uses, as far as possible, code copied from the course labs (Lab 2, Lab 3,
Lab 4 camera, Lab 4 3D-models template, Lab 5 Lighting). Every block in `main.cpp`
names the lab file and lines it comes from, or is marked "Project-specific logic".

## Authorship

`main.cpp` on this branch was written by an AI assistant (Claude) for the team,
by copying and adapting blocks of the five course labs. The earlier
`haunted-house-design` branch and its generated models were also produced with
Claude. The git history records this in the `Co-Authored-By` lines of the commits.

## Build and run

1. Open `HauntedHouse.sln` in Visual Studio 2022 (toolset v143).
2. Choose **Debug | x64** or **Release | x64** and press **F5**.
   Visual Studio runs the program from this folder, so `models/` is found.
   The build copies `assimp-vc143-mt.dll` next to the .exe.

To run the .exe outside Visual Studio, start it from this folder (the working
directory must contain `models/`).

## Controls

| Key | Action |
|-----|--------|
| W / A / S / D | Move (speed x deltaTime) |
| Arrow keys | Look around |
| E | Interact with the object you are looking at (only when close enough) |
| 1 / 2 / 3 | Top / Front / Side view (the player still moves in every view) |
| 4 | Perspective view; press again to toggle first / third person |
| Mouse click | The four view buttons at the top (same as 1-4) |
| F1 / F2 | Living room / Bedroom (any time) |
| H | Horror mode on / off |
| F | Flashlight (spotlight) on / off |
| L | Lamp (point light) on / off |
| Esc | Quit |

The window title shows the room, the view and the horror state, as in
`Lab4Camera.cpp` (the labs have no on-screen text).

## Files

| File | What it is | Source |
|------|------------|--------|
| `main.cpp` | The whole program, including the GLSL shader strings | Labs 2-5, block by block (see comments) |
| `shader.h` | Shader class (compiles GLSL strings) | Lab 5 `shader.h` (unchanged) |
| `model.h`, `mesh.h`, `stb_image.h` | Assimp model loading | Lab 4 3D-models template (unchanged) |
| `include/`, `External/`, `lib/`, `src/glad.c`, `assimp-vc143-mt.dll` | GLAD, GLM, GLFW, Assimp | Lab 4 3D-models template |
| `models/` | 19 models (see below) | Poly Haven (CC0) and `tools/generate_models.py` |
| `tools/generate_models.py` | Offline Python script that made the generated models | kept to show how those models were made |
| `VIDEO_SCRIPT.md` | Plan and voice-over text for the video | - |

## Which lab each part comes from

| Part | Lab source |
|------|------------|
| Window, OpenGL 4.3 core, callbacks | Lab 4 `Lab4Camera.cpp` lines 431-460 |
| Camera globals, `updateCameraVectors`, `clampPitch`, `framebufferSizeCallback` | `Lab4Camera.cpp` lines 13-42, 256-272, 277-281, 305-310 |
| WASD + arrow keys with deltaTime | `Lab4Camera.cpp` `processInput` lines 384-406 |
| Key presses (`GLFW_PRESS` + `switch`) | `Lab4Camera.cpp` `keyCallback` lines 359-381 |
| `glm::lookAt`, `glm::ortho`, `glm::perspective` | `Lab4Camera.cpp` lines 525-537 |
| Window-title text | `Lab4Camera.cpp` lines 602-611 |
| `Model` loading and drawing | Lab 4 template `main.cpp` lines 95, 116-123 |
| Lighting shader (directional, point, spot) | Lab 5 `6_multiple_lights.cpp` lines 64-230 |
| Light cube shader and lamp cube | `6_multiple_lights.cpp` lines 233-255, 367-374, 487-499 |
| Spotlight angles 12.5 / 17.5 | Lab 5 `5_3_light_casters_spot.cpp` lines 350-351 |
| Attenuation 1 / 0.09 / 0.032 | Lab 5 manual, attenuation table ("50 (lab)" row) |
| GUI shader, mouse callback, `pointInTriangle`, cursor to NDC, highlight | Lab 3 `main.cpp` lines 17, 21-51, 106-133, 252-281 |
| Two VAOs + one EBO for the GUI quads | Lab 3 `2vs.cpp` lines 212-245 |
| `sin(t)` motion and translate / rotate / scale | Lab 2 `main.cpp` lines 153-154, 168-170 |

Changes to the Lab 5 lighting shader: the two sampler names
(`texture_diffuse1`, `texture_specular1`, the names Lab 4 `mesh.h` line 64 sets),
the 9 `texture()` calls that use them, and `#define NR_POINT_LIGHTS 1`. Nothing else.

Project-specific logic (no lab equivalent, marked in the code): the room data,
the view and room switching, staying inside the room, the interaction test and
timer, the object camera, the horror switches and the GUI layout.

## Models

The program loads every model at run time with the Lab 4 `Model` class (Assimp),
just like the backpack in the Lab 4 template.

**From [Poly Haven](https://polyhaven.com) (CC0 licence, 1k glTF):**
`wall_clock`, `wooden_bookshelf_worn`, `Sofa_01`, `fancy_picture_frame_02`,
`CoffeeTable_01`, `Television_01`, `GothicBed_01`, `wooden_crate_01`,
`ornate_mirror_01`, `ClassicConsole_01`, `Rockingchair_01`.

**Generated earlier with `tools/generate_models.py`** (no suitable free model with
a simple node structure was found yet, so these were kept): `living_door`,
`living_floor_lamp`, `bedroom_doll`, `bedroom_wardrobe`, `bedroom_alarm_clock`,
`player`, and the two room shells `living_room_shell`, `bedroom_shell`.

Lab 4 `model.h` ignores the node transforms in a model file, so only models without
node transforms can be used. Poly Haven models have no specular map, so the
specular sampler reads whatever texture is bound; this only changes the highlights.

## What is in each room

| Room | 8 models | Interactive (range, angle, animation) | Horror |
|------|----------|---------------------------------------|--------|
| Living room (F1) | door, wall clock, bookshelf, sofa, floor lamp, painting, coffee table, TV | door (2.5 m, 40°, rotation), floor lamp (2.3 m, 45°, light colour), painting (2.6 m, 40°, translation), wall clock (2.6 m, 40°, scaling) | clock spins, painting sways |
| Bedroom (F2) | bed, doll, chest, wardrobe, mirror, desk, rocking chair, alarm clock | doll (2.3 m, 40°, rotation), chest (2.2 m, 45°, translation), mirror (2.2 m, 40°, light colour), alarm clock (1.9 m, 45°, scaling) | doll spins, chair rocks |

No model is used twice. The player model is drawn in third person and in the
top, front and side views.

## Lighting (Lab 5)

* Directional: blue moonlight
* Point light: warm lamp (living room floor lamp, bedroom desk light); L turns it on/off
* Spotlight: the player's flashlight, at the player's eyes, pointing where the player looks; F turns it on/off
* Animated: the lamp flickers in horror mode; the lamp and mirror interactions turn the point light red and back

## Interactions (E)

The test is the Lab 5 spotlight-cone maths on the CPU: the object must be closer
than its range, and the angle between where the player looks and the object must be
smaller than its viewing angle. Then the camera jumps to the object's own camera,
the object animates with `sin(PI * t / 4)` (0 at the start, 1 in the middle, 0 at
the end), so after 4 seconds it is exactly back in its first state, and the camera
returns to the player. Pressing E out of range does nothing.

## Horror mode (H)

The camera shakes (one `sin` wave), the lamp flickers, and four objects move on
their own (doll and wall clock spin, rocking chair rocks, painting sways). The
top-right square turns red. Press H again and everything is exactly as before
(the original values are never changed, only the drawn matrices and light values).

## Submission

The PDF asks for only the code files in a `.zip` named `[Team name]-[Name of one team member].zip`
(no models). From this folder, in PowerShell:

```powershell
Compress-Archive -Path main.cpp, shader.h, model.h, mesh.h, stb_image.h, src\glad.c -DestinationPath "TeamName-MemberName.zip"
```

The deadline is **Saturday, December 12, 2026 @ 11:59 PM**. Submit the video as a separate link
in the same form and give the graders access to the drive link.
