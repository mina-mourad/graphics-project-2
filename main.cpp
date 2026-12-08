// =====================================================================
//  DMET 502 Computer Graphics - Project 2: Abandoned Haunted House
//  Lab-only version (branch haunted-house-lab-only)
//
//  Room 1 (F1): abandoned living room      Room 2 (F2): abandoned bedroom
//
//  Authorship: this file was written by an AI assistant (Claude) for the
//  team, by copying and adapting blocks of the five course labs. Every
//  block names the lab file and lines it comes from. Blocks marked
//  "Project-specific logic" have no equivalent in the labs.
//
//  Controls: W/A/S/D move, arrow keys look, E interact,
//            1 top, 2 front, 3 side, 4 perspective (again: first/third person),
//            F1/F2 rooms, H horror mode, F flashlight, L lamp, Esc quit.
//            The four view buttons can also be clicked with the mouse.
// =====================================================================
#include <glad/glad.h>
#include <GLFW/glfw3.h>

#include <glm/glm.hpp>
#include <glm/gtc/matrix_transform.hpp>
#include <glm/gtc/type_ptr.hpp>

#include "shader.h"   // Lab 5 - shader.h (unchanged)
#include "model.h"    // Lab 4 - 3D models template model.h + mesh.h (unchanged)

#include <iostream>
#include <cstdio>
#include <cmath>

// ---------------------------------------------------------------------
// Camera = the player's eyes
// Source: Lab 4 - Lab4Camera.cpp lines 13-14, 23-31, 36-42 (camera globals)
// Adapted: start position and angles; no sprint, no mouse look.
// MOVE_SPEED 2.5 is the value of Lab 5 - camera.h line 24 (MovementSpeed).
// ---------------------------------------------------------------------
int g_screenWidth = 1280;
int g_screenHeight = 720;

glm::vec3 g_cameraPos = glm::vec3(0.0f, 1.6f, 3.8f);
glm::vec3 g_cameraFront = glm::vec3(0.0f, 0.0f, -1.0f);
glm::vec3 g_cameraRight = glm::vec3(1.0f, 0.0f, 0.0f);
glm::vec3 g_cameraUp = glm::vec3(0.0f, 1.0f, 0.0f);

const glm::vec3 WORLD_UP = glm::vec3(0.0f, 1.0f, 0.0f);

float g_yaw = -90.0f;
float g_pitch = -8.0f;

const float NEAR_PLANE = 0.1f;
const float FAR_PLANE = 100.0f;

const float MOVE_SPEED = 2.5f;
const float ARROW_TURN_SPEED = 90.0f;

// timing (Source: Lab 5 - 6_multiple_lights.cpp lines 35-36)
float deltaTime = 0.0f;
float lastFrame = 0.0f;

// Source: Lab 3 - main.cpp line 17
bool isMousePressed = false; //Checking if we pressed the mouse button, updates every frame

// ---------------------------------------------------------------------
// Project-specific logic: game state.
// Required for the views, rooms, horror mode, light keys and interactions
// of the project PDF. No equivalent exists in the labs.
// ---------------------------------------------------------------------
const float EYE_HEIGHT = 1.6f;
const float PI = 3.14159265f;

const int VIEW_TOP = 0;
const int VIEW_FRONT = 1;
const int VIEW_SIDE = 2;
const int VIEW_PERSPECTIVE = 3;
int currentView = VIEW_PERSPECTIVE;
bool thirdPerson = true;

int currentRoom = 0;            // 0 = living room, 1 = bedroom
bool horrorMode = false;
bool flashlightOn = true;
bool lampOn = true;

bool interacting = false;
int interactObject = -1;
float interactTime = 0.0f;
const float INTERACT_DURATION = 4.0f;   // seconds

// interaction animation types
const int ANIM_ROTATE = 1;
const int ANIM_TRANSLATE = 2;
const int ANIM_SCALE = 3;
const int ANIM_LIGHT_COLOR = 4;

// horror animation types
const int HORROR_NONE = 0;
const int HORROR_SPIN = 1;        // turns around the y axis
const int HORROR_WALL_SPIN = 2;   // turns around the z axis (wall clock)
const int HORROR_ROCK = 3;        // rocks back and forth
const int HORROR_SWAY = 4;        // slides left and right

// ---------------------------------------------------------------------
// The two rooms: plain arrays, one entry per room [room] or per object [room][object]
// Project-specific data (positions, sizes, interaction settings).
// ---------------------------------------------------------------------
const int OBJECT_COUNT = 8;
const char* roomName[2] = { "Living Room", "Bedroom" };
float roomHalfWidth[2] = { 5.0f, 4.5f };   // the room goes from -halfWidth to +halfWidth on x
float roomHalfDepth[2] = { 5.0f, 4.5f };   // and from -halfDepth to +halfDepth on z
float roomHeight[2] = { 3.4f, 3.2f };
glm::vec3 lampPosition[2];                 // point light
glm::vec3 moonDirection[2];                // directional light

glm::vec3 objectPosition[2][OBJECT_COUNT];
float objectRotationY[2][OBJECT_COUNT];
float objectScale[2][OBJECT_COUNT];
int horrorType[2][OBJECT_COUNT];

float interactRange[2][OBJECT_COUNT];      // 0 = not interactive
float interactAngle[2][OBJECT_COUNT];      // degrees
glm::vec3 focusCameraPosition[2][OBJECT_COUNT];
glm::vec3 focusTarget[2][OBJECT_COUNT];
int interactType[2][OBJECT_COUNT];
float interactAmount[2][OBJECT_COUNT];     // degrees, metres or extra size

void setObject(int room, int i, glm::vec3 position, float rotationY, float scale, int horror)
{
    objectPosition[room][i] = position;
    objectRotationY[room][i] = rotationY;
    objectScale[room][i] = scale;
    horrorType[room][i] = horror;
    interactRange[room][i] = 0.0f;
}

void setInteraction(int room, int i, float range, float angle, glm::vec3 cameraPosition, glm::vec3 target, int type, float amount)
{
    interactRange[room][i] = range;
    interactAngle[room][i] = angle;
    focusCameraPosition[room][i] = cameraPosition;
    focusTarget[room][i] = target;
    interactType[room][i] = type;
    interactAmount[room][i] = amount;
}

