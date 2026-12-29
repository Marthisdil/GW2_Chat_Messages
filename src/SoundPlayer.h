// SPDX-License-Identifier: LGPL-3.0-only
#pragma once

// Plays the sounds of scheduled macros on one thread of its own, started by the first sound or list
// (docs/design.md, "Sounds for scheduled macros"): it reads the files and the registry, and it's the only one
// that uses waveOut. Every function here returns at once, so the render thread may call it; only Shutdown waits.
// One sound at a time: a new one takes the place of the one before it. Nothing here sends anything.
// No Nexus or ImGui dependency. Tested by tests/SoundPlayerTests.cpp with made-up parts.

#include <cstdint>
#include <filesystem>
#include <functional>
#include <memory>
#include <string>

#include "Sound.h"

namespace SoundPlayer
{
    // Plays aName (a name from Sound, already resolved) at aVolume percent; its number, never 0. One that can't
    // be played gives Windows' default sound. An empty name or volume 0: nothing happens.
    uint64_t Play(const std::string& aName, int aVolume);
    void     Stop();
    uint64_t Playing(); // the number of the sound that waits or plays; 0: none

    void Refresh(); // looks again which sounds are there
    std::shared_ptr<const Sound::List> Listed(); // the last look; null: none yet

    // Where problems go (each sound's once), called on the player's thread. Before the first Play.
    void SetLog(std::function<void(const std::string&)> aLog);
    // Where the player's own files are; only files right in it count, no links. It needn't be there. Before the first Play or Refresh.
    void SetFolder(std::filesystem::path aFolder);

    // Whether aPath is on a network drive, also through a link: found out without asking the network, where a drive that's gone
    // would keep the caller waiting. True as well for a link that can't be read. On the player's thread, and for the tests.
    bool OnNetwork(const std::filesystem::path& aPath);

    void Shutdown(); // ends the sound at once and joins the thread. A later Play starts it again.

    // What's outside: for the tests. A null member is the real one.
    struct Parts
    {
        // kWindows too: Ok without samples when it's turned off in Windows.
        std::function<Sound::Check(const std::string& aName, Sound::Wave& aOut)> Load;
        std::function<bool(const Sound::Wave& aWave, void* aWakeEvent)> Start; // false: no device
        std::function<bool()> Done;
        std::function<void()> Close; // after every Start that gave true
        std::function<void()> Beep;
    };
    void SetParts(Parts aParts);
}
