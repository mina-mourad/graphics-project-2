// =====================================================================
//  DMET 502 Computer Graphics - Project 2: 3D World Navigation
//  Theme: an abandoned haunted house with two rooms
//     Room 1 (F1): abandoned living room
//     Room 2 (F2): abandoned bedroom
//
//  Built only from the course labs:
//     Lab 2  - main.cpp            : shader + VAO/VBO basics, transform/tint uniforms
//     Lab 3  - main.cpp, notes      : EBO, keyboard + mouse callbacks, cursor -> NDC
//     Lab 4  - Lab4Camera.cpp       : yaw/pitch camera, arrow keys, deltaTime, ortho vs
//                                     perspective, window title text
//     Lab 4  - 3D models template   : Model / Mesh classes (Assimp) + stb_image
//     Lab 5  - Lighting             : Phong, lighting maps, directional / point / spot
//                                     lights, multiple lights, shader.h
//
//  Controls (also shown in the window title):
//     W/A/S/D  move              Arrow keys  look around
//     E        interact          1/2/3       top / front / side view
//     4        perspective view (press again: first <-> third person)
//     F1 / F2  living room / bedroom
//     H        horror mode       F           flashlight on/off
//     L        lamp on/off       M           moonlight bright/dim
//     Mouse    click the on-screen view buttons
//     Esc      quit
//
//  Bonus: sound effects (sound.h / sound.cpp) - NOT from the labs, see sound.h.
// =====================================================================
#include <glad/glad.h>
#include <GLFW/glfw3.h>

#include <glm/glm.hpp>
#include <glm/gtc/matrix_transform.hpp>
#include <glm/gtc/type_ptr.hpp>

#include <iostream>
#include <string>
#include <vector>
#include <cstdio>
#include <cmath>

#include "shader.h"    // Lab 5 - shader.h (compiles GLSL strings)
#include "model.h"     // Lab 4 - model.h + mesh.h (Assimp model loading)
#include "shaders.h"   // our GLSL source strings (adapted from Lab 5 / Lab 2 / Lab 3)
#include "sound.h"     // bonus sound effects (NOT from the labs)

// ---------------------------------------------------------------------
// Window
// Source: Lab 4 - Lab4Camera.cpp (g_screenWidth / g_screenHeight)
// ---------------------------------------------------------------------
int screenWidth = 1280;
int screenHeight = 720;

// ---------------------------------------------------------------------
// Views (the four on-screen buttons)
// ---------------------------------------------------------------------
const int VIEW_TOP = 0;
const int VIEW_FRONT = 1;
const int VIEW_SIDE = 2;
const int VIEW_PERSPECTIVE = 3;
int currentView = VIEW_PERSPECTIVE;
bool thirdPerson = true;          // inside the perspective view: first or third person

// ---------------------------------------------------------------------
// Player (the camera is attached to the player)
// Source: Lab 4 - Lab4Camera.cpp (g_yaw, g_pitch, updateCameraVectors, ARROW_TURN_SPEED)
// Adapted: the player walks on the floor, so W/S use the front vector
//          without its y part (no flying).
// ---------------------------------------------------------------------
glm::vec3 playerPosition(0.0f, 0.0f, 3.5f);   // feet position
float playerYaw = -90.0f;
float playerPitch = -8.0f;
glm::vec3 playerFront(0.0f, 0.0f, -1.0f);
glm::vec3 playerRight(1.0f, 0.0f, 0.0f);
const glm::vec3 WORLD_UP(0.0f, 1.0f, 0.0f);

const float MOVE_SPEED = 2.5f;          // metres per second
const float ARROW_TURN_SPEED = 90.0f;   // degrees per second
const float EYE_HEIGHT = 1.6f;
const float PLAYER_RADIUS = 0.3f;

// timing (Source: Lab 5 - deltaTime / lastFrame)
float deltaTime = 0.0f;
float lastFrame = 0.0f;

// ---------------------------------------------------------------------
// Effects
// ---------------------------------------------------------------------
bool horrorMode = false;
bool flashlightOn = true;   // F key: spotlight
bool lampOn = true;         // L key: point light 0 (lamp / candle)
bool moonBright = true;     // M key: directional light strength

// sound timers (bonus)
float footstepTimer = 0.0f;       // time until the next footstep sound
float bumpCooldown = 0.0f;        // so the wall bump does not repeat every frame
const float FOOTSTEP_INTERVAL = 0.42f;

// animation types used for interactions and horror effects
const int ANIM_NONE = 0;
const int ANIM_ROTATE = 1;      // turn around the y axis
const int ANIM_TRANSLATE = 2;   // move
const int ANIM_SCALE = 3;       // grow
const int ANIM_COLOR = 4;       // change colour (tint)
const int ANIM_SWING = 5;       // horror: swing left and right
const int ANIM_SHAKE = 6;       // horror: tremble
const int ANIM_ROCK = 7;        // horror: rock back and forth
const int ANIM_FLICKER = 8;     // horror: flash bright / dark
const int ANIM_CREAK = 9;       // horror: a door creaks open and shut

// ---------------------------------------------------------------------
// One imported model placed in a room
// Source: Lab 4 - 3D models template main.cpp ("to move the model":
//         translate + scale, then ourModel.Draw(ourShader))
// ---------------------------------------------------------------------
struct SceneObject
{
    std::string name;
    Model* model;
    glm::vec3 position;
    float rotationY;              // degrees
    float scale;
    glm::vec2 blockHalfSize;      // the player cannot walk into this box (0,0 = walk through)

    // interaction with the E key
    bool interactive;
    std::string prompt;           // shown in the window title, e.g. "Open the door"
    float interactRange;          // player must be closer than this (metres)
    float interactAngle;          // and look at the object within this angle (degrees)
    glm::vec3 focusCameraPosition;// where the camera flies to during the interaction
    glm::vec3 focusTarget;        // what the camera looks at (also the object's centre)
    int interactAnimation;        // ANIM_ROTATE / TRANSLATE / SCALE / COLOR
    float interactAmount;         // degrees, metres or extra size
    glm::vec3 interactVector;     // move direction or tint colour
    std::string sound;            // bonus: sound played when the interaction starts

    // horror mode animation (H key)
    int horrorAnimation;
};

struct Room
{
    std::string name;
    Model* shell;                 // floor, walls and ceiling (an imported model too)
    float halfWidth;              // room goes from -halfWidth to +halfWidth on x
    float halfDepth;              // and from -halfDepth to +halfDepth on z
    float height;
    glm::vec3 playerStart;
    float playerStartYaw;
    std::vector<SceneObject> objects;

    // lights of this room
    glm::vec3 moonDirection;
    glm::vec3 pointLightPosition[2];
    glm::vec3 pointLightColor[2];
    int pointLightObject[2];      // object whose interaction changes this light (-1 = none)
    float lampBulbSize;           // size of the glowing cube drawn at light 0
};

Room rooms[2];
const int LIVING_ROOM = 0;
const int BEDROOM = 1;
int currentRoom = LIVING_ROOM;

// interaction state
bool interacting = false;
int interactObject = -1;
float interactTime = 0.0f;
const float INTERACT_DURATION = 4.0f;    // seconds (camera flies in, object animates, camera flies back)
const float CAMERA_FLY_TIME = 0.8f;

// a short message for the window title (e.g. "Nothing to interact with")
std::string statusMessage = "";
float statusMessageTime = 0.0f;

// GUI buttons (pixel coordinates, origin bottom-left), filled every frame
const float BUTTON_WIDTH = 64.0f;
const float BUTTON_HEIGHT = 44.0f;
const float BUTTON_GAP = 10.0f;
const float PI = 3.14159265f;

// =====================================================================
// Player helpers
// =====================================================================

