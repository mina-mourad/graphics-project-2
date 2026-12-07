# Video script: Abandoned Haunted House

The PDF rules for the video:

* **Length:** 2–5 minutes.
* **Recording:** a screen recording of the game being played, with a voice-over.
* **Voice-over content:** the description of the game, its aim, and how to play it.
* **Required order:**
  1. University name and logo
  2. Course name and semester
  3. Project name
  4. Students' names
  5. The rest of the content
  6. Thank you
* **Publishing:** the video may be published online.
* **Submission:** submit it as a separate link in the submission form.

This plan runs about 3½ minutes. Fill in the `[ ]` parts.

**Before recording:**

* Turn the system volume up so the sound effects are heard.
* Run the Release build.
* Maximise the window.

## 1. Title cards (0:00–0:20), no gameplay yet

| Time | On screen | Say |
|------|-----------|-----|
| 0:00 | GUC logo + "German University in Cairo" | "German University in Cairo." |
| 0:05 | "DMET 502 Computer Graphics, Winter 2026" | "DMET 502, Computer Graphics, Winter 2026." |
| 0:10 | "Project 2 – 3D World Navigation: The Abandoned Haunted House" | "Project 2: 3D World Navigation. Our theme is an abandoned haunted house." |
| 0:15 | Team name + `[student names and IDs]` | "By [names]." |

## 2. Description and aim (0:20–0:45)

Start in the living room, third-person view, horror mode off.

> "This is an explorable 3D world built in modern OpenGL with our own shaders. You play
> a visitor walking through an abandoned house with two rooms: a living room and a bedroom.
> The aim of the game is to explore both rooms and find the eight haunted objects.
> Each one reacts when you get close and interact with it. At any moment you can turn on
> horror mode, and the house comes alive."

## 3. How to play: movement and boundaries (0:45–1:05)

* Walk with WASD and turn with the arrow keys.
* Walk into a wall to hear the bump, then walk into the sofa.

> "W, A, S and D move the player, and the arrow keys turn the view. Movement is time-based.
> Each room has boundaries, and the furniture blocks the player too."

## 4. Camera and view buttons (1:05–1:35)

* Press 4 to switch to first person, then press 4 again to go back to third person.
* Press 1, 2 and 3 for the top, front and side views. Walk a little in the top view.
* Click one button with the mouse.

> "The camera is attached to the player. Button four switches between first person and
> third person. Buttons one, two and three show the whole room from the top, front and
> side, and the player can still move in every view. The buttons also work with the mouse,
> and the active one turns dark red."

## 5. Lighting (1:35–1:55)

* Press F, L and M one at a time, then press each again to turn it back.

> "The room uses three kinds of light, calculated in our shaders. The moonlight is a
> directional light, the lamp is a point light, and the flashlight is a spotlight that
> follows the view. F, L and M change each light, and the lamp also flickers on its own."

## 6. Interactions (1:55–2:50)

Living room (F1):

* Show the door, the lamp and the painting.
* Show the clock, and press E once while too far away first.

> "Each object has its own range and viewing angle. Pressing E too far away does nothing.
> Inside the range, the camera flies to the object. The door rotates, the lamp turns red,
> the painting slides and the clock grows. Then everything goes back to how it was."

Press F2 at any time and say "F1 and F2 switch rooms at any time".

Bedroom (F2):

* Show the doll, the chest, the mirror and the alarm clock.

## 7. Horror mode (2:50–3:20)

* Press H in the bedroom, walk around, then press F1 and walk around the living room.
* Press H again to turn it off.

> "H toggles horror mode in any room. The camera shakes and the moon dims. The candle
> flickers, and a ghost light drifts around the room. The doll turns, the chair rocks,
> and the door creaks. A heartbeat plays, and the square in the corner turns red.
> Pressing H again restores everything."

## 8. Bonus sound (mention during the video, or 3:20–3:30)

> "As a bonus, the game has sound effects: footsteps, wall bumps, camera clicks, the
> room-switch whoosh, background music, the horror sting and heartbeat, and a different
> sound for each interaction."

## 9. Thank you (3:30–3:40)

> "Thank you for watching."