// Models face +z in their files: rotationY 90 turns them to face +x, -90 to face -x.
// Nothing stands against the front (+z) and right (+x) walls, because the front
// and side view cameras stand there.
void setupRooms()
{
    // ---- Room 0: living room ----
    lampPosition[0] = glm::vec3(-4.45f, 1.5f, -1.35f);        // bulb of the floor lamp
    moonDirection[0] = glm::vec3(-0.8f, -0.55f, 0.2f);
    setObject(0, 0, glm::vec3(-0.55f, 0.0f, -4.97f), 0.0f, 1.0f, HORROR_NONE);       // door (hinge at its origin)
    setObject(0, 1, glm::vec3(1.7f, 2.1f, -4.99f), 0.0f, 1.0f, HORROR_WALL_SPIN);    // wall clock
    setObject(0, 2, glm::vec3(-3.3f, 0.0f, -4.69f), 0.0f, 1.0f, HORROR_NONE);        // bookshelf
    setObject(0, 3, glm::vec3(-4.62f, 0.0f, 0.3f), 90.0f, 1.0f, HORROR_NONE);        // sofa
    setObject(0, 4, glm::vec3(-4.45f, 0.0f, -1.35f), 0.0f, 1.0f, HORROR_NONE);       // floor lamp
    setObject(0, 5, glm::vec3(-4.99f, 1.75f, 0.3f), 90.0f, 1.0f, HORROR_SWAY);       // painting
    setObject(0, 6, glm::vec3(-2.4f, 0.0f, 0.3f), 90.0f, 1.0f, HORROR_NONE);         // coffee table
    setObject(0, 7, glm::vec3(0.6f, 0.0f, 0.3f), -90.0f, 1.0f, HORROR_NONE);         // television
    setInteraction(0, 0, 2.5f, 40.0f, glm::vec3(1.1f, 1.45f, -2.2f), glm::vec3(0.0f, 1.1f, -4.9f), ANIM_ROTATE, -85.0f);
    setInteraction(0, 4, 2.3f, 45.0f, glm::vec3(-2.85f, 1.4f, -0.5f), glm::vec3(-4.45f, 1.1f, -1.35f), ANIM_LIGHT_COLOR, 0.0f);
    setInteraction(0, 5, 2.6f, 40.0f, glm::vec3(-3.35f, 1.75f, 0.3f), glm::vec3(-4.95f, 1.75f, 0.3f), ANIM_TRANSLATE, -0.3f);
    setInteraction(0, 1, 2.6f, 40.0f, glm::vec3(1.7f, 2.0f, -4.1f), glm::vec3(1.7f, 2.1f, -4.99f), ANIM_SCALE, 0.6f);

    // ---- Room 1: bedroom ----
    lampPosition[1] = glm::vec3(-4.2f, 1.05f, 0.2f);          // small light on the desk
    moonDirection[1] = glm::vec3(-0.8f, -0.5f, -0.25f);
    setObject(1, 0, glm::vec3(-1.6f, 0.0f, -3.42f), 0.0f, 1.0f, HORROR_NONE);        // bed
    setObject(1, 1, glm::vec3(-1.9f, 0.6f, -4.0f), 0.0f, 1.2f, HORROR_SPIN);         // doll
    setObject(1, 2, glm::vec3(-1.6f, 0.0f, -1.75f), 0.0f, 1.0f, HORROR_NONE);        // chest
    setObject(1, 3, glm::vec3(2.4f, 0.0f, -4.17f), 0.0f, 1.0f, HORROR_NONE);         // wardrobe
    setObject(1, 4, glm::vec3(-4.49f, 1.65f, 1.3f), 90.0f, 1.0f, HORROR_NONE);       // mirror
    setObject(1, 5, glm::vec3(-4.16f, 0.0f, -0.3f), 90.0f, 1.0f, HORROR_NONE);       // desk
    setObject(1, 6, glm::vec3(2.6f, -0.1f, 1.0f), -90.0f, 1.0f, HORROR_ROCK);        // rocking chair
    setObject(1, 7, glm::vec3(-4.2f, 0.95f, -0.8f), 90.0f, 1.0f, HORROR_NONE);       // alarm clock
    setInteraction(1, 1, 2.3f, 40.0f, glm::vec3(-1.4f, 1.3f, -2.6f), glm::vec3(-1.9f, 0.8f, -4.0f), ANIM_ROTATE, 180.0f);
    setInteraction(1, 2, 2.2f, 45.0f, glm::vec3(-0.6f, 1.3f, -0.6f), glm::vec3(-1.6f, 0.25f, -1.75f), ANIM_TRANSLATE, 0.4f);
    setInteraction(1, 4, 2.2f, 40.0f, glm::vec3(-2.8f, 1.65f, 1.3f), glm::vec3(-4.45f, 1.65f, 1.3f), ANIM_LIGHT_COLOR, 0.0f);
    setInteraction(1, 7, 1.9f, 45.0f, glm::vec3(-3.5f, 1.25f, -0.8f), glm::vec3(-4.2f, 1.05f, -0.8f), ANIM_SCALE, 1.2f);
}

// ---------------------------------------------------------------------
// Source: Lab 4 - Lab4Camera.cpp updateCameraVectors() lines 256-272 (unchanged)
// ---------------------------------------------------------------------
void updateCameraVectors()
{
    float yawRad = glm::radians(g_yaw);     // std::sin / std::cos work in RADIANS
    float pitchRad = glm::radians(g_pitch);

    glm::vec3 front;
    front.x = std::cos(yawRad) * std::cos(pitchRad);
    front.y = std::sin(pitchRad);
    front.z = std::sin(yawRad) * std::cos(pitchRad);
    g_cameraFront = glm::normalize(front);

    // cross(a, b) gives a vector perpendicular to both a and b.
    // right = perpendicular to "where I look" and "world up"  -> points to my right.
    // up    = perpendicular to "right" and "where I look"      -> the camera's own up.
    g_cameraRight = glm::normalize(glm::cross(g_cameraFront, WORLD_UP));
    g_cameraUp = glm::normalize(glm::cross(g_cameraRight, g_cameraFront));
}

// Source: Lab 4 - Lab4Camera.cpp clampPitch() lines 277-281 (unchanged)
void clampPitch()
{
    if (g_pitch > 89.0f) g_pitch = 89.0f;
    if (g_pitch < -89.0f) g_pitch = -89.0f;
}

// Source: Lab 4 - Lab4Camera.cpp clampPitch() lines 277-281 (same if-pattern)
//         idea of a boundary check: Lab 3 - Lab3ExtraNotes.cpp lines 109-113
// Adapted: keeps a position inside the current room (left/right/forward/backward).
void keepInsideRoom(glm::vec3& position, float margin)
{
    float maxX = roomHalfWidth[currentRoom] - margin;
    float maxZ = roomHalfDepth[currentRoom] - margin;
    if (position.x > maxX) position.x = maxX;
    if (position.x < -maxX) position.x = -maxX;
    if (position.z > maxZ) position.z = maxZ;
    if (position.z < -maxZ) position.z = -maxZ;
}

// Source: Lab 4 - Lab4Camera.cpp framebufferSizeCallback() lines 305-310 (unchanged)
void framebufferSizeCallback(GLFWwindow* /*window*/, int width, int height)
{
    g_screenWidth = width;
    g_screenHeight = height;
    glViewport(0, 0, width, height);
}

// ---------------------------------------------------------------------
// Project-specific logic: views, rooms and interactions (PDF p.2 and p.3)
// ---------------------------------------------------------------------
void selectView(int view)
{
    if (view == VIEW_PERSPECTIVE && currentView == VIEW_PERSPECTIVE)
        thirdPerson = !thirdPerson;      // the perspective button toggles first / third person
    currentView = view;
}

void switchRoom(int room)
{
    currentRoom = room;
    g_cameraPos = glm::vec3(0.0f, EYE_HEIGHT, roomHalfDepth[room] - 1.2f);
    g_yaw = -90.0f;
    g_pitch = -8.0f;
    updateCameraVectors();
    interacting = false;
    interactObject = -1;
}

// The distance and viewing-angle test adapts Lab 5 - 6_multiple_lights.cpp CalcSpotLight():
// distance = length(light.position - fragPos) (line 215) and
// theta = dot(lightDir, normalize(-light.direction)) (line 218), compared with
// cutOff = glm::cos(glm::radians(12.5f)) (line 457). The lab uses this for the
// spotlight cone in the shader; here it is the player's viewing cone, on the CPU.
void tryToInteract()
{
    if (interacting)
        return;
    for (int i = 0; i < OBJECT_COUNT; i++)
    {
        if (interactRange[currentRoom][i] <= 0.0f)
            continue;                    // this object is not interactive
        glm::vec3 toObject = focusTarget[currentRoom][i] - g_cameraPos;
        float distance = glm::length(toObject);
        float theta = glm::dot(g_cameraFront, glm::normalize(toObject));
        if (distance < interactRange[currentRoom][i] && theta > glm::cos(glm::radians(interactAngle[currentRoom][i])))
        {
            interacting = true;
            interactObject = i;
            interactTime = 0.0f;
            return;
        }
    }
}