// Source: Lab 4 - Lab4Camera.cpp updateCameraVectors()
void updatePlayerVectors()
{
    glm::vec3 front;
    front.x = cos(glm::radians(playerYaw)) * cos(glm::radians(playerPitch));
    front.y = sin(glm::radians(playerPitch));
    front.z = sin(glm::radians(playerYaw)) * cos(glm::radians(playerPitch));
    playerFront = glm::normalize(front);
    playerRight = glm::normalize(glm::cross(playerFront, WORLD_UP));
}

// the front direction flattened onto the floor (used for walking)
glm::vec3 getFlatFront()
{
    return glm::normalize(glm::vec3(playerFront.x, 0.0f, playerFront.z));
}

// returns true if the player standing at this position would be inside a piece of furniture
bool isBlocked(glm::vec3 position)
{
    Room& room = rooms[currentRoom];
    for (unsigned int i = 0; i < room.objects.size(); i++)
    {
        SceneObject& obj = room.objects[i];
        if (obj.blockHalfSize.x <= 0.0f)
            continue;
        float dx = fabs(position.x - obj.position.x);
        float dz = fabs(position.z - obj.position.z);
        if (dx < obj.blockHalfSize.x + PLAYER_RADIUS && dz < obj.blockHalfSize.y + PLAYER_RADIUS)
            return true;
    }
    return false;
}

// moves the player, keeping it inside the room boundaries (left/right/forward/backward)
// returns true if a wall or furniture stopped the player (used for the bump sound)
bool movePlayer(glm::vec3 step)
{
    Room& room = rooms[currentRoom];
    glm::vec3 oldPosition = playerPosition;

    // try x and z separately so the player slides along furniture
    glm::vec3 next = playerPosition;
    next.x += step.x;
    if (!isBlocked(next))
        playerPosition.x = next.x;
    next = playerPosition;
    next.z += step.z;
    if (!isBlocked(next))
        playerPosition.z = next.z;

    // room boundaries
    float maxX = room.halfWidth - PLAYER_RADIUS;
    float maxZ = room.halfDepth - PLAYER_RADIUS;
    playerPosition.x = glm::clamp(playerPosition.x, -maxX, maxX);
    playerPosition.z = glm::clamp(playerPosition.z, -maxZ, maxZ);

    // stopped: we moved less than a third of the step we wanted
    float wanted = glm::length(step);
    float moved = glm::length(playerPosition - oldPosition);
    return wanted > 0.0f && moved < wanted * 0.3f;
}

void switchRoom(int roomIndex)
{
    currentRoom = roomIndex;
    playerPosition = rooms[roomIndex].playerStart;
    playerYaw = rooms[roomIndex].playerStartYaw;
    playerPitch = -8.0f;
    updatePlayerVectors();
    interacting = false;
    interactObject = -1;
}

void showMessage(const std::string& text)
{
    statusMessage = text;
    statusMessageTime = 2.0f;
}

// =====================================================================
// Interaction (E key)
// Each object has its own range (distance) and viewing angle.
// =====================================================================
int findInteractableObject()
{
    Room& room = rooms[currentRoom];
    glm::vec3 flatFront = getFlatFront();
    int bestObject = -1;
    float bestAngle = 1000.0f;

    for (unsigned int i = 0; i < room.objects.size(); i++)
    {
        SceneObject& obj = room.objects[i];
        if (!obj.interactive)
            continue;

        glm::vec3 toObject = obj.focusTarget - playerPosition;
        toObject.y = 0.0f;
        float distance = glm::length(toObject);
        if (distance > obj.interactRange || distance < 0.001f)
            continue;

        float cosAngle = glm::dot(flatFront, glm::normalize(toObject));
        float angle = glm::degrees(acos(glm::clamp(cosAngle, -1.0f, 1.0f)));
        if (angle > obj.interactAngle)
            continue;

        if (angle < bestAngle)   // the object closest to the crosshair wins
        {
            bestAngle = angle;
            bestObject = i;
        }
    }
    return bestObject;
}

void tryToInteract()
{
    if (interacting)
        return;
    int objectIndex = findInteractableObject();
    if (objectIndex < 0)
    {
        showMessage("Nothing to interact with here - get closer and look at an object");
        return;
    }
    interacting = true;
    interactObject = objectIndex;
    interactTime = 0.0f;
    playSound(rooms[currentRoom].objects[objectIndex].sound.c_str());   // bonus sound
}

// 0 -> 1 -> 0 over the interaction, so every object returns to its initial state
float getInteractionAmount()
{
    return sin(PI * interactTime / INTERACT_DURATION);
}

// how far the camera has flown towards the focus position (0 = normal camera, 1 = focus)
float getCameraBlend()
{
    float toStart = interactTime / CAMERA_FLY_TIME;
    float toEnd = (INTERACT_DURATION - interactTime) / CAMERA_FLY_TIME;
    float blend = glm::clamp(glm::min(toStart, toEnd), 0.0f, 1.0f);
    return blend * blend * (3.0f - 2.0f * blend);   // smooth start and stop
}

// =====================================================================
// Input
// Source: Lab 3 - main.cpp keyCallback() / mouseButtonCallback()
//         Lab 4 - Lab4Camera.cpp processInput() (deltaTime movement + arrow keys)
// =====================================================================
void selectView(int view)
{
    if (view == VIEW_PERSPECTIVE && currentView == VIEW_PERSPECTIVE)
        thirdPerson = !thirdPerson;     // button 4 toggles first / third person
    currentView = view;
    playSound("view_click");            // bonus sound
}

void toggleHorror()
{
    horrorMode = !horrorMode;
    if (horrorMode)
    {
        playSound("horror_sting");      // bonus sounds
        loopSound("heartbeat");
    }
    else
    {
        stopSound("heartbeat");
    }
}

void keyCallback(GLFWwindow* window, int key, int scancode, int action, int mods)
{
    if (action != GLFW_PRESS)    // single presses only (Lab 3 notes: GLFW_PRESS = once per click)
        return;

    if (key == GLFW_KEY_ESCAPE) glfwSetWindowShouldClose(window, true);
    if (key == GLFW_KEY_1) selectView(VIEW_TOP);
    if (key == GLFW_KEY_2) selectView(VIEW_FRONT);
    if (key == GLFW_KEY_3) selectView(VIEW_SIDE);
    if (key == GLFW_KEY_4) selectView(VIEW_PERSPECTIVE);
    if (key == GLFW_KEY_F1) { switchRoom(LIVING_ROOM); playSound("whoosh"); }
    if (key == GLFW_KEY_F2) { switchRoom(BEDROOM); playSound("whoosh"); }
    if (key == GLFW_KEY_H) toggleHorror();
    // light keys: each light's intensity can be changed from the keyboard
    if (key == GLFW_KEY_F) { flashlightOn = !flashlightOn; playSound("light_click"); }
    if (key == GLFW_KEY_L) { lampOn = !lampOn; playSound("light_click"); }
    if (key == GLFW_KEY_M) { moonBright = !moonBright; playSound("light_click"); }
    if (key == GLFW_KEY_E) tryToInteract();
}

// the centre of on-screen button number i (pixels, origin bottom-left)
glm::vec2 getButtonCenter(int i)
{
    float totalWidth = 4.0f * BUTTON_WIDTH + 3.0f * BUTTON_GAP;
    float firstX = screenWidth / 2.0f - totalWidth / 2.0f + BUTTON_WIDTH / 2.0f;
    return glm::vec2(firstX + i * (BUTTON_WIDTH + BUTTON_GAP), screenHeight - 12.0f - BUTTON_HEIGHT / 2.0f);
}

