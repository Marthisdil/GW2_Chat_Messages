// SPDX-License-Identifier: LGPL-3.0-only
#include "BoxSymbols.h"

#include <iterator>
#include <vector>

#include "CharPicker.h"
#include "Localization.h"

// The symbols a button box's square can show (docs/design.md, "Button boxes", "Game symbols"), in the
// order of docs/reference/button-box-symbols.md (tests/BoxSymbolsTests.cpp compares the two).
//
// - **An icon's number is saved** in a square's label: never change one or use it again. A new icon
//   gets the next free number, whatever its group. How to add one: the reference list.
// - The icons are from game-icons.net, CC BY 3.0. The artist and the icon's name are for the credits
//   (THIRD-PARTY-NOTICES.txt), the tooltip and tools/build_icon_font.py, which reads these rows.
// - The names are English only for now, and on purpose not TX() texts, as in src/CharTable.cpp.

namespace BoxSymbols
{
    namespace
    {
        // --- Calls ---
        constexpr Symbol kCalls[] = {
            {0xE000, "Flag", "flying-flag", "Lorc"},
            {0xE001, "Map pin", "position-marker", "Delapouite"},
            {0xE002, "Warning", "hazard-sign", "Lorc"},
            {0xE003, "Stop", "stop-sign", "Delapouite"},
            {0xE004, "Check mark", "check-mark", "Delapouite"},
            {0xE005, "Cross mark", "cross-mark", "Lorc"},
            {0xE006, "Alarm clock", "alarm-clock", "Delapouite"},
            {0xE007, "Hourglass", "hourglass", "Lorc"},
            {0xE008, "Run", "run", "Lorc"},
            {0xE009, "Gather here", "convergence-target", "Delapouite"},
            {0xE00A, "Megaphone", "megaphone", "Delapouite"},
            {0xE00B, "Crown", "crown", "Lorc"},
        };
        // --- Messages and announcements: Announcements ---
        constexpr Symbol kMessages0[] = {
            {0xE0F9, "Speech", "public-speaker", "Delapouite"},
            {0xE0FA, "Bugle", "bugle-call", "Lorc"},
            {0xE0FB, "Hunting horn", "hunting-horn", "Lorc"},
            {0xE0FC, "Herald", "trumpet-flag", "Delapouite"},
            {0xE0FD, "Gong", "gong", "Delapouite"},
            {0xE0B9, "Bell", "ringing-bell", "Lorc"},
            {0xE0FE, "Whistle", "whistle", "Delapouite"},
            {0xE0FF, "Alarm bell", "ringing-alarm", "Delapouite"},
            {0xE100, "Siren", "siren", "Skoll"},
            {0xE101, "Rally", "rally-the-troops", "Lorc"},
            {0xE102, "Shouting", "shouting", "Lorc"},
        };
        // --- Messages and announcements: Talking ---
        constexpr Symbol kMessages1[] = {
            {0xE0E6, "Chat bubble", "chat-bubble", "Delapouite"},
            {0xE0E7, "Conversation", "conversation", "Lorc"},
            {0xE103, "Discussion", "discussion", "Delapouite"},
            {0xE104, "Messages", "talk", "Skoll"},
            {0xE105, "Singing", "sing", "Lorc"},
            {0xE106, "Lips", "lips", "Lorc"},
            {0xE107, "Listen", "human-ear", "Delapouite"},
            {0xE108, "Not listening", "hearing-disabled", "Skoll"},
            {0xE0E9, "Silence", "mute", "Delapouite"},
            {0xE109, "Team plan", "team-idea", "Delapouite"},
        };
        // --- Messages and announcements: Letters and notes ---
        constexpr Symbol kMessages2[] = {
            {0xE10A, "Envelope", "envelope", "Lorc"},
            {0xE10B, "Mailbox", "mailbox", "Delapouite"},
            {0xE10C, "Post office", "post-office", "Delapouite"},
            {0xE10D, "Stamp", "post-stamp", "Delapouite"},
            {0xE10E, "Dove", "dove", "Lorc"},
            {0xE10F, "Tied scroll", "tied-scroll", "Lorc"},
            {0xE110, "Scroll and quill", "scroll-quill", "Delapouite"},
            {0xE111, "Pinned note", "stabbed-note", "Delapouite"},
            {0xE112, "Hanging sign", "hanging-sign", "Delapouite"},
            {0xE113, "Newspaper", "newspaper", "Delapouite"},
            {0xE114, "Notebook", "notebook", "Delapouite"},
            {0xE115, "Pencil", "pencil", "Delapouite"},
        };
        // --- Messages and announcements: Signals and signs ---
        constexpr Symbol kMessages3[] = {
            {0xE116, "Microphone", "microphone", "Delapouite"},
            {0xE117, "Studio microphone", "old-microphone", "Delapouite"},
            {0xE118, "Radio tower", "radio-tower", "Delapouite"},
            {0xE119, "Signal", "aerial-signal", "Lorc"},
            {0xE11A, "Radio", "pocket-radio", "Delapouite"},
            {0xE11B, "Walkie-talkies", "walkie-talkie", "Delapouite"},
            {0xE11C, "Headphones", "headphones", "Delapouite"},
            {0xE0F6, "Sound on", "sound-on", "Delapouite"},
            {0xE0F7, "Sound off", "sound-off", "Delapouite"},
            {0xE11D, "Phone", "phone", "Delapouite"},
            {0xE11E, "Info", "info", "Delapouite"},
            {0xE11F, "Question", "help", "Sbed"},
            {0xE120, "Vote", "vote", "Delapouite"},
        };
        // --- World vs World ---
        constexpr Symbol kWvw[] = {
            {0xE00C, "Castle", "castle", "Delapouite"},
            {0xE00D, "Watchtower", "watchtower", "Delapouite"},
            {0xE00E, "Gate", "gate", "Delapouite"},
            {0xE00F, "Broken wall", "broken-wall", "Delapouite"},
            {0xE010, "Catapult", "catapult", "HeavenlyDog"},
            {0xE011, "Trebuchet", "trebuchet", "Delapouite"},
            {0xE012, "Ballista", "ballista", "Skoll"},
            {0xE013, "Ram", "siege-ram", "Skoll"},
            {0xE014, "Cannon", "cannon", "Lorc"},
            {0xE015, "Mortar", "mortar", "Delapouite"},
            {0xE016, "Supply", "wooden-crate", "Delapouite"},
            {0xE017, "Camp", "camping-tent", "Delapouite"},
            {0xE018, "Dolyak", "bison", "Delapouite"},
            {0xE019, "Banner", "vertical-banner", "Delapouite"},
            {0xE01A, "Scout", "spyglass", "Lorc"},
        };
        // --- Player vs Player ---
        constexpr Symbol kPvp[] = {
            {0xE01B, "Crossed swords", "crossed-swords", "Lorc"},
            {0xE01C, "Duel", "sword-clash", "Lorc"},
            {0xE01D, "Trophy", "trophy", "Lorc"},
            {0xE01E, "Medal", "medal", "Lorc"},
            {0xE01F, "Podium", "podium", "Delapouite"},
            {0xE020, "Laurels", "laurels", "Lorc"},
            {0xE021, "Stopwatch", "stopwatch", "Lorc"},
            {0xE022, "Target dummy", "target-dummy", "Lorc"},
            {0xE023, "Capture flag", "flag-objective", "Delapouite"},
            {0xE024, "Bullseye", "bullseye", "Skoll"},
        };
        // --- Player vs Environment ---
        constexpr Symbol kPve[] = {
            {0xE025, "Dragon", "dragon-head", "Lorc"},
            {0xE026, "Treasure chest", "open-treasure-chest", "Skoll"},
            {0xE027, "Compass", "compass", "Lorc"},
            {0xE028, "Treasure map", "treasure-map", "Lorc"},
            {0xE029, "Key", "key", "Lorc"},
            {0xE02A, "Mining", "mining", "Lorc"},
            {0xE02B, "Wood axe", "wood-axe", "Lorc"},
            {0xE02C, "Herbs", "herbs-bundle", "Delapouite"},
            {0xE02D, "Fishing", "fishing-pole", "Delapouite"},
            {0xE02E, "Glider", "hang-glider", "Delapouite"},
            {0xE02F, "Griffon", "griffin-symbol", "Delapouite"},
            {0xE030, "Raptor", "velociraptor", "Delapouite"},
            {0xE031, "Rabbit", "rabbit", "Delapouite"},
            {0xE032, "Manta ray", "manta-ray", "Delapouite"},
            {0xE033, "Beetle", "beetle-shell", "Lorc"},
            {0xE034, "Meteor", "meteor-impact", "Lorc"},
            {0xE035, "Gems", "gems", "Lorc"},
            {0xE036, "Coins", "two-coins", "Delapouite"},
        };
        // --- Raids ---
        constexpr Symbol kRaids[] = {
            {0xE037, "Crowned skull", "crowned-skull", "Lorc"},
            {0xE038, "Healing", "healing", "Delapouite"},
            {0xE039, "Shield", "shield", "Sbed"},
            {0xE03A, "Broken shield", "broken-shield", "Lorc"},
            {0xE03B, "Reflect", "shield-reflect", "Lorc"},
            {0xE03C, "Linked heart", "chained-heart", "Lorc"},
            {0xE03D, "Mushroom", "mushroom", "Lorc"},
            {0xE03E, "Poison", "poison-cloud", "Sbed"},
            {0xE03F, "Burning skull", "burning-skull", "Skoll"},
            {0xE040, "Bomb", "time-bomb", "Lorc"},
            {0xE041, "Portal", "magic-portal", "Lorc"},
            {0xE042, "Angel wings", "angel-wings", "Lorc"},
            {0xE043, "Backup", "backup", "Lorc"},
        };
        // --- Fractals ---
        constexpr Symbol kFractals[] = {
            {0xE044, "Vortex", "vortex", "Lorc"},
            {0xE045, "Rune stone", "rune-stone", "Lorc"},
            {0xE046, "Crystals", "crystal-cluster", "Lorc"},
            {0xE047, "Potion", "round-potion", "Caro Asercion"},
            {0xE048, "Atom", "atom", "Skoll"},
            {0xE049, "Cog", "cog", "Lorc"},
            {0xE04A, "Puzzle piece", "jigsaw-piece", "Lorc"},
            {0xE04B, "Cube", "cubeforce", "Lorc"},
            {0xE04C, "Falling", "falling", "Sbed"},
            {0xE04D, "Star swirl", "star-swirl", "Lorc"},
        };
        // --- Roleplaying ---
        constexpr Symbol kRoleplaying[] = {
            {0xE04E, "Theatre masks", "drama-masks", "Lorc"},
            {0xE04F, "Beer", "beer-stein", "Lorc"},
            {0xE050, "Wine", "wine-glass", "Lorc"},
            {0xE051, "Quill", "quill-ink", "Lorc"},
            {0xE052, "Book", "open-book", "Lorc"},
            {0xE053, "Scroll", "scroll-unfurled", "Lorc"},
            {0xE054, "Lyre", "lyre", "Lorc"},
            {0xE055, "Music", "musical-notes", "Delapouite"},
            {0xE056, "Rose", "rose", "Lorc"},
            {0xE057, "Love letter", "love-letter", "Delapouite"},
            {0xE058, "Handshake", "shaking-hands", "Delapouite"},
            {0xE059, "Candle", "candle-light", "Lorc"},
            {0xE05A, "Campfire", "campfire", "Lorc"},
            {0xE05B, "Dice", "perspective-dice-six", "Delapouite"},
            {0xE05C, "Wizard hat", "pointy-hat", "Lorc"},
            {0xE05D, "House", "house", "Delapouite"},
        };
        // --- Fighting and elements ---
        constexpr Symbol kFighting[] = {
            {0xE05E, "Sword", "broadsword", "Lorc"},
            {0xE05F, "Battle axe", "battle-axe", "Lorc"},
            {0xE060, "Hammer", "warhammer", "Delapouite"},
            {0xE061, "Dagger", "plain-dagger", "Lorc"},
            {0xE062, "Bow", "pocket-bow", "Lorc"},
            {0xE063, "Staff", "crescent-staff", "Delapouite"},
            {0xE064, "Pistol", "pistol-gun", "John Colburn"},
            {0xE065, "Wrench", "spanner", "Lorc"},
            {0xE066, "Paw print", "paw-print", "Lorc"},
            {0xE067, "Fire", "fire", "Sbed"},
            {0xE068, "Lightning", "power-lightning", "Lorc"},
            {0xE069, "Snowflake", "snowflake-1", "Lorc"},
            {0xE06A, "Water", "water-drop", "Sbed"},
            {0xE06B, "Leaves", "three-leaves", "Lorc"},
            {0xE06C, "Ghost", "ghost", "Lorc"},
            {0xE06D, "Butterfly", "fairy", "Lorc"},
            {0xE06E, "Assassin", "hooded-assassin", "DarkZaitzev"},
        };
        // --- Other: Animals ---
        constexpr Symbol kOther0[] = {
            {0xE06F, "Wolf", "wolf-head", "Lorc"},
            {0xE070, "Bear", "bear-head", "Delapouite"},
            {0xE071, "Lion", "lion", "Lorc"},
            {0xE072, "Eagle", "eagle-head", "Delapouite"},
            {0xE073, "Owl", "owl", "Lorc"},
            {0xE074, "Raven", "raven", "Lorc"},
            {0xE075, "Bat", "bat", "Delapouite"},
            {0xE076, "Spider", "spider-face", "Carl Olsen"},
            {0xE077, "Snake", "snake", "Lorc"},
            {0xE078, "Scorpion", "scorpion", "Lorc"},
            {0xE079, "Frog", "frog", "Lorc"},
            {0xE07A, "Fox", "fox-head", "Lorc"},
            {0xE07B, "Cat", "cat", "Lorc"},
            {0xE07C, "Dog", "sitting-dog", "Delapouite"},
            {0xE07D, "Pig", "pig", "Skoll"},
            {0xE07E, "Deer", "deer", "Caro Asercion"},
            {0xE07F, "Shark fin", "shark-fin", "Delapouite"},
            {0xE080, "Octopus", "octopus", "Lorc"},
            {0xE081, "Crab", "crab", "Lorc"},
            {0xE082, "Turtle", "turtle", "Lorc"},
            {0xE083, "Bee", "bee", "Lorc"},
            {0xE084, "Duck", "duck", "Delapouite"},
            {0xE085, "Unicorn", "unicorn", "Delapouite"},
            {0xE086, "Wyvern", "wyvern", "Lorc"},
        };
        // --- Other: Creatures ---
        constexpr Symbol kOther1[] = {
            {0xE087, "Skeleton", "skeleton", "Skoll"},
            {0xE088, "Zombie", "raise-zombie", "Skoll"},
            {0xE089, "Vampire", "vampire-dracula", "Delapouite"},
            {0xE08A, "Werewolf", "werewolf", "Lorc"},
            {0xE08B, "Minotaur", "minotaur", "Lorc"},
            {0xE08C, "Centaur", "centaur", "Delapouite"},
            {0xE08D, "Ogre", "ogre", "Delapouite"},
            {0xE08E, "Goblin", "goblin-head", "Delapouite"},
            {0xE08F, "Fairy", "fairy", "Delapouite"},
            {0xE090, "Mermaid", "mermaid", "Delapouite"},
            {0xE091, "Golem", "rock-golem", "Delapouite"},
            {0xE092, "Tentacle", "kraken-tentacle", "Delapouite"},
            {0xE093, "Slime", "slime", "Delapouite"},
            {0xE094, "Pumpkin lantern", "pumpkin-lantern", "Lorc"},
        };
        // --- Other: Nature ---
        constexpr Symbol kOther2[] = {
            {0xE095, "Pine tree", "pine-tree", "Lorc"},
            {0xE096, "Palm tree", "palm-tree", "Delapouite"},
            {0xE097, "Forest", "forest", "Delapouite"},
            {0xE098, "Cactus", "cactus", "Delapouite"},
            {0xE099, "Clover", "clover", "Lorc"},
            {0xE09A, "Maple leaf", "maple-leaf", "Lorc"},
            {0xE09B, "Sunflower", "sunflower", "Delapouite"},
            {0xE09C, "Lotus", "lotus", "Lorc"},
            {0xE09D, "Acorn", "acorn", "Lorc"},
            {0xE09E, "Wheat", "wheat", "Lorc"},
            {0xE09F, "Sun", "sun", "Lorc"},
            {0xE0A0, "Moon", "moon", "Lorc"},
            {0xE0A1, "Stars", "star-formation", "Delapouite"},
            {0xE0A2, "Rain", "raining", "Lorc"},
            {0xE0A3, "Volcano", "smoking-volcano", "Delapouite"},
            {0xE0A4, "Mountain", "mountaintop", "Lorc"},
            {0xE0A5, "Island", "island", "Delapouite"},
            {0xE0A6, "Wave", "big-wave", "Lorc"},
            {0xE0A7, "Whirlwind", "whirlwind", "Lorc"},
            {0xE0A8, "Night sky", "night-sky", "Lorc"},
        };
        // --- Other: Food and drink ---
        constexpr Symbol kOther3[] = {
            {0xE0A9, "Bread", "bread", "Delapouite"},
            {0xE0AA, "Meat", "meat", "Lorc"},
            {0xE0AB, "Hot meal", "hot-meal", "Delapouite"},
            {0xE0AC, "Cheese", "cheese-wedge", "Lorc"},
            {0xE0AD, "Carrot", "carrot", "Delapouite"},
            {0xE0AE, "Strawberry", "strawberry", "Delapouite"},
            {0xE0AF, "Cherry", "cherry", "Delapouite"},
            {0xE0B0, "Pie", "pie-slice", "Lorc"},
            {0xE0B1, "Cookie", "cookie", "Delapouite"},
            {0xE0B2, "Cupcake", "cupcake", "Delapouite"},
            {0xE0B3, "Pizza", "pizza-slice", "Delapouite"},
            {0xE0B4, "Teapot", "teapot", "Lorc"},
            {0xE0B5, "Coffee", "coffee-cup", "Delapouite"},
            {0xE0B6, "Cauldron", "cauldron", "Lorc"},
        };
        // --- Other: Things ---
        constexpr Symbol kOther4[] = {
            {0xE0B7, "Torch", "torch", "Delapouite"},
            {0xE0B8, "Lantern", "lantern", "Lorc"},
            {0xE0BA, "Magnifying glass", "magnifying-glass", "Lorc"},
            {0xE0BB, "Binoculars", "binoculars", "Delapouite"},
            {0xE0BC, "Umbrella", "umbrella", "Lorc"},
            {0xE0BD, "Hammer and nails", "hammer-nails", "Lorc"},
            {0xE0BE, "Toolbox", "toolbox", "Delapouite"},
            {0xE0BF, "Scissors", "scissors", "Lorc"},
            {0xE0C0, "Palette", "palette", "Delapouite"},
            {0xE0C1, "Camera", "photo-camera", "Delapouite"},
            {0xE0C2, "Calendar", "calendar", "Delapouite"},
            {0xE0C3, "Anvil", "anvil", "Lorc"},
            {0xE0C4, "Anchor", "anchor", "Lorc"},
            {0xE0C5, "Galleon", "galleon", "Lorc"},
            {0xE0C6, "Ship's wheel", "ship-wheel", "Delapouite"},
            {0xE0C7, "Lighthouse", "lighthouse", "Delapouite"},
            {0xE0C8, "Windmill", "windmill", "Delapouite"},
            {0xE0C9, "Bridge", "stone-bridge", "Delapouite"},
            {0xE0CA, "Door", "wooden-door", "Lorc"},
            {0xE0CB, "Padlock", "padlock", "Lorc"},
            {0xE0CC, "Signpost", "wooden-sign", "Lorc"},
            {0xE0CD, "Backpack", "knapsack", "Lorc"},
            {0xE0CE, "Present", "present", "Delapouite"},
            {0xE0CF, "Balloons", "balloons", "Lorc"},
            {0xE0D0, "Party popper", "party-popper", "Delapouite"},
            {0xE0D1, "Crystal ball", "crystal-ball", "Lorc"},
            {0xE0D2, "Spell book", "spell-book", "Delapouite"},
            {0xE0D3, "Playing card", "card-ace-spades", "Aussiesim"},
            {0xE0D4, "Guitar", "guitar", "Lorc"},
            {0xE0D5, "Drum", "drum", "Delapouite"},
            {0xE0D6, "Magnet", "magnet", "Lorc"},
            {0xE0D7, "Light bulb", "light-bulb", "Lorc"},
        };
        // --- Other: Armour ---
        constexpr Symbol kOther5[] = {
            {0xE0D8, "Breastplate", "breastplate", "Lorc"},
            {0xE0D9, "Helmet", "barbute", "Lorc"},
            {0xE0DA, "Gauntlet", "gauntlet", "Delapouite"},
            {0xE0DB, "Boots", "boots", "Lorc"},
            {0xE0DC, "Cape", "cape", "Delapouite"},
            {0xE0DD, "Necklace", "gem-necklace", "Lorc"},
            {0xE0DE, "Ring", "diamond-ring", "Delapouite"},
            {0xE0DF, "Queen's crown", "queen-crown", "Lorc"},
        };
        // --- Other: People and signs ---
        constexpr Symbol kOther6[] = {
            {0xE0E0, "Thumbs up", "thumb-up", "Delapouite"},
            {0xE0E1, "Thumbs down", "thumb-down", "Delapouite"},
            {0xE0E2, "Hand", "hand", "Sbed"},
            {0xE0E3, "Pointing", "pointing", "Lorc"},
            {0xE0E4, "High five", "high-five", "Lorc"},
            {0xE0E5, "Strong", "strong", "Lorc"},
            {0xE0E8, "Thinking", "think", "Delapouite"},
            {0xE0EA, "Surprised", "surprised", "Lorc"},
            {0xE0EB, "Shrug", "shrug", "Delapouite"},
            {0xE0EC, "Sleepy", "sleepy", "Lorc"},
            {0xE0ED, "Heart", "hearts", "Skoll"},
            {0xE0EE, "Broken heart", "broken-heart", "Lorc"},
            {0xE0EF, "Eye", "eyeball", "Lorc"},
            {0xE0F0, "Person", "person", "Delapouite"},
            {0xE0F1, "Group", "three-friends", "Delapouite"},
            {0xE0F2, "Crowd", "minions", "Lorc"},
            {0xE0F3, "Walk", "walk", "Delapouite"},
            {0xE0F4, "Upgrade", "upgrade", "Delapouite"},
            {0xE0F5, "Target", "targeting", "Lorc"},
            {0xE0F8, "Exit", "exit-door", "Delapouite"},
        };

