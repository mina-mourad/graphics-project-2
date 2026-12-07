// =====================================================================
//  Sound effects (BONUS part of the project)
//
//  NOT from the labs: the labs have no audio at all. The project PDF allows
//  "any additional libraries", so we use the Windows multimedia API
//  (winmm.lib, mciSendString). It is part of Windows itself, nothing is
//  downloaded. The .wav files in sounds/ are made by tools/generate_sounds.py.
//
//  Kept in its own .cpp file so <windows.h> is never mixed with glad.h.
// =====================================================================
#pragma once

void initSounds();                    // opens every sounds/<name>.wav once
void playSound(const char* name);     // plays a sound once, from the start
void loopSound(const char* name);     // plays a sound again and again (music)
void stopSound(const char* name);
void closeSounds();