// Source: Lab 3 - main.cpp mouseButtonCallback() + the cursor position test
// Adapted: a point-in-rectangle test instead of point-in-triangle
void mouseButtonCallback(GLFWwindow* window, int button, int action, int mods)
{
    if (button != GLFW_MOUSE_BUTTON_LEFT || action != GLFW_PRESS)
        return;

    double mouseX, mouseY;
    glfwGetCursorPos(window, &mouseX, &mouseY);
    float x = (float)mouseX;
    float y = screenHeight - (float)mouseY;   // GLFW's y goes down, ours goes up

    for (int i = 0; i < 4; i++)
    {
        glm::vec2 center = getButtonCenter(i);
        if (fabs(x - center.x) < BUTTON_WIDTH / 2.0f && fabs(y - center.y) < BUTTON_HEIGHT / 2.0f)
            selectView(i);
    }
}

void processInput(GLFWwindow* window)
{
    if (interacting)   // the camera is busy showing the interaction
        return;

    // Source: Lab 4 - Lab4Camera.cpp (W/A/S/D with speed * deltaTime)
    float speed = MOVE_SPEED * deltaTime;
    glm::vec3 flatFront = getFlatFront();
    glm::vec3 step(0.0f);
    if (glfwGetKey(window, GLFW_KEY_W) == GLFW_PRESS) step += flatFront * speed;
    if (glfwGetKey(window, GLFW_KEY_S) == GLFW_PRESS) step -= flatFront * speed;
    if (glfwGetKey(window, GLFW_KEY_D) == GLFW_PRESS) step += playerRight * speed;
    if (glfwGetKey(window, GLFW_KEY_A) == GLFW_PRESS) step -= playerRight * speed;
    bool hitSomething = movePlayer(step);

    // bonus sounds: footsteps while walking, a thud when walking into a wall
    bumpCooldown -= deltaTime;
    if (hitSomething && bumpCooldown <= 0.0f)
    {
        playSound("bump");
        bumpCooldown = 0.8f;
    }
    if (glm::length(step) > 0.0f && !hitSomething)
    {
        footstepTimer -= deltaTime;
        if (footstepTimer <= 0.0f)
        {
            playSound("footstep");
            footstepTimer = FOOTSTEP_INTERVAL;
        }
    }
    else
    {
        footstepTimer = 0.0f;   // the first step sounds right away
    }

    // Source: Lab 4 - Lab4Camera.cpp (arrow keys change yaw / pitch, clampPitch)
    float turn = ARROW_TURN_SPEED * deltaTime;
    if (glfwGetKey(window, GLFW_KEY_LEFT) == GLFW_PRESS)  playerYaw -= turn;
    if (glfwGetKey(window, GLFW_KEY_RIGHT) == GLFW_PRESS) playerYaw += turn;
    if (glfwGetKey(window, GLFW_KEY_UP) == GLFW_PRESS)    playerPitch += turn;
    if (glfwGetKey(window, GLFW_KEY_DOWN) == GLFW_PRESS)  playerPitch -= turn;
    if (playerPitch > 60.0f) playerPitch = 60.0f;
    if (playerPitch < -60.0f) playerPitch = -60.0f;
    updatePlayerVectors();
}

// Source: Lab 4 - Lab4Camera.cpp framebufferSizeCallback()
void framebufferSizeCallback(GLFWwindow* window, int width, int height)
{
    screenWidth = width;
    screenHeight = height;
    glViewport(0, 0, width, height);
}

// =====================================================================
// Camera for the current view
// Source: Lab 4 - Lab4Camera.cpp (glm::lookAt, glm::ortho vs glm::perspective)
// Top/front/side use an orthographic camera far outside the room. Its near
// plane starts just past the closest wall (or the ceiling), so that wall is
// cut away and the whole room is framed.
// =====================================================================
glm::vec3 getCameraShake(float time)
{
    if (!horrorMode)
        return glm::vec3(0.0f);
    return glm::vec3(sin(time * 37.0f) * 0.025f + sin(time * 13.0f) * 0.015f,
                     sin(time * 41.0f) * 0.02f,
                     cos(time * 29.0f) * 0.02f);
}

void computeCamera(float time, glm::vec3& eye, glm::mat4& view, glm::mat4& projection)
{
    Room& room = rooms[currentRoom];
    float aspect = (screenHeight > 0) ? (float)screenWidth / (float)screenHeight : 1.0f;
    glm::vec3 target;
    glm::vec3 up = WORLD_UP;
    bool orthographic = true;
    float halfHeight = 1.0f, nearPlane = 0.1f;
    const float DISTANCE = 20.0f;

    if (currentView == VIEW_TOP)
    {
        eye = glm::vec3(0.0f, DISTANCE, 0.0f);
        target = glm::vec3(0.0f, 0.0f, 0.0f);
        up = glm::vec3(0.0f, 0.0f, -1.0f);            // back wall at the top of the screen
        halfHeight = glm::max(room.halfDepth, room.halfWidth / aspect) + 0.4f;
        nearPlane = DISTANCE - room.height + 0.05f;   // cuts the ceiling away
    }
    else if (currentView == VIEW_FRONT)
    {
        eye = glm::vec3(0.0f, room.height / 2.0f, DISTANCE);
        target = glm::vec3(0.0f, room.height / 2.0f, 0.0f);
        halfHeight = glm::max(room.height / 2.0f, room.halfWidth / aspect) + 0.4f;
        nearPlane = DISTANCE - room.halfDepth + 0.25f; // cuts the front wall away
    }
    else if (currentView == VIEW_SIDE)
    {
        eye = glm::vec3(DISTANCE, room.height / 2.0f, 0.0f);
        target = glm::vec3(0.0f, room.height / 2.0f, 0.0f);
        halfHeight = glm::max(room.height / 2.0f, room.halfDepth / aspect) + 0.4f;
        nearPlane = DISTANCE - room.halfWidth + 0.25f; // cuts the right wall away
    }
    else
    {
        orthographic = false;
        if (thirdPerson)
        {
            // behind and over the right shoulder, the upper body stays visible
            eye = playerPosition + glm::vec3(0.0f, 2.3f, 0.0f) - getFlatFront() * 2.6f + playerRight * 0.6f;
            eye.x = glm::clamp(eye.x, -room.halfWidth + 0.15f, room.halfWidth - 0.15f);
            eye.z = glm::clamp(eye.z, -room.halfDepth + 0.15f, room.halfDepth - 0.15f);
        }
        else
        {
            eye = playerPosition + glm::vec3(0.0f, EYE_HEIGHT, 0.0f);   // the player's eyes
        }
        target = eye + playerFront;
    }

    // interaction: fly to the object's own camera position and look at it
    if (interacting)
    {
        SceneObject& obj = room.objects[interactObject];
        float blend = getCameraBlend();
        if (blend > 0.0f)
        {
            if (orthographic)    // start the flight from in front of the player
            {
                eye = playerPosition + glm::vec3(0.0f, EYE_HEIGHT, 0.0f);
                target = eye + playerFront;
                up = WORLD_UP;
                orthographic = false;
            }
            eye = glm::mix(eye, obj.focusCameraPosition, blend);
            target = glm::mix(target, obj.focusTarget, blend);
        }
    }

    // horror: the camera shakes slightly
    glm::vec3 shake = getCameraShake(time);
    eye += shake;
    target += shake;

    view = glm::lookAt(eye, target, up);
    if (orthographic)
    {
        float halfWidth = halfHeight * aspect;
        projection = glm::ortho(-halfWidth, halfWidth, -halfHeight, halfHeight, nearPlane, DISTANCE + 25.0f);
    }
    else
    {
        projection = glm::perspective(glm::radians(45.0f), aspect, 0.05f, 100.0f);
    }
}