        constexpr Part kCallsParts[] = {{nullptr, kCalls, std::size(kCalls)}};
        constexpr Part kMessagesParts[] = {
            {TX("Announcements"), kMessages0, std::size(kMessages0)},
            {TX("Talking"), kMessages1, std::size(kMessages1)},
            {TX("Letters and notes"), kMessages2, std::size(kMessages2)},
            {TX("Signals and signs"), kMessages3, std::size(kMessages3)},
        };
        constexpr Part kWvwParts[] = {{nullptr, kWvw, std::size(kWvw)}};
        constexpr Part kPvpParts[] = {{nullptr, kPvp, std::size(kPvp)}};
        constexpr Part kPveParts[] = {{nullptr, kPve, std::size(kPve)}};
        constexpr Part kRaidsParts[] = {{nullptr, kRaids, std::size(kRaids)}};
        constexpr Part kFractalsParts[] = {{nullptr, kFractals, std::size(kFractals)}};
        constexpr Part kRoleplayingParts[] = {{nullptr, kRoleplaying, std::size(kRoleplaying)}};
        constexpr Part kFightingParts[] = {{nullptr, kFighting, std::size(kFighting)}};
        constexpr Part kOtherParts[] = {
            {TX("Animals"), kOther0, std::size(kOther0)},
            {TX("Creatures"), kOther1, std::size(kOther1)},
            {TX("Nature"), kOther2, std::size(kOther2)},
            {TX("Food and drink"), kOther3, std::size(kOther3)},
            {TX("Things"), kOther4, std::size(kOther4)},
            {TX("Armour"), kOther5, std::size(kOther5)},
            {TX("People and signs"), kOther6, std::size(kOther6)},
        };

