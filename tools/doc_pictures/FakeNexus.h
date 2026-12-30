// SPDX-License-Identifier: LGPL-3.0-only
#pragma once

// A stand-in for Nexus: loads the real addon DLL without the game and gives it what it asks Nexus
// for. Nothing the addon does here can leave this program:
//  - it's never given a game window, and it only sends to one, so every send is refused;
//  - the Windows functions that reach the player's files, clipboard, keyboard, browser or the
//    network are replaced in the addon (Guard in the .cpp), and it isn't loaded if that fails. Its
//    downloads are answered from files on this PC (Serve), or not at all.
//
// Nexus' fonts and colours are read from the Nexus on this PC, each time. They aren't ours to
// share, so they're never copied into the repository.

#include <cstdint>
#include <filesystem>
#include <string>

#include "imgui.h"

namespace FakeNexus
{
    struct Options
    {
        std::filesystem::path Nexus; // Nexus' DLL (d3d11.dll in the game's folder)
        std::filesystem::path Addon; // GW2_Chat_Messages.dll
        std::filesystem::path Home;  // the addon folder to use: ours, made for this run
        float    Scale = 1.0f;       // 1.5: everything one and a half times as big
        int      Width = 0, Height = 0;
        uint32_t MapId = 50;         // Lion's Arch
        bool     ChatBound = true;   // the Chat key is set in Nexus
        bool     Opens = false;      // the addon is told that a page or folder opened. Nothing ever does
        int      ZoneSec = 0;        // the addon's local time minus UTC, when FakeZone is on (`clock`)
        bool     FakeZone = false;
        bool     Title = false;      // TitleFont is wanted (only then: a font more moves the others in the texture)
    };

    void Load(const Options& aOptions); // throws std::runtime_error
    void Unload();

    // The address that ends in aEnd has this file. Without any, the addon can't connect; with some, the
    // others answer "404". Also while the addon runs.
    void Serve(const std::string& aEnd, std::string aFile);

    // Around a frame: builds the fonts again if they changed, and draws the addon.
    void BeforeFrame();
    void DrawAddon();
    void DrawOptions(); // the addon's part of Nexus' options, in the window the caller has begun
    void DrawIconMenu(); // the addon's menu on its icon in Nexus' bar, in the pop-up the caller has begun
    void ChatBox(bool aOpen); // the player has the game's chat box open: only what the addon is told

    void    Press(const char* aBind);            // an input bind ("KB_CHATMSG_TOGGLE")
    void    Message(unsigned aMessage, uint64_t aParam); // a window message, for the addon's hooks only
    bool    TakesCharacter(uint16_t aUnit);      // the addon took it (its text field has the keyboard)
    void SetClipboard(std::string aText);        // the addon's clipboard here: never the PC's
    ImFont* CaptionFont();                       // Nexus' font, big
    ImFont* TitleFont();                         // and bigger, for a card
}