// =====================================================================
// Lights
// Source: Lab 5 - 6_multiple_lights.cpp (one directional, point lights, one spotlight)
//         Lab 5 - 3_materials.cpp (light colour changing with sin(glfwGetTime()))
// =====================================================================
// where the light of point light 1 is this frame. In horror mode it leaves its
// place and drifts slowly around the room at head height (a "ghost light").
// Source: Lab 5 - 6_multiple_lights.cpp (pointLightPositions) + Lab 2 (sin(t) motion)
glm::vec3 getGhostLightPosition(float time)
{
    Room& room = rooms[currentRoom];
    if (!horrorMode)
        return room.pointLightPosition[1];
    return glm::vec3(room.halfWidth * 0.6f * sin(time * 0.45f),
                     1.9f + 0.3f * sin(time * 1.3f),
                     room.halfDepth * 0.6f * sin(time * 0.9f));
}

void setLights(Shader& shader, float time, glm::vec3 viewPosition, glm::vec3& lampColorOut, glm::vec3& ghostColorOut)
{
    Room& room = rooms[currentRoom];
    float amount = interacting ? getInteractionAmount() : 0.0f;

    shader.setVec3("viewPos", viewPosition);
    shader.setFloat("material.shininess", 32.0f);

    // ---- directional light: dim blue moonlight through the window ----
    // Source: Lab 5 - 5_1_light_casters_directional.cpp
    float moonStrength = moonBright ? 1.0f : 0.3f;      // M key: bright / dim moon
    if (horrorMode)
        moonStrength *= 0.35f;                           // horror: the moon fades
    shader.setVec3("dirLight.direction", room.moonDirection);
    shader.setVec3("dirLight.ambient", glm::vec3(0.09f, 0.10f, 0.15f) * moonStrength);
    shader.setVec3("dirLight.diffuse", glm::vec3(0.20f, 0.26f, 0.42f) * moonStrength);
    shader.setVec3("dirLight.specular", glm::vec3(0.25f, 0.30f, 0.45f) * moonStrength);

    // ---- point light 0: warm yellow lamp / candle ----
    // Source: Lab 5 - 5_2_light_casters_point.cpp (attenuation)
    glm::vec3 lampColor = room.pointLightColor[0];
    float lampIntensity = 0.92f + 0.08f * sin(time * 11.0f) * sin(time * 5.3f);   // small natural flicker
    if (horrorMode)
    {
        // strong flicker: the light goes almost off for short moments
        float flicker = sin(time * 23.0f) * sin(time * 7.3f) * sin(time * 2.1f);
        lampIntensity = (flicker > -0.12f) ? 0.85f + 0.15f * sin(time * 50.0f) : 0.06f;
        lampColor = glm::mix(lampColor, glm::vec3(1.0f, 0.35f, 0.2f), 0.5f);
    }
    if (interacting && interactObject == room.pointLightObject[0])
    {
        // lamp interaction: the light turns blood red and brighter
        lampColor = glm::mix(lampColor, glm::vec3(1.0f, 0.08f, 0.05f), amount);
        lampIntensity += amount * 0.8f;
    }
    if (!lampOn)   // L key: lamp switched off (its interaction still lights it up red)
        lampIntensity = (interactObject == room.pointLightObject[0]) ? amount * 1.8f : 0.0f;
    lampColorOut = lampColor * lampIntensity;
    shader.setVec3("pointLights[0].position", room.pointLightPosition[0]);
    shader.setVec3("pointLights[0].ambient", lampColor * lampIntensity * 0.12f);
    shader.setVec3("pointLights[0].diffuse", lampColor * lampIntensity * 1.3f);
    shader.setVec3("pointLights[0].specular", lampColor * lampIntensity * 0.7f);
    shader.setFloat("pointLights[0].constant", 1.0f);
    shader.setFloat("pointLights[0].linear", 0.14f);       // range about 32 m (Lab 5 table)
    shader.setFloat("pointLights[0].quadratic", 0.07f);

    // ---- point light 1: cold TV glow (living room) / ghost glow (bedroom) ----
    // horror: it turns into a pale "ghost light" that wanders around the room and pulses
    glm::vec3 glowColor = room.pointLightColor[1];
    float glowIntensity = 1.0f;
    if (horrorMode)
    {
        glowColor = glm::vec3(0.35f, 0.6f, 0.8f);
        glowIntensity = 1.2f + 0.8f * sin(time * 2.5f) * sin(time * 0.7f);
    }
    if (interacting && interactObject == room.pointLightObject[1])
    {
        glowColor = glm::mix(glowColor, glm::vec3(1.0f, 0.05f, 0.05f), amount);
        glowIntensity += amount * 1.5f;
    }
    ghostColorOut = glowColor * glowIntensity;
    shader.setVec3("pointLights[1].position", getGhostLightPosition(time));
    shader.setVec3("pointLights[1].ambient", glowColor * glowIntensity * 0.05f);
    shader.setVec3("pointLights[1].diffuse", glowColor * glowIntensity);
    shader.setVec3("pointLights[1].specular", glowColor * glowIntensity * 0.5f);
    shader.setFloat("pointLights[1].constant", 1.0f);
    // range about 13 m normally; the wandering ghost light reaches further (about 32 m)
    // Source: Lab 5 - 5_2_light_casters_point.cpp attenuation table
    shader.setFloat("pointLights[1].linear", horrorMode ? 0.14f : 0.35f);
    shader.setFloat("pointLights[1].quadratic", horrorMode ? 0.07f : 0.44f);

    // ---- spotlight: the player's flashlight ----
    // Source: Lab 5 - 5_3_light_casters_spot.cpp (spotLight on camera.Position / camera.Front)
    glm::vec3 flashlightPosition = playerPosition + glm::vec3(0.0f, 1.5f, 0.0f);
    glm::vec3 flashlightDirection = playerFront;
    float flashlightIntensity = flashlightOn ? 1.0f : 0.0f;
    if (horrorMode)
    {
        // the beam trembles and loses power
        flashlightDirection += glm::vec3(0.04f * sin(time * 2.7f), 0.03f * sin(time * 3.9f), 0.04f * cos(time * 2.2f));
        flashlightIntensity *= 0.7f + 0.3f * sin(time * 17.0f) * sin(time * 3.7f);
    }
    shader.setVec3("spotLight.position", flashlightPosition);
    shader.setVec3("spotLight.direction", flashlightDirection);
    shader.setVec3("spotLight.ambient", 0.0f, 0.0f, 0.0f);
    shader.setVec3("spotLight.diffuse", glm::vec3(1.0f, 0.95f, 0.8f) * flashlightIntensity);
    shader.setVec3("spotLight.specular", glm::vec3(0.8f, 0.8f, 0.7f) * flashlightIntensity);
    shader.setFloat("spotLight.constant", 1.0f);
    shader.setFloat("spotLight.linear", 0.09f);
    shader.setFloat("spotLight.quadratic", 0.032f);
    shader.setFloat("spotLight.cutOff", glm::cos(glm::radians(14.0f)));
    shader.setFloat("spotLight.outerCutOff", glm::cos(glm::radians(21.0f)));
}