        // --- Shapes, arrows and numbers ---
        // Drawn with the character picker's font, and named as there.
        constexpr uint32_t kShapes[] = {
            0x25A0, 0x25A1, 0x25B2, 0x25B3, 0x25BC, 0x25BD, 0x25C0, 0x25B6, 0x25C6, 0x25C7, 0x25CF, 0x25CB, // ■ □ ▲ △ ▼ ▽ ◀ ▶ ◆ ◇ ● ○
            0x2190, 0x2191, 0x2192, 0x2193, 0x2196, 0x2197, 0x2198, 0x2199, 0x21BA, 0x21BB, // ← ↑ → ↓ ↖ ↗ ↘ ↙ ↺ ↻
            0x2605, 0x2606, 0x2665, 0x2661, 0x2660, 0x2663, 0x2666, // ★ ☆ ♥ ♡ ♠ ♣ ♦
            0x2460, 0x2461, 0x2462, 0x2463, 0x2464, 0x2465, 0x2466, 0x2467, 0x2468, 0x2469, // ① ② ③ ④ ⑤ ⑥ ⑦ ⑧ ⑨ ⑩
            0x246A, 0x246B, 0x246C, 0x246D, 0x246E, 0x246F, 0x2470, 0x2471, 0x2472, 0x2473, // ⑪ ⑫ ⑬ ⑭ ⑮ ⑯ ⑰ ⑱ ⑲ ⑳
        };