// 0 at the start, 1 in the middle, 0 at the end of the interaction.
// Idea: Lab 2 - main.cpp line 153 (offsetX = sin(t) * 0.5f).
// Adapted: half a sine wave over the interaction, so every object
// starts and ends in its initial state.
float getInteractionAmount()
{
    return sin(PI * interactTime / INTERACT_DURATION);
}

// ---------------------------------------------------------------------
// Input
// Source: Lab 4 - Lab4Camera.cpp keyCallback() lines 359-381 (GLFW_PRESS + switch)
// Adapted: the keys of this project.
// ---------------------------------------------------------------------
void keyCallback(GLFWwindow* window, int key, int /*scancode*/, int action, int /*mods*/)
{
    if (action != GLFW_PRESS) return;

    switch (key) {
    case GLFW_KEY_ESCAPE:
        glfwSetWindowShouldClose(window, true);
        break;
    case GLFW_KEY_1: selectView(VIEW_TOP); break;
    case GLFW_KEY_2: selectView(VIEW_FRONT); break;
    case GLFW_KEY_3: selectView(VIEW_SIDE); break;
    case GLFW_KEY_4: selectView(VIEW_PERSPECTIVE); break;
    case GLFW_KEY_F1: switchRoom(0); break;
    case GLFW_KEY_F2: switchRoom(1); break;
    case GLFW_KEY_H: horrorMode = !horrorMode; break;
    case GLFW_KEY_F: flashlightOn = !flashlightOn; break;
    case GLFW_KEY_L: lampOn = !lampOn; break;
    case GLFW_KEY_E: tryToInteract(); break;
    }
}

// Source: Lab 3 - main.cpp mouseButtonCallback() lines 106-115 (unchanged)
void mouseButtonCallback(GLFWwindow* window, int button, int action, int mods)
{
    if (button != GLFW_MOUSE_BUTTON_LEFT) //The click, not the right click
        return;

    if (action == GLFW_PRESS)
        isMousePressed = true;
    else if (action == GLFW_RELEASE) //Here is release in action and the reset logic WEEE
        isMousePressed = false;
}

// Source: Lab 3 - main.cpp triSign() / pointInTriangle() lines 118-133 (unchanged)
float triSign(glm::vec2 p1, glm::vec2 p2, glm::vec2 p3)
{
    return (p1.x - p3.x) * (p2.y - p3.y) - (p2.x - p3.x) * (p1.y - p3.y);
}
bool pointInTriangle(glm::vec2 pt, glm::vec2 a, glm::vec2 b, glm::vec2 c)
{
    float d1 = triSign(pt, a, b);
    float d2 = triSign(pt, b, c);
    float d3 = triSign(pt, c, a);

    bool hasNeg = (d1 < 0) || (d2 < 0) || (d3 < 0);
    bool hasPos = (d1 > 0) || (d2 > 0) || (d3 > 0);

    return !(hasNeg && hasPos);
}

// Source: Lab 4 - Lab4Camera.cpp processInput() lines 384-406
// Adapted: no sprint and no E/Q flying, the player stays on the floor and
// inside the room, no movement while an interaction is shown.
void processInput(GLFWwindow* window, float deltaTime)
{
    if (interacting) return;   // Project-specific: the camera shows the interaction (PDF p.3)

    float speed = MOVE_SPEED * deltaTime;
    if (glfwGetKey(window, GLFW_KEY_W) == GLFW_PRESS) g_cameraPos += g_cameraFront * speed;
    if (glfwGetKey(window, GLFW_KEY_S) == GLFW_PRESS) g_cameraPos -= g_cameraFront * speed;
    if (glfwGetKey(window, GLFW_KEY_D) == GLFW_PRESS) g_cameraPos += g_cameraRight * speed;
    if (glfwGetKey(window, GLFW_KEY_A) == GLFW_PRESS) g_cameraPos -= g_cameraRight * speed;
    g_cameraPos.y = EYE_HEIGHT;            // Project-specific: walk on the floor, never fly
    keepInsideRoom(g_cameraPos, 0.45f);    // room boundaries

    float turn = ARROW_TURN_SPEED * deltaTime;
    bool turned = false;
    if (glfwGetKey(window, GLFW_KEY_LEFT) == GLFW_PRESS) { g_yaw -= turn; turned = true; }
    if (glfwGetKey(window, GLFW_KEY_RIGHT) == GLFW_PRESS) { g_yaw += turn; turned = true; }
    if (glfwGetKey(window, GLFW_KEY_UP) == GLFW_PRESS) { g_pitch += turn; turned = true; }
    if (glfwGetKey(window, GLFW_KEY_DOWN) == GLFW_PRESS) { g_pitch -= turn; turned = true; }
    if (turned) {
        clampPitch();
        updateCameraVectors();
    }
}

// ---------------------------------------------------------------------
// Camera of the current view
// Source: Lab 4 - Lab4Camera.cpp lines 525-537 (glm::lookAt, aspect,
//         glm::ortho with halfWidth = halfHeight * aspect, glm::perspective)
// ---------------------------------------------------------------------
void computeCamera(float t, glm::vec3& eye, glm::mat4& view, glm::mat4& projection)
{
    float aspect = (g_screenHeight > 0)
        ? static_cast<float>(g_screenWidth) / static_cast<float>(g_screenHeight)
        : 1.0f;
    float W = roomHalfWidth[currentRoom];
    float D = roomHalfDepth[currentRoom];
    float H = roomHeight[currentRoom];

    if (interacting)
    {
        // Project-specific: jump straight to the object's own camera (PDF p.3)
        eye = focusCameraPosition[currentRoom][interactObject];
        view = glm::lookAt(eye, focusTarget[currentRoom][interactObject], WORLD_UP);
        projection = glm::perspective(glm::radians(45.0f), aspect, NEAR_PLANE, FAR_PLANE);
    }
    else if (currentView == VIEW_PERSPECTIVE)
    {
        if (thirdPerson)
        {
            // Project-specific: behind and above the player (the same vector
            // maths as the S key, Lab4Camera.cpp line 391), kept inside the room
            eye = g_cameraPos - g_cameraFront * 2.5f + WORLD_UP * 0.5f;
            keepInsideRoom(eye, 0.15f);
        }
        else
        {
            eye = g_cameraPos;   // first person: the player's eyes
        }
        view = glm::lookAt(eye, g_cameraPos + g_cameraFront, WORLD_UP);
        projection = glm::perspective(glm::radians(45.0f), aspect, NEAR_PLANE, FAR_PLANE);
    }
    else
    {
        // Project-specific: the top / front / side cameras stand inside the room,
        // just under the ceiling or just in front of the front / right wall, so that
        // wall is behind the camera. The orthographic box is 2*halfHeight high and
        // 2*halfHeight*aspect wide; halfHeight is chosen so the whole room fits.
        glm::vec3 target;
        glm::vec3 up = WORLD_UP;
        float halfHeight;
        if (currentView == VIEW_TOP)
        {
            eye = glm::vec3(0.0f, H - 0.02f, 0.0f);
            target = glm::vec3(0.0f, 0.0f, 0.0f);
            up = glm::vec3(0.0f, 0.0f, -1.0f);   // looking straight down, WORLD_UP would break lookAt (Lab4Camera.cpp lines 274-276)
            halfHeight = D + 0.3f;
            if (halfHeight < W / aspect + 0.3f) halfHeight = W / aspect + 0.3f;
        }
        else if (currentView == VIEW_FRONT)
        {
            eye = glm::vec3(0.0f, H / 2.0f, D - 0.02f);
            target = eye + glm::vec3(0.0f, 0.0f, -1.0f);
            halfHeight = H / 2.0f + 0.3f;
            if (halfHeight < W / aspect + 0.3f) halfHeight = W / aspect + 0.3f;
        }
        else
        {
            eye = glm::vec3(W - 0.02f, H / 2.0f, 0.0f);
            target = eye + glm::vec3(-1.0f, 0.0f, 0.0f);
            halfHeight = H / 2.0f + 0.3f;
            if (halfHeight < D / aspect + 0.3f) halfHeight = D / aspect + 0.3f;
        }
        view = glm::lookAt(eye, target, up);
        float halfWidth = halfHeight * aspect;
        projection = glm::ortho(-halfWidth, halfWidth, -halfHeight, halfHeight, NEAR_PLANE, FAR_PLANE);
    }

    // Horror: the camera shakes. Project-specific; one sine wave as in
    // Lab 2 - main.cpp line 153, applied with glm::translate.
    if (horrorMode)
    {
        float shake = 0.03f * sin(t * 20.0f);
        view = glm::translate(view, glm::vec3(shake, 0.0f, shake));
    }
}