// =====================================================================
// Object animation (interactions + horror)
// Source: Lab 2 - main.cpp (time-based translate / rotate / scale and tint with sin(t))
//         Lab 4 - 3D models template main.cpp (model matrix for each model)
// =====================================================================
glm::mat4 getObjectMatrix(int objectIndex, float time)
{
    SceneObject& obj = rooms[currentRoom].objects[objectIndex];
    glm::vec3 position = obj.position;
    float angleY = obj.rotationY;
    float tiltZ = 0.0f;     // swing (around the object's own front axis)
    float tiltX = 0.0f;     // rock (around the object's own side axis)
    float scale = obj.scale;

    // horror mode: objects move slowly on their own
    if (horrorMode)
    {
        if (obj.horrorAnimation == ANIM_SWING)  tiltZ = 10.0f * sin(time * 2.2f);
        if (obj.horrorAnimation == ANIM_ROCK)   tiltX = 8.0f * sin(time * 3.0f);
        if (obj.horrorAnimation == ANIM_ROTATE) angleY += 25.0f * time;          // slowly turns around
        if (obj.horrorAnimation == ANIM_SHAKE)
        {
            position.x += 0.015f * sin(time * 45.0f);
            position.z += 0.015f * cos(time * 39.0f);
        }
        if (obj.horrorAnimation == ANIM_CREAK)       // the door creaks open and shut
            angleY -= 22.0f * (0.5f + 0.5f * sin(time * 0.9f));
    }

    // interaction: the object reacts, then returns to its initial state
    if (interacting && interactObject == objectIndex)
    {
        float amount = getInteractionAmount();
        if (obj.interactAnimation == ANIM_ROTATE)    angleY += obj.interactAmount * amount;
        if (obj.interactAnimation == ANIM_TRANSLATE) position += obj.interactVector * obj.interactAmount * amount;
        if (obj.interactAnimation == ANIM_SCALE)     scale *= 1.0f + obj.interactAmount * amount;
    }

    glm::mat4 model = glm::mat4(1.0f);
    model = glm::translate(model, position);
    model = glm::rotate(model, glm::radians(angleY), glm::vec3(0.0f, 1.0f, 0.0f));
    model = glm::rotate(model, glm::radians(tiltZ), glm::vec3(0.0f, 0.0f, 1.0f));
    model = glm::rotate(model, glm::radians(tiltX), glm::vec3(1.0f, 0.0f, 0.0f));
    model = glm::scale(model, glm::vec3(scale));
    return model;
}

glm::vec3 getObjectTint(int objectIndex, float time)
{
    SceneObject& obj = rooms[currentRoom].objects[objectIndex];
    glm::vec3 tint(1.0f);

    if (horrorMode && obj.horrorAnimation == ANIM_FLICKER)
        tint = (sin(time * 31.0f) * sin(time * 5.0f) > 0.0f) ? glm::vec3(1.6f, 1.7f, 2.0f) : glm::vec3(0.3f);
    if (horrorMode && obj.horrorAnimation == ANIM_COLOR)
        tint = glm::mix(glm::vec3(1.0f), glm::vec3(1.8f, 0.4f, 0.4f), 0.5f + 0.5f * sin(time * 3.0f));

    if (interacting && interactObject == objectIndex && obj.interactAnimation == ANIM_COLOR)
        tint = glm::mix(tint, obj.interactVector, getInteractionAmount());
    return tint;
}

// =====================================================================
// Building the two rooms
// =====================================================================
Model* loadModel(const std::string& name)
{
    // Source: Lab 4 - 3D models template ("Model ourModel("models/backpack/backpack.obj")")
    std::cout << "Loading " << name << std::endl;
    return new Model("models/" + name + "/" + name + ".obj");
}

int addObject(Room& room, const std::string& name, glm::vec3 position, float rotationY, float scale, glm::vec2 blockHalfSize)
{
    SceneObject obj;
    obj.name = name;
    obj.model = loadModel(name);
    obj.position = position;
    obj.rotationY = rotationY;
    obj.scale = scale;
    obj.blockHalfSize = blockHalfSize;
    obj.interactive = false;
    obj.prompt = "";
    obj.interactRange = 0.0f;
    obj.interactAngle = 0.0f;
    obj.focusCameraPosition = glm::vec3(0.0f);
    obj.focusTarget = position;
    obj.interactAnimation = ANIM_NONE;
    obj.interactAmount = 0.0f;
    obj.interactVector = glm::vec3(0.0f);
    obj.sound = "";
    obj.horrorAnimation = ANIM_NONE;
    room.objects.push_back(obj);
    return (int)room.objects.size() - 1;
}

void makeInteractive(Room& room, int index, const std::string& prompt, float range, float angle,
                     glm::vec3 cameraPosition, glm::vec3 target, int animation, float amount, glm::vec3 vector,
                     const std::string& sound)
{
    SceneObject& obj = room.objects[index];
    obj.interactive = true;
    obj.prompt = prompt;
    obj.interactRange = range;
    obj.interactAngle = angle;
    obj.focusCameraPosition = cameraPosition;
    obj.focusTarget = target;
    obj.interactAnimation = animation;
    obj.interactAmount = amount;
    obj.interactVector = vector;
    obj.sound = sound;
}

// Models face +z in their own files, so rotationY = 90 turns them to face +x,
// -90 to face -x and 0 keeps them facing +z (towards the player's start).
void setupLivingRoom()
{
    Room& room = rooms[LIVING_ROOM];
    room.name = "Living Room";
    room.shell = loadModel("living_room_shell");
    room.halfWidth = 5.0f;
    room.halfDepth = 5.0f;
    room.height = 3.4f;
    room.playerStart = glm::vec3(0.0f, 0.0f, 3.5f);
    room.playerStartYaw = -90.0f;

    room.moonDirection = glm::vec3(-0.8f, -0.55f, 0.2f);                // from the window on the right wall
    room.pointLightPosition[0] = glm::vec3(-4.45f, 1.5f, -1.35f);       // floor lamp bulb
    room.pointLightColor[0] = glm::vec3(1.0f, 0.78f, 0.42f);            // dim yellow
    room.pointLightPosition[1] = glm::vec3(3.95f, 0.8f, 0.3f);          // in front of the TV screen
    room.pointLightColor[1] = glm::vec3(0.30f, 0.36f, 0.48f);           // cold TV glow
    room.lampBulbSize = 0.09f;

    int door      = addObject(room, "living_door",         glm::vec3(-0.55f, 0.0f, -4.97f), 0.0f, 1.0f, glm::vec2(0.0f));
    int clock     = addObject(room, "living_wall_clock",   glm::vec3(1.7f, 2.05f, -4.995f), 0.0f, 1.0f, glm::vec2(0.0f));
    int bookshelf = addObject(room, "living_bookshelf",    glm::vec3(-3.3f, 0.0f, -4.78f), 0.0f, 1.0f, glm::vec2(0.85f, 0.25f));
    int sofa      = addObject(room, "living_sofa",         glm::vec3(-4.35f, 0.0f, 0.3f), 90.0f, 1.0f, glm::vec2(0.5f, 1.15f));
    int lamp      = addObject(room, "living_floor_lamp",   glm::vec3(-4.45f, 0.0f, -1.35f), 0.0f, 1.0f, glm::vec2(0.25f, 0.25f));
    int painting  = addObject(room, "living_painting",     glm::vec3(-4.995f, 1.85f, 0.3f), 90.0f, 1.0f, glm::vec2(0.0f));
    addObject(room, "living_rug",                          glm::vec3(-1.9f, 0.0f, 0.3f), 90.0f, 1.0f, glm::vec2(0.0f));
    addObject(room, "living_coffee_table",                 glm::vec3(-1.9f, 0.0f, 0.3f), 90.0f, 1.0f, glm::vec2(0.4f, 0.65f));
    int tv        = addObject(room, "living_tv",           glm::vec3(4.4f, 0.0f, 0.3f), -90.0f, 1.0f, glm::vec2(0.35f, 0.6f));
    addObject(room, "living_window",                       glm::vec3(4.995f, 1.55f, -2.4f), -90.0f, 1.0f, glm::vec2(0.0f));

    // 4 interactive objects, each with its own range, angle, camera position and animation
    // (the focus camera is placed so the object fills most of the 45 degree view)
    makeInteractive(room, door, "Open the door", 2.2f, 40.0f,
                    glm::vec3(1.1f, 1.45f, -2.2f), glm::vec3(0.0f, 1.1f, -4.9f), ANIM_ROTATE, -85.0f, glm::vec3(0.0f), "door_creak");
    makeInteractive(room, lamp, "Switch the lamp", 2.0f, 45.0f,
                    glm::vec3(-2.85f, 1.4f, -0.5f), glm::vec3(-4.45f, 1.1f, -1.35f), ANIM_COLOR, 0.0f, glm::vec3(2.2f, 0.35f, 0.25f), "lamp_buzz");
    makeInteractive(room, painting, "Touch the painting", 2.6f, 40.0f,
                    glm::vec3(-3.35f, 1.7f, 0.3f), glm::vec3(-4.95f, 1.65f, 0.3f), ANIM_TRANSLATE, 0.4f, glm::vec3(0.0f, -1.0f, 0.0f), "thud");
    makeInteractive(room, clock, "Look at the clock", 2.5f, 40.0f,
                    glm::vec3(1.7f, 1.68f, -2.85f), glm::vec3(1.7f, 1.68f, -4.95f), ANIM_SCALE, 0.6f, glm::vec3(0.0f), "clock_chime");
    room.pointLightObject[0] = lamp;   // the lamp interaction changes light 0
    room.pointLightObject[1] = -1;

    // horror mode animations
    room.objects[door].horrorAnimation = ANIM_CREAK;       // creaks open and shut
    room.objects[painting].horrorAnimation = ANIM_SWING;
    room.objects[clock].horrorAnimation = ANIM_SWING;
    room.objects[tv].horrorAnimation = ANIM_FLICKER;
    room.objects[bookshelf].horrorAnimation = ANIM_SHAKE;
    room.objects[sofa].horrorAnimation = ANIM_NONE;
}