        struct Table
        {
            std::vector<Symbol> Shapes;
            Part                ShapesPart[1] = {};
            Group               Groups[11] = {};

            Table()
            {
                for (uint32_t cp : kShapes)
                {
                    const CharPicker::Char* c = CharPicker::Find(cp);
                    Shapes.push_back({cp, c ? c->Name : "", nullptr, nullptr});
                }
                ShapesPart[0] = {nullptr, Shapes.data(), Shapes.size()};
                size_t at = 0;
                Groups[at++] = {"calls", TX("Calls"), kCallsParts, std::size(kCallsParts), false};
                Groups[at++] = {"messages", TX("Messages and announcements"), kMessagesParts, std::size(kMessagesParts), false};
                Groups[at++] = {"wvw", TX("World vs World"), kWvwParts, std::size(kWvwParts), false};
                Groups[at++] = {"pvp", TX("Player vs Player"), kPvpParts, std::size(kPvpParts), false};
                Groups[at++] = {"pve", TX("Player vs Environment"), kPveParts, std::size(kPveParts), false};
                Groups[at++] = {"raids", TX("Raids"), kRaidsParts, std::size(kRaidsParts), false};
                Groups[at++] = {"fractals", TX("Fractals"), kFractalsParts, std::size(kFractalsParts), false};
                Groups[at++] = {"roleplaying", TX("Roleplaying"), kRoleplayingParts, std::size(kRoleplayingParts), false};
                Groups[at++] = {"fighting", TX("Fighting and elements"), kFightingParts, std::size(kFightingParts), false};
                Groups[at++] = {"other", TX("Other"), kOtherParts, std::size(kOtherParts), true};
                Groups[at++] = {"shapes", TX("Shapes, arrows and numbers"), ShapesPart, std::size(ShapesPart), true};
            }
        };

        const Table& TheTable()
        {
            static const Table table; // once; safe from any thread
            return table;
        }
    }

    const Group* Groups() { return TheTable().Groups; }
    size_t       GroupCount() { return std::size(TheTable().Groups); }
}