// ---------------------------------------------------------------------
// Lights
// Source: Lab 5 - 6_multiple_lights.cpp lines 407-458 (light uniforms)
// Adapted: one point light (the lamp), blue moonlight, the flashlight is
// held by the player (the lab puts the spotlight on camera.Position / camera.Front).
// ---------------------------------------------------------------------
void setLights(Shader& shader, glm::vec3 viewPosition, float t)
{
    shader.setVec3("viewPos", viewPosition);
    shader.setFloat("material.shininess", 32.0f);

    // directional light: cold blue moonlight
    shader.setVec3("dirLight.direction", moonDirection[currentRoom]);
    shader.setVec3("dirLight.ambient", 0.05f, 0.05f, 0.08f);
    shader.setVec3("dirLight.diffuse", 0.20f, 0.25f, 0.40f);
    shader.setVec3("dirLight.specular", 0.25f, 0.30f, 0.45f);

    // point light: warm yellow lamp (L key: on / off)
    glm::vec3 lampColor = glm::vec3(1.0f, 0.8f, 0.45f);
    float lampIntensity = lampOn ? 1.0f : 0.0f;
    // Horror: the lamp flickers. Idea: Lab 5 - 3_materials.cpp lines 279-282 (light
    // colour changed with sin(glfwGetTime())), in the pulse form of Lab 2 - main.cpp line 154.
    if (horrorMode)
        lampIntensity = lampIntensity * (0.6f + 0.4f * sin(t * 12.0f));
    // Interaction "light colour": the lamp turns red and back (Project-specific;
    // glm::mix on the CPU as in Lab 5 - 6_multiple_lights.cpp line 604)
    if (interacting && interactType[currentRoom][interactObject] == ANIM_LIGHT_COLOR)
    {
        lampColor = glm::mix(lampColor, glm::vec3(1.0f, 0.1f, 0.05f), getInteractionAmount());
        lampIntensity = 1.0f;
    }
    shader.setVec3("pointLights[0].position", lampPosition[currentRoom]);
    shader.setVec3("pointLights[0].ambient", lampColor * lampIntensity * 0.1f);
    shader.setVec3("pointLights[0].diffuse", lampColor * lampIntensity);
    shader.setVec3("pointLights[0].specular", lampColor * lampIntensity);
    shader.setFloat("pointLights[0].constant", 1.0f);
    shader.setFloat("pointLights[0].linear", 0.09f);       // Lab 5 manual attenuation table, "50 (lab)" row
    shader.setFloat("pointLights[0].quadratic", 0.032f);

    // spotLight: the player's flashlight (F key: on / off)
    float flashlight = flashlightOn ? 1.0f : 0.0f;
    shader.setVec3("spotLight.position", g_cameraPos);
    shader.setVec3("spotLight.direction", g_cameraFront);
    shader.setVec3("spotLight.ambient", 0.0f, 0.0f, 0.0f);
    shader.setVec3("spotLight.diffuse", glm::vec3(1.0f, 1.0f, 1.0f) * flashlight);
    shader.setVec3("spotLight.specular", glm::vec3(1.0f, 1.0f, 1.0f) * flashlight);
    shader.setFloat("spotLight.constant", 1.0f);
    shader.setFloat("spotLight.linear", 0.09f);
    shader.setFloat("spotLight.quadratic", 0.032f);
    shader.setFloat("spotLight.cutOff", glm::cos(glm::radians(12.5f)));        // Lab 5 - 5_3_light_casters_spot.cpp line 350
    shader.setFloat("spotLight.outerCutOff", glm::cos(glm::radians(17.5f)));   // Lab 5 - 5_3_light_casters_spot.cpp line 351
}

// ---------------------------------------------------------------------
// Model matrix of one object
// Source: Lab 4 - 3D models template main.cpp lines 116-120 (translate + scale per model)
//         Lab 4 - Lab4Camera.cpp lines 568-583 (rotate with t, translate-rotate-translate)
//         Lab 2 - main.cpp lines 153, 168-170 (sin(t) motion; translate / rotate / scale)
// ---------------------------------------------------------------------
glm::mat4 getObjectMatrix(int i, float t)
{
    glm::vec3 position = objectPosition[currentRoom][i];
    float angleY = objectRotationY[currentRoom][i];
    float scale = objectScale[currentRoom][i];
    float sway = 0.0f;
    float spinZ = 0.0f;
    float rockX = 0.0f;

    // horror mode: some objects move on their own
    if (horrorMode)
    {
        int type = horrorType[currentRoom][i];
        if (type == HORROR_SPIN) angleY += t * 45.0f;          // Lab4Camera.cpp line 572: t * 45 degrees
        if (type == HORROR_WALL_SPIN) spinZ = t * 45.0f;
        if (type == HORROR_ROCK) rockX = 8.0f * sin(t * 3.0f); // Lab 2 line 153: sin(t)
        if (type == HORROR_SWAY) sway = 0.05f * sin(t * 2.0f);
    }

    // interaction: the object reacts and comes back to its initial state
    if (interacting && interactObject == i)
    {
        float amount = getInteractionAmount();
        int type = interactType[currentRoom][i];
        if (type == ANIM_ROTATE) angleY += interactAmount[currentRoom][i] * amount;
        if (type == ANIM_TRANSLATE) position.y += interactAmount[currentRoom][i] * amount;
        if (type == ANIM_SCALE) scale = scale * (1.0f + interactAmount[currentRoom][i] * amount);
    }

    glm::mat4 model = glm::mat4(1.0f);
    model = glm::translate(model, position);
    model = glm::rotate(model, glm::radians(angleY), glm::vec3(0.0f, 1.0f, 0.0f));
    model = glm::translate(model, glm::vec3(sway, 0.0f, 0.0f));
    model = glm::rotate(model, glm::radians(spinZ), glm::vec3(0.0f, 0.0f, 1.0f));
    model = glm::rotate(model, glm::radians(rockX), glm::vec3(1.0f, 0.0f, 0.0f));
    model = glm::scale(model, glm::vec3(scale));
    return model;
}

