// SPDX-License-Identifier: LGPL-3.0-only
#pragma once

// Embedded PNGs (resource type "PNG", as required by Nexus' Textures_*FromResource).
#define IDB_ICON        101
#define IDB_ICON_HOVER  102
#define IDB_GEAR        103 // the settings gear on the library's toolbar (white, tinted when drawn)

// Built-in language files (resource type "LOCALE"), from localization\ (docs/design.md, "Languages").
// en.json is the list of every English text: only its keys are accepted from other files.
#define IDR_LANG_EN     201
#define IDR_LANG_DE     202
#define IDR_LANG_FR     203
#define IDR_LANG_ES     204
#define IDR_LANG_PT_BR  205

// CHANGELOG.md (resource type "NOTES"), for "What's new" after an update (docs/design.md, "Update notes").
#define IDR_CHANGELOG   301

// The special character picker's font (resource type "TTF"), made by tools/build_symbol_font.py
// under the SIL Open Font License (resources/fonts/).
#define IDR_SYMBOL_FONT 401
// The button boxes' icons, made by tools/build_icon_font.py: CC BY 3.0 (THIRD-PARTY-NOTICES.txt).
#define IDR_ICON_FONT   402

// The licence notices of the outside code and fonts built into the DLL (resource type "LICENCE"):
// the updater ships only the DLL, so they have to travel in it. Shown by the settings' "Licences".
#define IDR_NOTICES         501
#define IDR_OFL_JULIAMONO   502
#define IDR_OFL_MPLUS1P     503
