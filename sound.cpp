// Sound effects (BONUS) - see sound.h. NOT from the labs.
// Windows multimedia API: mciSendString sends text commands such as
// "open <file> alias <name>", "play <name>" and "stop <name>".
// The "mpegvideo" device type lets several sounds play at the same time
// and supports "repeat" for the background music.
#include <windows.h>
#include <mmsystem.h>
#include <string>
#include "sound.h"

static const char* SOUND_NAMES[] = {
    "footstep", "bump", "view_click", "light_click", "whoosh",
    "ambience", "horror_sting", "heartbeat",
    "door_creak", "chest_open", "thud", "clock_chime",
    "lamp_buzz", "music_box", "whisper", "alarm_ring"
};
static const int SOUND_COUNT = sizeof(SOUND_NAMES) / sizeof(SOUND_NAMES[0]);

static void sendCommand(const std::string& command)
{
    // if there is no sound card the command just fails and the game goes on silently
    mciSendStringA(command.c_str(), NULL, 0, NULL);
}

void initSounds()
{
    for (int i = 0; i < SOUND_COUNT; i++)
    {
        // full path of sounds/<name>.wav next to the models folder
        std::string relative = std::string("sounds\\") + SOUND_NAMES[i] + ".wav";
        char fullPath[MAX_PATH];
        GetFullPathNameA(relative.c_str(), MAX_PATH, fullPath, NULL);
        sendCommand("open \"" + std::string(fullPath) + "\" type mpegvideo alias " + SOUND_NAMES[i]);
    }
}

void playSound(const char* name)
{
    sendCommand(std::string("seek ") + name + " to start");
    sendCommand(std::string("play ") + name);
}

void loopSound(const char* name)
{
    sendCommand(std::string("seek ") + name + " to start");
    sendCommand(std::string("play ") + name + " repeat");
}

void stopSound(const char* name)
{
    sendCommand(std::string("stop ") + name);
}

void closeSounds()
{
    sendCommand("close all");
}