// ---------------------------------------------------------------------
// GUI: four view buttons, icons, crosshair and horror indicator
// Source: Lab 3 - main.cpp lines 277-281 (translate + scale a shape, set
//         u_Transform and u_Highlight, draw it), line 273 (glDrawElements)
// ---------------------------------------------------------------------
const float BUTTON_X[4] = { -0.27f, -0.09f, 0.09f, 0.27f };
const float BUTTON_Y = 0.86f;
const float BUTTON_WIDTH = 0.15f;
const float BUTTON_HEIGHT = 0.16f;

glm::mat4 makeTransform(float x, float y, float width, float height)
{
    glm::mat4 transform = glm::translate(glm::mat4(1.0f), glm::vec3(x, y, 0.0f));
    transform = glm::scale(transform, glm::vec3(width, height, 1.0f));
    return transform;
}

void drawQuad(Shader& guiShader, unsigned int vao, glm::mat4 transform, float highlight)
{
    guiShader.setMat4("u_Transform", transform);
    guiShader.setFloat("u_Highlight", highlight);
    glBindVertexArray(vao);
    glDrawElements(GL_TRIANGLES, 6, GL_UNSIGNED_INT, 0);
}

// a white frame: a white quad with a smaller quad of the button colour on top
void drawFrame(Shader& guiShader, unsigned int grayVAO, unsigned int whiteVAO, float x, float y, float width, float height, float highlight)
{
    drawQuad(guiShader, whiteVAO, makeTransform(x, y, width, height), 0.0f);
    drawQuad(guiShader, grayVAO, makeTransform(x, y, width - 0.008f, height - 0.014f), highlight);
}

void drawGUI(Shader& guiShader, unsigned int grayVAO, unsigned int whiteVAO)
{
    // The 2D GUI is drawn like Lab 3, which never enables the depth test: every
    // quad is drawn over the 3D scene and over the quads drawn before it.
    glDisable(GL_DEPTH_TEST);
    guiShader.use();

    for (int i = 0; i < 4; i++)
    {
        float highlight = (i == currentView) ? 1.0f : 0.0f;   // Lab 3 line 272: active = highlighted
        float x = BUTTON_X[i];
        drawQuad(guiShader, grayVAO, makeTransform(x, BUTTON_Y, BUTTON_WIDTH, BUTTON_HEIGHT), highlight);
        if (i == VIEW_TOP)   drawFrame(guiShader, grayVAO, whiteVAO, x, BUTTON_Y, 0.04f, 0.07f, highlight);    // square
        if (i == VIEW_FRONT) drawFrame(guiShader, grayVAO, whiteVAO, x, BUTTON_Y, 0.07f, 0.05f, highlight);    // horizontal rectangle
        if (i == VIEW_SIDE)  drawFrame(guiShader, grayVAO, whiteVAO, x, BUTTON_Y, 0.025f, 0.09f, highlight);   // vertical rectangle
        if (i == VIEW_PERSPECTIVE)                                                                             // cube: two squares
        {
            drawFrame(guiShader, grayVAO, whiteVAO, x + 0.008f, BUTTON_Y + 0.014f, 0.035f, 0.062f, highlight);
            drawFrame(guiShader, grayVAO, whiteVAO, x - 0.008f, BUTTON_Y - 0.014f, 0.035f, 0.062f, highlight);
        }
    }

    // crosshair
    drawQuad(guiShader, whiteVAO, makeTransform(0.0f, 0.0f, 0.03f, 0.005f), 0.0f);
    drawQuad(guiShader, whiteVAO, makeTransform(0.0f, 0.0f, 0.003f, 0.05f), 0.0f);

    // horror indicator (upper right): gray = off, red = on
    drawQuad(guiShader, grayVAO, makeTransform(0.95f, 0.9f, 0.04f, 0.07f), horrorMode ? 1.0f : 0.0f);

    glEnable(GL_DEPTH_TEST);   // back on for the 3D scene of the next frame
}

// ---------------------------------------------------------------------
// Shaders
// Source: Lab 5 - 6_multiple_lights.cpp lines 64-255
// Changes: the Material samplers are named texture_diffuse1 / texture_specular1
//          because Lab 4 mesh.h (line 64) sets exactly these uniform names, and
//          NR_POINT_LIGHTS is 1 (one lamp). Everything else is unchanged.
// ---------------------------------------------------------------------
// the lit object
const char* lightingVS = R"(
#version 430 core
layout (location = 0) in vec3 aPos;
layout (location = 1) in vec3 aNormal;
layout (location = 2) in vec2 aTexCoords;

out vec3 FragPos;
out vec3 Normal;
out vec2 TexCoords;

uniform mat4 model;
uniform mat4 view;
uniform mat4 projection;

void main()
{
    FragPos = vec3(model * vec4(aPos, 1.0));
    Normal = mat3(transpose(inverse(model))) * aNormal;
    TexCoords = aTexCoords;

    gl_Position = projection * view * vec4(FragPos, 1.0);
}
)";

const char* lightingFS = R"(
#version 430 core
out vec4 FragColor;

struct Material {
    sampler2D texture_diffuse1;
    sampler2D texture_specular1;
    float shininess;
};

struct DirLight {
    vec3 direction;

    vec3 ambient;
    vec3 diffuse;
    vec3 specular;
};

struct PointLight {
    vec3 position;

    float constant;
    float linear;
    float quadratic;

    vec3 ambient;
    vec3 diffuse;
    vec3 specular;
};

struct SpotLight {
    vec3 position;
    vec3 direction;
    float cutOff;
    float outerCutOff;

    float constant;
    float linear;
    float quadratic;

    vec3 ambient;
    vec3 diffuse;
    vec3 specular;
};

#define NR_POINT_LIGHTS 1

in vec3 FragPos;
in vec3 Normal;
in vec2 TexCoords;

uniform vec3 viewPos;
uniform DirLight dirLight;
uniform PointLight pointLights[NR_POINT_LIGHTS];
uniform SpotLight spotLight;
uniform Material material;

// function prototypes
vec3 CalcDirLight(DirLight light, vec3 normal, vec3 viewDir);
vec3 CalcPointLight(PointLight light, vec3 normal, vec3 fragPos, vec3 viewDir);
vec3 CalcSpotLight(SpotLight light, vec3 normal, vec3 fragPos, vec3 viewDir);

void main()
{
    // properties
    vec3 norm = normalize(Normal);
    vec3 viewDir = normalize(viewPos - FragPos);

    // phase 1: directional lighting
    vec3 result = CalcDirLight(dirLight, norm, viewDir);
    // phase 2: point lights
    for (int i = 0; i < NR_POINT_LIGHTS; i++)
        result += CalcPointLight(pointLights[i], norm, FragPos, viewDir);
    // phase 3: spot light
    result += CalcSpotLight(spotLight, norm, FragPos, viewDir);

    FragColor = vec4(result, 1.0);
}