void setupBedroom()
{
    Room& room = rooms[BEDROOM];
    room.name = "Bedroom";
    room.shell = loadModel("bedroom_shell");
    room.halfWidth = 4.5f;
    room.halfDepth = 4.5f;
    room.height = 3.2f;
    room.playerStart = glm::vec3(0.0f, 0.0f, 3.3f);
    room.playerStartYaw = -90.0f;

    room.moonDirection = glm::vec3(-0.8f, -0.5f, -0.25f);
    room.pointLightPosition[0] = glm::vec3(4.2f, 1.1f, 1.05f);          // candle flame on the desk
    room.pointLightColor[0] = glm::vec3(1.4f, 0.95f, 0.45f);          // a strong candle (above 1 = brighter)
    room.pointLightPosition[1] = glm::vec3(-3.9f, 1.7f, 1.0f);          // ghostly glow by the mirror
    room.pointLightColor[1] = glm::vec3(0.22f, 0.28f, 0.42f);
    room.lampBulbSize = 0.035f;

    int bed      = addObject(room, "bedroom_bed",            glm::vec3(-1.4f, 0.0f, -3.35f), 0.0f, 1.0f, glm::vec2(0.82f, 1.1f));
    int doll     = addObject(room, "bedroom_doll",           glm::vec3(-1.75f, 0.57f, -3.75f), 0.0f, 1.2f, glm::vec2(0.0f));
    int chest    = addObject(room, "bedroom_chest",          glm::vec3(-1.4f, 0.0f, -1.85f), 0.0f, 1.0f, glm::vec2(0.6f, 0.35f));
    int wardrobe = addObject(room, "bedroom_wardrobe",       glm::vec3(2.4f, 0.0f, -4.17f), 0.0f, 1.0f, glm::vec2(0.7f, 0.36f));
    int mirror   = addObject(room, "bedroom_mirror",         glm::vec3(-4.495f, 1.65f, 1.0f), 90.0f, 1.0f, glm::vec2(0.0f));
    addObject(room, "bedroom_desk",                          glm::vec3(4.15f, 0.0f, 0.6f), -90.0f, 1.0f, glm::vec2(0.35f, 0.68f));
    int chair    = addObject(room, "bedroom_chair",          glm::vec3(3.4f, 0.0f, 0.6f), 90.0f, 1.0f, glm::vec2(0.26f, 0.26f));
    int alarm    = addObject(room, "bedroom_alarm_clock",    glm::vec3(4.2f, 0.78f, 0.1f), -90.0f, 1.0f, glm::vec2(0.0f));
    addObject(room, "bedroom_candle",                        glm::vec3(4.2f, 0.78f, 1.05f), 0.0f, 1.0f, glm::vec2(0.0f));
    addObject(room, "bedroom_boarded_window",                glm::vec3(4.495f, 1.6f, -1.9f), -90.0f, 1.0f, glm::vec2(0.0f));

    makeInteractive(room, doll, "Pick up the doll", 2.3f, 40.0f,
                    glm::vec3(-1.25f, 1.15f, -2.85f), glm::vec3(-1.75f, 0.9f, -3.75f), ANIM_ROTATE, 180.0f, glm::vec3(0.0f), "music_box");
    makeInteractive(room, chest, "Open the chest", 1.9f, 45.0f,
                    glm::vec3(-0.5f, 1.25f, -0.9f), glm::vec3(-1.4f, 0.7f, -1.85f), ANIM_TRANSLATE, 0.45f, glm::vec3(0.0f, 1.0f, 0.0f), "chest_open");
    makeInteractive(room, mirror, "Look into the mirror", 2.2f, 40.0f,
                    glm::vec3(-2.8f, 1.72f, 1.0f), glm::vec3(-4.45f, 1.72f, 1.0f), ANIM_COLOR, 0.0f, glm::vec3(2.6f, 0.3f, 0.3f), "whisper");
    makeInteractive(room, alarm, "Stop the alarm clock", 1.8f, 45.0f,
                    glm::vec3(3.62f, 1.05f, 0.1f), glm::vec3(4.2f, 0.92f, 0.1f), ANIM_SCALE, 1.2f, glm::vec3(0.0f), "alarm_ring");
    room.pointLightObject[0] = -1;
    room.pointLightObject[1] = mirror;   // the mirror interaction turns the ghost glow red

    room.objects[doll].horrorAnimation = ANIM_ROTATE;      // slowly turns around
    room.objects[chair].horrorAnimation = ANIM_ROCK;
    room.objects[wardrobe].horrorAnimation = ANIM_SHAKE;
    room.objects[alarm].horrorAnimation = ANIM_SHAKE;
    room.objects[mirror].horrorAnimation = ANIM_COLOR;     // pulses red
    room.objects[bed].horrorAnimation = ANIM_NONE;
}

// =====================================================================
// GUI: four view buttons, crosshair and horror indicator
// Source: Lab 3 - main.cpp (a quad made of 4 vertices + an EBO with 6 indices)
//         Lab 2 - main.cpp (u_Transform = translate * rotate * scale, colour uniform)
//         Lab 4 - Lab4Camera.cpp (glm::ortho, here in pixel units)
// =====================================================================
unsigned int guiVAO = 0;
glm::mat4 guiProjection(1.0f);

void drawRect(Shader& guiShader, float centerX, float centerY, float width, float height, glm::vec3 color, float angle = 0.0f)
{
    glm::mat4 transform = guiProjection;
    transform = glm::translate(transform, glm::vec3(centerX, centerY, 0.0f));
    transform = glm::rotate(transform, glm::radians(angle), glm::vec3(0.0f, 0.0f, 1.0f));
    transform = glm::scale(transform, glm::vec3(width, height, 1.0f));
    guiShader.setMat4("u_Transform", transform);
    guiShader.setVec3("u_Color", color);
    glBindVertexArray(guiVAO);
    glDrawElements(GL_TRIANGLES, 6, GL_UNSIGNED_INT, 0);
}

// a hollow rectangle made of 4 thin rectangles
void drawRectOutline(Shader& guiShader, float centerX, float centerY, float width, float height, float thickness, glm::vec3 color)
{
    drawRect(guiShader, centerX, centerY + height / 2.0f, width + thickness, thickness, color);   // top
    drawRect(guiShader, centerX, centerY - height / 2.0f, width + thickness, thickness, color);   // bottom
    drawRect(guiShader, centerX - width / 2.0f, centerY, thickness, height + thickness, color);   // left
    drawRect(guiShader, centerX + width / 2.0f, centerY, thickness, height + thickness, color);   // right
}