// calculates the color when using a directional light.
vec3 CalcDirLight(DirLight light, vec3 normal, vec3 viewDir)
{
    vec3 lightDir = normalize(-light.direction);
    // diffuse shading
    float diff = max(dot(normal, lightDir), 0.0);
    // specular shading
    vec3 reflectDir = reflect(-lightDir, normal);
    float spec = pow(max(dot(viewDir, reflectDir), 0.0), material.shininess);
    // combine results
    vec3 ambient = light.ambient * vec3(texture(material.texture_diffuse1, TexCoords));
    vec3 diffuse = light.diffuse * diff * vec3(texture(material.texture_diffuse1, TexCoords));
    vec3 specular = light.specular * spec * vec3(texture(material.texture_specular1, TexCoords));
    return (ambient + diffuse + specular);
}

// calculates the color when using a point light.
vec3 CalcPointLight(PointLight light, vec3 normal, vec3 fragPos, vec3 viewDir)
{
    vec3 lightDir = normalize(light.position - fragPos);
    // diffuse shading
    float diff = max(dot(normal, lightDir), 0.0);
    // specular shading
    vec3 reflectDir = reflect(-lightDir, normal);
    float spec = pow(max(dot(viewDir, reflectDir), 0.0), material.shininess);
    // attenuation
    float distance = length(light.position - fragPos);
    float attenuation = 1.0 / (light.constant + light.linear * distance + light.quadratic * (distance * distance));
    // combine results
    vec3 ambient = light.ambient * vec3(texture(material.texture_diffuse1, TexCoords));
    vec3 diffuse = light.diffuse * diff * vec3(texture(material.texture_diffuse1, TexCoords));
    vec3 specular = light.specular * spec * vec3(texture(material.texture_specular1, TexCoords));
    ambient *= attenuation;
    diffuse *= attenuation;
    specular *= attenuation;
    return (ambient + diffuse + specular);
}

// calculates the color when using a spot light.
vec3 CalcSpotLight(SpotLight light, vec3 normal, vec3 fragPos, vec3 viewDir)
{
    vec3 lightDir = normalize(light.position - fragPos);
    // diffuse shading
    float diff = max(dot(normal, lightDir), 0.0);
    // specular shading
    vec3 reflectDir = reflect(-lightDir, normal);
    float spec = pow(max(dot(viewDir, reflectDir), 0.0), material.shininess);
    // attenuation
    float distance = length(light.position - fragPos);
    float attenuation = 1.0 / (light.constant + light.linear * distance + light.quadratic * (distance * distance));
    // spotlight intensity
    float theta = dot(lightDir, normalize(-light.direction));
    float epsilon = light.cutOff - light.outerCutOff;
    float intensity = clamp((theta - light.outerCutOff) / epsilon, 0.0, 1.0);
    // combine results
    vec3 ambient = light.ambient * vec3(texture(material.texture_diffuse1, TexCoords));
    vec3 diffuse = light.diffuse * diff * vec3(texture(material.texture_diffuse1, TexCoords));
    vec3 specular = light.specular * spec * vec3(texture(material.texture_specular1, TexCoords));
    ambient *= attenuation * intensity;
    diffuse *= attenuation * intensity;
    specular *= attenuation * intensity;
    return (ambient + diffuse + specular);
}
)";

// the light source cube: always white, never lit
const char* lightCubeVS = R"(
#version 430 core
layout (location = 0) in vec3 aPos;

uniform mat4 model;
uniform mat4 view;
uniform mat4 projection;

void main()
{
    gl_Position = projection * view * model * vec4(aPos, 1.0);
}
)";

const char* lightCubeFS = R"(
#version 430 core
out vec4 FragColor;

void main()
{
    FragColor = vec4(1.0); // set all 4 vector values to 1.0
}
)";

// GUI shader
// Source: Lab 3 - main.cpp lines 21-51 (u_Transform, vertex colour, u_Highlight)
// Change: the highlight colour is dark red instead of yellow (line 48).
const char* vertexShaderSource = R"(
#version 430 core

layout (location = 0) in vec3 aPos; //You've got positions
layout (location = 1) in vec3 aColor; //You've got colors!

out vec3 vColor;

uniform mat4 u_Transform; //And your transformations, wooo!

void main()
{
    gl_Position = u_Transform * vec4(aPos, 1.0);
    vColor = aColor;
}
)";

const char* fragmentShaderSource = R"(
#version 430 core

in vec3 vColor;
out vec4 FragColor; //We've got colours coming in and colors coming out!

uniform float u_Highlight; //Whether or not we want it red! 0 for no, 1 for yes

void main()
{
    vec3 finalColor = mix(vColor, vec3(0.45, 0.04, 0.04), u_Highlight); //Calculating the color we want at last, uses interpolation (WOW)
    FragColor = vec4(finalColor, 1.0);
}
)";