void drawGUI(Shader& guiShader)
{
    guiProjection = glm::ortho(0.0f, (float)screenWidth, 0.0f, (float)screenHeight);
    glDisable(GL_DEPTH_TEST);     // the GUI is always drawn on top of the 3D scene
    guiShader.use();

    const glm::vec3 WHITE(0.92f, 0.92f, 0.92f);
    const glm::vec3 DARK_GRAY(0.16f, 0.16f, 0.16f);
    const glm::vec3 DARK_RED(0.45f, 0.04f, 0.04f);

    // ---- the four view buttons ----
    for (int i = 0; i < 4; i++)
    {
        glm::vec2 c = getButtonCenter(i);
        bool active = (i == currentView);
        drawRect(guiShader, c.x, c.y, BUTTON_WIDTH, BUTTON_HEIGHT, active ? DARK_RED : DARK_GRAY);

        if (i == VIEW_TOP)        // square icon
            drawRectOutline(guiShader, c.x, c.y, 20.0f, 20.0f, 2.0f, WHITE);
        if (i == VIEW_FRONT)      // horizontal rectangle icon
            drawRectOutline(guiShader, c.x, c.y, 30.0f, 16.0f, 2.0f, WHITE);
        if (i == VIEW_SIDE)       // vertical rectangle icon
            drawRectOutline(guiShader, c.x, c.y, 14.0f, 28.0f, 2.0f, WHITE);
        if (i == VIEW_PERSPECTIVE) // simple cube icon: two squares joined at the corners
        {
            float s = 16.0f, d = 4.0f;
            drawRectOutline(guiShader, c.x - d, c.y - d, s, s, 2.0f, WHITE);   // front face
            drawRectOutline(guiShader, c.x + d, c.y + d, s, s, 2.0f, WHITE);   // back face
            float length = d * 2.0f * 1.4142f;
            drawRect(guiShader, c.x - s / 2.0f, c.y - s / 2.0f, length, 2.0f, WHITE, 45.0f);
            drawRect(guiShader, c.x + s / 2.0f, c.y - s / 2.0f, length, 2.0f, WHITE, 45.0f);
            drawRect(guiShader, c.x - s / 2.0f, c.y + s / 2.0f, length, 2.0f, WHITE, 45.0f);
            drawRect(guiShader, c.x + s / 2.0f, c.y + s / 2.0f, length, 2.0f, WHITE, 45.0f);
        }
    }

    // ---- small white crosshair in the centre ----
    float cx = screenWidth / 2.0f, cy = screenHeight / 2.0f;
    drawRect(guiShader, cx, cy, 14.0f, 2.0f, WHITE);
    drawRect(guiShader, cx, cy, 2.0f, 14.0f, WHITE);

    // ---- horror indicator square (upper-right): gray = off, red = on ----
    glm::vec3 indicatorColor = horrorMode ? glm::vec3(0.8f, 0.05f, 0.05f) : glm::vec3(0.45f, 0.45f, 0.45f);
    drawRect(guiShader, screenWidth - 28.0f, screenHeight - 28.0f, 22.0f, 22.0f, indicatorColor);

    glEnable(GL_DEPTH_TEST);
}

// =====================================================================
// Window title text (the labs have no on-screen text, so we use the title)
// Source: Lab 4 - Lab4Camera.cpp (snprintf + glfwSetWindowTitle every 0.25 s)
// =====================================================================
void updateWindowTitle(GLFWwindow* window)
{
    Room& room = rooms[currentRoom];
    std::string viewName = "Top";
    if (currentView == VIEW_FRONT) viewName = "Front";
    if (currentView == VIEW_SIDE) viewName = "Side";
    if (currentView == VIEW_PERSPECTIVE) viewName = thirdPerson ? "Third Person" : "First Person";

    std::string hint = "Explore... (WASD move, Arrows look)";
    if (interacting)
        hint = room.objects[interactObject].prompt + "...";
    else if (statusMessageTime > 0.0f)
        hint = statusMessage;
    else
    {
        int nearObject = findInteractableObject();
        if (nearObject >= 0)
            hint = "[E] " + room.objects[nearObject].prompt;
    }

    char title[512];
    std::snprintf(title, sizeof(title),
        "Haunted House | %s | View: %s | Horror: %s | %s | "
        "Keys: WASD move, Arrows look, E interact, 1 Top, 2 Front, 3 Side, 4 Perspective, F1/F2 rooms, H horror, F/L/M lights, Esc quit",
        room.name.c_str(), viewName.c_str(), horrorMode ? "ON" : "OFF", hint.c_str());
    glfwSetWindowTitle(window, title);
}

// =====================================================================
// main
// =====================================================================
int main()
{
    // ---- window + OpenGL context (Source: Lab 5 / Lab 4 templates) ----
    if (!glfwInit()) return -1;
    glfwWindowHint(GLFW_CONTEXT_VERSION_MAJOR, 4);
    glfwWindowHint(GLFW_CONTEXT_VERSION_MINOR, 3);
    glfwWindowHint(GLFW_OPENGL_PROFILE, GLFW_OPENGL_CORE_PROFILE);

    GLFWwindow* window = glfwCreateWindow(screenWidth, screenHeight, "Haunted House", NULL, NULL);
    if (window == NULL)
    {
        std::cout << "Failed to create GLFW window" << std::endl;
        glfwTerminate();
        return -1;
    }
    glfwMakeContextCurrent(window);
    glfwSwapInterval(1);
    glfwSetFramebufferSizeCallback(window, framebufferSizeCallback);
    glfwSetKeyCallback(window, keyCallback);
    glfwSetMouseButtonCallback(window, mouseButtonCallback);

    if (!gladLoadGLLoader((GLADloadproc)glfwGetProcAddress))
    {
        std::cout << "Failed to initialize GLAD" << std::endl;
        return -1;
    }
    glfwGetFramebufferSize(window, &screenWidth, &screenHeight);
    glViewport(0, 0, screenWidth, screenHeight);
    glEnable(GL_DEPTH_TEST);

    // ---- shaders (Source: Lab 5 - shader.h) ----
    Shader lightingShader(lightingVS, lightingFS);
    Shader lightCubeShader(lightCubeVS, lightCubeFS);
    Shader guiShader(guiVS, guiFS);

    // ---- light source cube (Source: Lab 5 - 6_multiple_lights.cpp lightCubeVAO) ----
    float cubeVertices[] = {
        -0.5f, -0.5f, -0.5f,   0.5f, -0.5f, -0.5f,   0.5f,  0.5f, -0.5f,   0.5f,  0.5f, -0.5f,  -0.5f,  0.5f, -0.5f,  -0.5f, -0.5f, -0.5f,
        -0.5f, -0.5f,  0.5f,   0.5f, -0.5f,  0.5f,   0.5f,  0.5f,  0.5f,   0.5f,  0.5f,  0.5f,  -0.5f,  0.5f,  0.5f,  -0.5f, -0.5f,  0.5f,
        -0.5f,  0.5f,  0.5f,  -0.5f,  0.5f, -0.5f,  -0.5f, -0.5f, -0.5f,  -0.5f, -0.5f, -0.5f,  -0.5f, -0.5f,  0.5f,  -0.5f,  0.5f,  0.5f,
         0.5f,  0.5f,  0.5f,   0.5f,  0.5f, -0.5f,   0.5f, -0.5f, -0.5f,   0.5f, -0.5f, -0.5f,   0.5f, -0.5f,  0.5f,   0.5f,  0.5f,  0.5f,
        -0.5f, -0.5f, -0.5f,   0.5f, -0.5f, -0.5f,   0.5f, -0.5f,  0.5f,   0.5f, -0.5f,  0.5f,  -0.5f, -0.5f,  0.5f,  -0.5f, -0.5f, -0.5f,
        -0.5f,  0.5f, -0.5f,   0.5f,  0.5f, -0.5f,   0.5f,  0.5f,  0.5f,   0.5f,  0.5f,  0.5f,  -0.5f,  0.5f,  0.5f,  -0.5f,  0.5f, -0.5f
    };
    unsigned int cubeVBO, lightCubeVAO;
    glGenVertexArrays(1, &lightCubeVAO);
    glGenBuffers(1, &cubeVBO);
    glBindVertexArray(lightCubeVAO);
    glBindBuffer(GL_ARRAY_BUFFER, cubeVBO);
    glBufferData(GL_ARRAY_BUFFER, sizeof(cubeVertices), cubeVertices, GL_STATIC_DRAW);
    glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, 3 * sizeof(float), (void*)0);
    glEnableVertexAttribArray(0);

    // ---- GUI quad (Source: Lab 3 - main.cpp VAO + VBO + EBO) ----
    float quadVertices[] = {
        -0.5f, -0.5f, 0.0f,   // 0 bottom left
         0.5f, -0.5f, 0.0f,   // 1 bottom right
         0.5f,  0.5f, 0.0f,   // 2 top right
        -0.5f,  0.5f, 0.0f    // 3 top left
    };
    unsigned int quadIndices[] = { 0, 1, 2,   2, 3, 0 };
    unsigned int guiVBO, guiEBO;
    glGenVertexArrays(1, &guiVAO);
    glGenBuffers(1, &guiVBO);
    glGenBuffers(1, &guiEBO);
    glBindVertexArray(guiVAO);
    glBindBuffer(GL_ARRAY_BUFFER, guiVBO);
    glBufferData(GL_ARRAY_BUFFER, sizeof(quadVertices), quadVertices, GL_STATIC_DRAW);
    glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, guiEBO);
    glBufferData(GL_ELEMENT_ARRAY_BUFFER, sizeof(quadIndices), quadIndices, GL_STATIC_DRAW);
    glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, 3 * sizeof(float), (void*)0);
    glEnableVertexAttribArray(0);
    glBindVertexArray(0);

    // ---- imported models (Source: Lab 4 - Model class) ----
    setupLivingRoom();
    setupBedroom();
    Model* playerModel = loadModel("player");
    switchRoom(LIVING_ROOM);

    // bonus: sounds + background music (NOT from the labs, see sound.h)
    initSounds();
    loopSound("ambience");

    std::cout << "\nControls:\n"
                 "  W/A/S/D move   Arrow keys look   E interact\n"
                 "  1 Top view   2 Front view   3 Side view   4 Perspective (press again: first/third person)\n"
                 "  F1 Living room   F2 Bedroom   H Horror mode   Esc quit\n"
                 "  F flashlight on/off   L lamp on/off   M moonlight bright/dim\n"
                 "  You can also click the view buttons with the mouse.\n\n";

    float lastTitleUpdate = 0.0f;

    // ---- render loop ----
    while (!glfwWindowShouldClose(window))
    {
        // per-frame time logic (Source: Lab 5)
        float currentFrame = static_cast<float>(glfwGetTime());
        deltaTime = currentFrame - lastFrame;
        lastFrame = currentFrame;
        float time = currentFrame;

        processInput(window);

        // update the interaction timer
        if (interacting)
        {
            interactTime += deltaTime;
            if (interactTime >= INTERACT_DURATION)
            {
                interacting = false;     // back to normal navigation, object back to its start
                interactObject = -1;
            }
        }
        if (statusMessageTime > 0.0f)
            statusMessageTime -= deltaTime;

        glClearColor(0.01f, 0.01f, 0.02f, 1.0f);
        glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
        if (screenWidth == 0 || screenHeight == 0)   // minimised window
        {
            glfwSwapBuffers(window);
            glfwPollEvents();
            continue;
        }

        // ---- camera ----
        glm::vec3 eye;
        glm::mat4 view, projection;
        computeCamera(time, eye, view, projection);

        // ---- lit, textured models (Source: Lab 5 - 6_multiple_lights.cpp render loop) ----
        Room& room = rooms[currentRoom];
        lightingShader.use();
        glm::vec3 lampColor, ghostColor;
        setLights(lightingShader, time, eye, lampColor, ghostColor);
        lightingShader.setMat4("projection", projection);
        lightingShader.setMat4("view", view);

        // room shell (floor, walls, ceiling)
        lightingShader.setMat4("model", glm::mat4(1.0f));
        lightingShader.setVec3("objectTint", glm::vec3(1.0f));
        room.shell->Draw(lightingShader);

        // furniture and props
        for (unsigned int i = 0; i < room.objects.size(); i++)
        {
            lightingShader.setMat4("model", getObjectMatrix(i, time));
            lightingShader.setVec3("objectTint", getObjectTint(i, time));
            room.objects[i].model->Draw(lightingShader);
        }

        // the player model: hidden in first person (the camera is inside its head) and
        // while the interaction camera is close to the object (so it does not block the view)
        bool firstPersonCamera = (currentView == VIEW_PERSPECTIVE && !thirdPerson && !interacting);
        bool focusingOnObject = (interacting && getCameraBlend() > 0.3f);
        if (!firstPersonCamera && !focusingOnObject)
        {
            glm::mat4 model = glm::mat4(1.0f);
            model = glm::translate(model, playerPosition);
            model = glm::rotate(model, glm::radians(90.0f - playerYaw), glm::vec3(0.0f, 1.0f, 0.0f));  // face where we walk
            lightingShader.setMat4("model", model);
            lightingShader.setVec3("objectTint", glm::vec3(1.0f));
            playerModel->Draw(lightingShader);
        }

        // ---- glowing lamp bulb / candle flame (Source: Lab 5 - light cube) ----
        lightCubeShader.use();
        lightCubeShader.setMat4("projection", projection);
        lightCubeShader.setMat4("view", view);
        glm::mat4 bulb = glm::mat4(1.0f);
        bulb = glm::translate(bulb, room.pointLightPosition[0]);
        bulb = glm::scale(bulb, glm::vec3(room.lampBulbSize, room.lampBulbSize * 1.4f, room.lampBulbSize));
        lightCubeShader.setMat4("model", bulb);
        lightCubeShader.setVec3("lightColor", glm::min(lampColor * 1.2f, glm::vec3(1.0f)));
        glBindVertexArray(lightCubeVAO);
        glDrawArrays(GL_TRIANGLES, 0, 36);

        // horror: the wandering ghost light is drawn as a small glowing cube
        if (horrorMode)
        {
            glm::mat4 orb = glm::mat4(1.0f);
            orb = glm::translate(orb, getGhostLightPosition(time));
            orb = glm::rotate(orb, time * 1.5f, glm::vec3(0.3f, 1.0f, 0.2f));
            orb = glm::scale(orb, glm::vec3(0.1f));
            lightCubeShader.setMat4("model", orb);
            lightCubeShader.setVec3("lightColor", glm::min(ghostColor * 1.5f, glm::vec3(1.0f)));
            glDrawArrays(GL_TRIANGLES, 0, 36);
        }

        // ---- GUI on top ----
        drawGUI(guiShader);

        if (currentFrame - lastTitleUpdate > 0.25f)
        {
            updateWindowTitle(window);
            lastTitleUpdate = currentFrame;
        }

        glfwSwapBuffers(window);
        glfwPollEvents();
    }

    // ---- clean up ----
    closeSounds();
    glDeleteVertexArrays(1, &lightCubeVAO);
    glDeleteBuffers(1, &cubeVBO);
    glDeleteVertexArrays(1, &guiVAO);
    glDeleteBuffers(1, &guiVBO);
    glDeleteBuffers(1, &guiEBO);
    glfwTerminate();
    return 0;
}