// =====================================================================
// main
// =====================================================================
int main()
{
    // Source: Lab 4 - Lab4Camera.cpp lines 431-460 (window, OpenGL 4.3 core, callbacks, GLAD)
    if (!glfwInit()) return -1;

    glfwWindowHint(GLFW_CONTEXT_VERSION_MAJOR, 4);
    glfwWindowHint(GLFW_CONTEXT_VERSION_MINOR, 3);
    glfwWindowHint(GLFW_OPENGL_PROFILE, GLFW_OPENGL_CORE_PROFILE);

    GLFWwindow* window = glfwCreateWindow(g_screenWidth, g_screenHeight, "Haunted House", nullptr, nullptr);
    if (!window) {
        std::cerr << "Failed to create window\n";
        glfwTerminate();
        return -1;
    }
    glfwMakeContextCurrent(window);
    glfwSwapInterval(1);   // v-sync

    glfwSetFramebufferSizeCallback(window, framebufferSizeCallback);
    glfwSetKeyCallback(window, keyCallback);
    glfwSetMouseButtonCallback(window, mouseButtonCallback);   // Lab 3 - main.cpp line 150

    if (!gladLoadGLLoader((GLADloadproc)glfwGetProcAddress)) {
        std::cerr << "Failed to init GLAD\n";
        return -1;
    }

    // Source: Lab 4 - 3D models template main.cpp lines 86-89
    glfwGetFramebufferSize(window, &g_screenWidth, &g_screenHeight);
    glViewport(0, 0, g_screenWidth, g_screenHeight);
    glEnable(GL_DEPTH_TEST);

    // Source: Lab 5 - 6_multiple_lights.cpp lines 297-298 (+ the Lab 3 GUI shader)
    Shader lightingShader(lightingVS, lightingFS);
    Shader lightCubeShader(lightCubeVS, lightCubeFS);
    Shader guiShader(vertexShaderSource, fragmentShaderSource);

    // Source: Lab 5 - 6_multiple_lights.cpp lines 300-345 (cube vertices) and
    //         lines 365-374 (the light cube VAO only needs the positions)
    float vertices[] = {
        // positions          // normals           // texture coords
         -0.5f,  -0.5f,  -0.5f,   0.0f,   0.0f,  -1.0f,   0.0f,   0.0f,
          0.5f,  -0.5f,  -0.5f,   0.0f,   0.0f,  -1.0f,   1.0f,   0.0f,
          0.5f,   0.5f,  -0.5f,   0.0f,   0.0f,  -1.0f,   1.0f,   1.0f,
          0.5f,   0.5f,  -0.5f,   0.0f,   0.0f,  -1.0f,   1.0f,   1.0f,
         -0.5f,   0.5f,  -0.5f,   0.0f,   0.0f,  -1.0f,   0.0f,   1.0f,
         -0.5f,  -0.5f,  -0.5f,   0.0f,   0.0f,  -1.0f,   0.0f,   0.0f,

         -0.5f,  -0.5f,   0.5f,   0.0f,   0.0f,   1.0f,   0.0f,   0.0f,
          0.5f,  -0.5f,   0.5f,   0.0f,   0.0f,   1.0f,   1.0f,   0.0f,
          0.5f,   0.5f,   0.5f,   0.0f,   0.0f,   1.0f,   1.0f,   1.0f,
          0.5f,   0.5f,   0.5f,   0.0f,   0.0f,   1.0f,   1.0f,   1.0f,
         -0.5f,   0.5f,   0.5f,   0.0f,   0.0f,   1.0f,   0.0f,   1.0f,
         -0.5f,  -0.5f,   0.5f,   0.0f,   0.0f,   1.0f,   0.0f,   0.0f,

         -0.5f,   0.5f,   0.5f,  -1.0f,   0.0f,   0.0f,   1.0f,   0.0f,
         -0.5f,   0.5f,  -0.5f,  -1.0f,   0.0f,   0.0f,   1.0f,   1.0f,
         -0.5f,  -0.5f,  -0.5f,  -1.0f,   0.0f,   0.0f,   0.0f,   1.0f,
         -0.5f,  -0.5f,  -0.5f,  -1.0f,   0.0f,   0.0f,   0.0f,   1.0f,
         -0.5f,  -0.5f,   0.5f,  -1.0f,   0.0f,   0.0f,   0.0f,   0.0f,
         -0.5f,   0.5f,   0.5f,  -1.0f,   0.0f,   0.0f,   1.0f,   0.0f,

          0.5f,   0.5f,   0.5f,   1.0f,   0.0f,   0.0f,   1.0f,   0.0f,
          0.5f,   0.5f,  -0.5f,   1.0f,   0.0f,   0.0f,   1.0f,   1.0f,
          0.5f,  -0.5f,  -0.5f,   1.0f,   0.0f,   0.0f,   0.0f,   1.0f,
          0.5f,  -0.5f,  -0.5f,   1.0f,   0.0f,   0.0f,   0.0f,   1.0f,
          0.5f,  -0.5f,   0.5f,   1.0f,   0.0f,   0.0f,   0.0f,   0.0f,
          0.5f,   0.5f,   0.5f,   1.0f,   0.0f,   0.0f,   1.0f,   0.0f,

         -0.5f,  -0.5f,  -0.5f,   0.0f,  -1.0f,   0.0f,   0.0f,   1.0f,
          0.5f,  -0.5f,  -0.5f,   0.0f,  -1.0f,   0.0f,   1.0f,   1.0f,
          0.5f,  -0.5f,   0.5f,   0.0f,  -1.0f,   0.0f,   1.0f,   0.0f,
          0.5f,  -0.5f,   0.5f,   0.0f,  -1.0f,   0.0f,   1.0f,   0.0f,
         -0.5f,  -0.5f,   0.5f,   0.0f,  -1.0f,   0.0f,   0.0f,   0.0f,
         -0.5f,  -0.5f,  -0.5f,   0.0f,  -1.0f,   0.0f,   0.0f,   1.0f,

         -0.5f,   0.5f,  -0.5f,   0.0f,   1.0f,   0.0f,   0.0f,   1.0f,
          0.5f,   0.5f,  -0.5f,   0.0f,   1.0f,   0.0f,   1.0f,   1.0f,
          0.5f,   0.5f,   0.5f,   0.0f,   1.0f,   0.0f,   1.0f,   0.0f,
          0.5f,   0.5f,   0.5f,   0.0f,   1.0f,   0.0f,   1.0f,   0.0f,
         -0.5f,   0.5f,   0.5f,   0.0f,   1.0f,   0.0f,   0.0f,   0.0f,
         -0.5f,   0.5f,  -0.5f,   0.0f,   1.0f,   0.0f,   0.0f,   1.0f,
    };
    unsigned int VBO, lightCubeVAO;
    glGenBuffers(1, &VBO);
    glBindBuffer(GL_ARRAY_BUFFER, VBO);
    glBufferData(GL_ARRAY_BUFFER, sizeof(vertices), vertices, GL_STATIC_DRAW);

    glGenVertexArrays(1, &lightCubeVAO);
    glBindVertexArray(lightCubeVAO);

    glBindBuffer(GL_ARRAY_BUFFER, VBO);
    // note that we only need the position for the lamp: we skip the other attributes
    glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, 8 * sizeof(float), (void*)0);
    glEnableVertexAttribArray(0);

    // GUI quads: a dark gray one and a white one, each with its own VAO
    // Source: Lab 3 - 2vs.cpp lines 212-245 (two VAOs, two VBOs, one EBO) and
    //         Lab 3 - main.cpp lines 191-195 (indices), 209-230 (VAO / VBO / EBO)
    float grayQuad[] = {
        -0.5f, -0.5f, 0.0f,   0.16f, 0.16f, 0.16f,
         0.5f, -0.5f, 0.0f,   0.16f, 0.16f, 0.16f,
         0.5f,  0.5f, 0.0f,   0.16f, 0.16f, 0.16f,
        -0.5f,  0.5f, 0.0f,   0.16f, 0.16f, 0.16f
    };
    float whiteQuad[] = {
        -0.5f, -0.5f, 0.0f,   0.92f, 0.92f, 0.92f,
         0.5f, -0.5f, 0.0f,   0.92f, 0.92f, 0.92f,
         0.5f,  0.5f, 0.0f,   0.92f, 0.92f, 0.92f,
        -0.5f,  0.5f, 0.0f,   0.92f, 0.92f, 0.92f
    };
    GLuint indices[] = {
        0, 1, 2,
        2, 3, 0
    };
    GLuint guiVAO[2], guiVBO[2], guiEBO;
    glGenVertexArrays(2, guiVAO);
    glGenBuffers(2, guiVBO);
    glGenBuffers(1, &guiEBO);

    glBindVertexArray(guiVAO[0]);
    glBindBuffer(GL_ARRAY_BUFFER, guiVBO[0]);
    glBufferData(GL_ARRAY_BUFFER, sizeof(grayQuad), grayQuad, GL_STATIC_DRAW);
    glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, guiEBO);
    glBufferData(GL_ELEMENT_ARRAY_BUFFER, sizeof(indices), indices, GL_STATIC_DRAW);
    glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, 6 * sizeof(float), (void*)0);
    glEnableVertexAttribArray(0);
    glVertexAttribPointer(1, 3, GL_FLOAT, GL_FALSE, 6 * sizeof(float), (void*)(3 * sizeof(float)));
    glEnableVertexAttribArray(1);

    glBindVertexArray(guiVAO[1]);
    glBindBuffer(GL_ARRAY_BUFFER, guiVBO[1]);
    glBufferData(GL_ARRAY_BUFFER, sizeof(whiteQuad), whiteQuad, GL_STATIC_DRAW);
    glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, guiEBO);
    glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, 6 * sizeof(float), (void*)0);
    glEnableVertexAttribArray(0);
    glVertexAttribPointer(1, 3, GL_FLOAT, GL_FALSE, 6 * sizeof(float), (void*)(3 * sizeof(float)));
    glEnableVertexAttribArray(1);

    glBindBuffer(GL_ARRAY_BUFFER, 0);
    glBindVertexArray(0);

    // Imported models
    // Source: Lab 4 - 3D models template main.cpp line 95 (Model ourModel("models/backpack/backpack.obj"))
    // Adapted: one Model per object, kept in an array per room.
    Model livingRoomShell("models/living_room_shell/living_room_shell.obj");
    Model bedroomShell("models/bedroom_shell/bedroom_shell.obj");
    Model playerModel("models/player/player.obj");
    Model livingRoomModels[OBJECT_COUNT] = {
        Model("models/living_door/living_door.obj"),
        Model("models/wall_clock/wall_clock_1k.gltf"),
        Model("models/wooden_bookshelf_worn/wooden_bookshelf_worn_1k.gltf"),
        Model("models/Sofa_01/Sofa_01_1k.gltf"),
        Model("models/living_floor_lamp/living_floor_lamp.obj"),
        Model("models/fancy_picture_frame_02/fancy_picture_frame_02_1k.gltf"),
        Model("models/CoffeeTable_01/CoffeeTable_01_1k.gltf"),
        Model("models/Television_01/Television_01_1k.gltf")
    };
    Model bedroomModels[OBJECT_COUNT] = {
        Model("models/GothicBed_01/GothicBed_01_1k.gltf"),
        Model("models/bedroom_doll/bedroom_doll.obj"),
        Model("models/wooden_crate_01/wooden_crate_01_1k.gltf"),
        Model("models/bedroom_wardrobe/bedroom_wardrobe.obj"),
        Model("models/ornate_mirror_01/ornate_mirror_01_1k.gltf"),
        Model("models/ClassicConsole_01/ClassicConsole_01_1k.gltf"),
        Model("models/Rockingchair_01/Rockingchair_01_1k.gltf"),
        Model("models/bedroom_alarm_clock/bedroom_alarm_clock.obj")
    };
    setupRooms();
    switchRoom(0);

    float lastTitleUpdate = 0.0f;

    // render loop
    while (!glfwWindowShouldClose(window))
    {
        // per-frame time logic (Source: Lab 5 - 6_multiple_lights.cpp lines 393-395)
        float currentFrame = static_cast<float>(glfwGetTime());
        deltaTime = currentFrame - lastFrame;
        lastFrame = currentFrame;

        processInput(window, deltaTime);

        // Project-specific: interaction timer (PDF p.3: back to normal navigation)
        if (interacting)
        {
            interactTime += deltaTime;
            if (interactTime >= INTERACT_DURATION)
            {
                interacting = false;
                interactObject = -1;
            }
        }

        // mouse click on a view button
        // Source: Lab 3 - main.cpp lines 252-263 (corners through the transform,
        //         cursor -> NDC, pointInTriangle). Adapted: a button is two triangles.
        if (isMousePressed)
        {
            double mouseX, mouseY;
            glfwGetCursorPos(window, &mouseX, &mouseY);
            glm::vec2 cursorNDC(
                (2.0f * (float)mouseX) / g_screenWidth - 1.0f,
                1.0f - (2.0f * (float)mouseY) / g_screenHeight // GLFW's y-axis is pointing upwards; Computers's y-axis is pointing downwards
            );
            for (int i = 0; i < 4; i++)
            {
                glm::mat4 buttonTransform = makeTransform(BUTTON_X[i], BUTTON_Y, BUTTON_WIDTH, BUTTON_HEIGHT);
                glm::vec2 a = glm::vec2(buttonTransform * glm::vec4(-0.5f, -0.5f, 0.0f, 1.0f));
                glm::vec2 b = glm::vec2(buttonTransform * glm::vec4(0.5f, -0.5f, 0.0f, 1.0f));
                glm::vec2 c = glm::vec2(buttonTransform * glm::vec4(0.5f, 0.5f, 0.0f, 1.0f));
                glm::vec2 d = glm::vec2(buttonTransform * glm::vec4(-0.5f, 0.5f, 0.0f, 1.0f));
                if (pointInTriangle(cursorNDC, a, b, c) || pointInTriangle(cursorNDC, a, c, d))
                    selectView(i);
            }
            isMousePressed = false;   // Project-specific: one click = one button press
        }

        // render
        glClearColor(0.01f, 0.01f, 0.02f, 1.0f);
        glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);

        glm::vec3 eye;
        glm::mat4 view, projection;
        computeCamera(currentFrame, eye, view, projection);

        // lit, textured models (Source: Lab 5 - 6_multiple_lights.cpp lines 406-464 and
        // Lab 4 - 3D models template main.cpp lines 107-123)
        lightingShader.use();
        setLights(lightingShader, eye, currentFrame);
        lightingShader.setMat4("projection", projection);
        lightingShader.setMat4("view", view);

        lightingShader.setMat4("model", glm::mat4(1.0f));
        if (currentRoom == 0)
            livingRoomShell.Draw(lightingShader);
        else
            bedroomShell.Draw(lightingShader);

        Model* models = (currentRoom == 0) ? livingRoomModels : bedroomModels;
        for (int i = 0; i < OBJECT_COUNT; i++)
        {
            lightingShader.setMat4("model", getObjectMatrix(i, currentFrame));
            models[i].Draw(lightingShader);
        }

        // the player model: hidden in first person (the camera is inside its head)
        // and while the camera shows an interaction
        if (!(currentView == VIEW_PERSPECTIVE && !thirdPerson) && !interacting)
        {
            glm::mat4 model = glm::mat4(1.0f);
            model = glm::translate(model, glm::vec3(g_cameraPos.x, 0.0f, g_cameraPos.z));
            model = glm::rotate(model, glm::radians(90.0f - g_yaw), glm::vec3(0.0f, 1.0f, 0.0f));   // Project-specific: face the walking direction
            lightingShader.setMat4("model", model);
            playerModel.Draw(lightingShader);
        }

        // the lamp bulb (Source: Lab 5 - 6_multiple_lights.cpp lines 487-499)
        if (lampOn)
        {
            lightCubeShader.use();
            lightCubeShader.setMat4("projection", projection);
            lightCubeShader.setMat4("view", view);
            glm::mat4 model = glm::mat4(1.0f);
            model = glm::translate(model, lampPosition[currentRoom]);
            model = glm::scale(model, glm::vec3(0.06f)); // a smaller cube
            lightCubeShader.setMat4("model", model);
            glBindVertexArray(lightCubeVAO);
            glDrawArrays(GL_TRIANGLES, 0, 36);
        }

        drawGUI(guiShader, guiVAO[0], guiVAO[1]);

        // window title text (Source: Lab 4 - Lab4Camera.cpp lines 602-611)
        if (currentFrame - lastTitleUpdate > 0.25f) {
            const char* viewName = "Top";
            if (currentView == VIEW_FRONT) viewName = "Front";
            if (currentView == VIEW_SIDE) viewName = "Side";
            if (currentView == VIEW_PERSPECTIVE) viewName = thirdPerson ? "Third Person" : "First Person";
            char title[256];
            std::snprintf(title, sizeof(title),
                "Haunted House | %s | View: %s | Horror: %s | WASD move, Arrows look, E interact, 1-4 views, F1/F2 rooms, H horror, F/L lights",
                roomName[currentRoom], viewName, horrorMode ? "ON" : "OFF");
            glfwSetWindowTitle(window, title);
            lastTitleUpdate = currentFrame;
        }

        glfwSwapBuffers(window);
        glfwPollEvents();
    }

    // de-allocate all resources (Source: Lab 5 - 6_multiple_lights.cpp lines 509-513)
    glDeleteVertexArrays(1, &lightCubeVAO);
    glDeleteBuffers(1, &VBO);
    glDeleteVertexArrays(2, guiVAO);
    glDeleteBuffers(2, guiVBO);
    glDeleteBuffers(1, &guiEBO);

    glfwTerminate();
    return 0;
}
