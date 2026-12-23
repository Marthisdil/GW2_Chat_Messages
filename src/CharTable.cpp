// SPDX-License-Identifier: LGPL-3.0-only
#include "CharPicker.h"

#include <iterator>

#include "Localization.h"

// The special character picker's table (docs/design.md, "Special character picker"): hand-picked
// from docs/reference/gw2-chat-characters.md, "Tested in game: Windows-1252" and "Pasted, every
// character", so every character here was seen in the game's chat. The political and religious
// symbols are left out on purpose (owner, 2026-12-23; the wiki page says which and why).
//
// - A new character must have shown in chat in game first; tests/CharPickerTests.cpp checks that
//   it can be sent. Then run tools/build_symbol_font.py: the font only holds what's here.
// - The names are English only for now, and on purpose not TX() texts: the language files needn't
//   have them (docs/todo.md, "Brainstorm: translate the special character picker's names"). The
//   tab and group headings are TX() texts.
// - In Unicode order inside a group. No character twice.

namespace CharPicker
{
    namespace
    {
        // --- Punctuation ---
        constexpr Char kPunctuation0[] = {
            {0x2013, "En dash"}, // –
            {0x2014, "Em dash"}, // —
            {0x2022, "Bullet"}, // •
            {0x2023, "Triangular bullet"}, // ‣
            {0x2025, "Two dot leader"}, // ‥
            {0x2026, "Horizontal ellipsis"}, // …
            {0x2027, "Hyphenation point"}, // ‧
        };
        constexpr Char kPunctuation1[] = {
            {0x00AB, "Left-pointing double angle quotation mark"}, // «
            {0x00BB, "Right-pointing double angle quotation mark"}, // »
            {0x2018, "Left single quotation mark"}, // ‘
            {0x2019, "Right single quotation mark"}, // ’
            {0x201A, "Single low-9 quotation mark"}, // ‚
            {0x201C, "Left double quotation mark"}, // “
            {0x201D, "Right double quotation mark"}, // ”
            {0x201E, "Double low-9 quotation mark"}, // „
            {0x2032, "Prime"}, // ′
            {0x2033, "Double prime"}, // ″
            {0x2034, "Triple prime"}, // ‴
            {0x2039, "Single left-pointing angle quotation mark"}, // ‹
            {0x203A, "Single right-pointing angle quotation mark"}, // ›
        };
        constexpr Char kPunctuation2[] = {
            {0x00A1, "Inverted exclamation mark"}, // ¡
            {0x00A6, "Broken bar"}, // ¦
            {0x00A7, "Section sign"}, // §
            {0x00A8, "Diaeresis"}, // ¨
            {0x00AF, "Macron"}, // ¯
            {0x00B4, "Acute accent"}, // ´
            {0x00B6, "Pilcrow sign"}, // ¶
            {0x00BF, "Inverted question mark"}, // ¿
            {0x2020, "Dagger"}, // †
            {0x2021, "Double dagger"}, // ‡
            {0x203B, "Reference mark"}, // ※
            {0x203C, "Double exclamation mark"}, // ‼
            {0x203D, "Interrobang"}, // ‽
            {0x2047, "Double question mark"}, // ⁇
            {0x2048, "Question exclamation mark"}, // ⁈
            {0x2049, "Exclamation question mark"}, // ⁉
        };

        // --- Money and signs ---
        constexpr Char kMoney0[] = {
            {0x00A2, "Cent sign"}, // ¢
            {0x00A3, "Pound sign"}, // £
            {0x00A5, "Yen sign"}, // ¥
            {0x20AC, "Euro sign"}, // €
        };
        constexpr Char kMoney1[] = {
            {0x00A9, "Copyright sign"}, // ©
            {0x00AA, "Feminine ordinal indicator"}, // ª
            {0x00AE, "Registered sign"}, // ®
            {0x00B0, "Degree sign"}, // °
            {0x00BA, "Masculine ordinal indicator"}, // º
            {0x2103, "Degree Celsius"}, // ℃
            {0x2105, "Care of"}, // ℅
            {0x2109, "Degree Fahrenheit"}, // ℉
            {0x2116, "Numero sign"}, // №
            {0x2117, "Sound recording copyright"}, // ℗
            {0x211E, "Prescription take"}, // ℞
            {0x2120, "Service mark"}, // ℠
            {0x2122, "Trade mark sign"}, // ™
            {0x212E, "Estimated symbol"}, // ℮
            {0x2139, "Information source"}, // ℹ
        };

        // --- Maths ---
        constexpr Char kMaths0[] = {
            {0x00AC, "Not sign"}, // ¬
            {0x00B1, "Plus-minus sign"}, // ±
            {0x00B5, "Micro sign"}, // µ
            {0x00BC, "Vulgar fraction one quarter"}, // ¼
            {0x00BD, "Vulgar fraction one half"}, // ½
            {0x00BE, "Vulgar fraction three quarters"}, // ¾
            {0x00D7, "Multiplication sign"}, // ×
            {0x00F7, "Division sign"}, // ÷
            {0x2030, "Per mille sign"}, // ‰
            {0x2031, "Per ten thousand sign"}, // ‱
            {0x2044, "Fraction slash"}, // ⁄
            {0x2212, "Minus sign"}, // −
            {0x2213, "Minus-or-plus sign"}, // ∓
        };
        constexpr Char kMaths1[] = {
            {0x221D, "Proportional to"}, // ∝
            {0x223C, "Tilde operator"}, // ∼
            {0x2243, "Asymptotically equal to"}, // ≃
            {0x2245, "Approximately equal to"}, // ≅
            {0x2248, "Almost equal to"}, // ≈
            {0x2254, "Colon equals"}, // ≔
            {0x225F, "Questioned equal to"}, // ≟
            {0x2260, "Not equal to"}, // ≠
            {0x2261, "Identical to"}, // ≡
            {0x2262, "Not identical to"}, // ≢
            {0x2264, "Less-than or equal to"}, // ≤
            {0x2265, "Greater-than or equal to"}, // ≥
            {0x226A, "Much less-than"}, // ≪
            {0x226B, "Much greater-than"}, // ≫
            {0x2276, "Less-than or greater-than"}, // ≶
            {0x2277, "Greater-than or less-than"}, // ≷
            {0x227A, "Precedes"}, // ≺
            {0x227B, "Succeeds"}, // ≻
        };
        constexpr Char kMaths2[] = {
            {0x2200, "For all"}, // ∀
            {0x2203, "There exists"}, // ∃
            {0x2205, "Empty set"}, // ∅
            {0x2208, "Element of"}, // ∈
            {0x2209, "Not an element of"}, // ∉
            {0x220B, "Contains as member"}, // ∋
            {0x2216, "Set minus"}, // ∖
            {0x2227, "Logical and"}, // ∧
            {0x2228, "Logical or"}, // ∨
            {0x2229, "Intersection"}, // ∩
            {0x222A, "Union"}, // ∪
            {0x2234, "Therefore"}, // ∴
            {0x2235, "Because"}, // ∵
            {0x2282, "Subset of"}, // ⊂
            {0x2283, "Superset of"}, // ⊃
            {0x2286, "Subset of or equal to"}, // ⊆
            {0x2287, "Superset of or equal to"}, // ⊇
            {0x22A2, "Right tack"}, // ⊢
            {0x22A4, "Down tack"}, // ⊤
            {0x22A5, "Up tack"}, // ⊥
        };
        constexpr Char kMaths3[] = {
            {0x2202, "Partial differential"}, // ∂
            {0x2206, "Increment"}, // ∆
            {0x2207, "Nabla"}, // ∇
            {0x220F, "N-ary product"}, // ∏
            {0x2211, "N-ary summation"}, // ∑
            {0x2218, "Ring operator"}, // ∘
            {0x2219, "Bullet operator"}, // ∙
            {0x221A, "Square root"}, // √
            {0x221E, "Infinity"}, // ∞
            {0x221F, "Right angle"}, // ∟
            {0x2220, "Angle"}, // ∠
            {0x2225, "Parallel to"}, // ∥
            {0x2226, "Not parallel to"}, // ∦
            {0x222B, "Integral"}, // ∫
            {0x2295, "Circled plus"}, // ⊕
            {0x2296, "Circled minus"}, // ⊖
            {0x2297, "Circled times"}, // ⊗
            {0x2298, "Circled division slash"}, // ⊘
            {0x2299, "Circled dot operator"}, // ⊙
            {0x229E, "Squared plus"}, // ⊞
            {0x229F, "Squared minus"}, // ⊟
            {0x22A0, "Squared times"}, // ⊠
            {0x22A1, "Squared dot operator"}, // ⊡
            {0x22C5, "Dot operator"}, // ⋅
            {0x22C6, "Star operator"}, // ⋆
            {0x22EE, "Vertical ellipsis"}, // ⋮
            {0x22EF, "Midline horizontal ellipsis"}, // ⋯
            {0x22F0, "Up right diagonal ellipsis"}, // ⋰
            {0x22F1, "Down right diagonal ellipsis"}, // ⋱
            {0x2308, "Left ceiling"}, // ⌈
            {0x2309, "Right ceiling"}, // ⌉
            {0x230A, "Left floor"}, // ⌊
            {0x230B, "Right floor"}, // ⌋
        };

        // --- Arrows ---
        constexpr Char kArrows0[] = {
            {0x2190, "Leftwards arrow"}, // ←
            {0x2191, "Upwards arrow"}, // ↑
            {0x2192, "Rightwards arrow"}, // →
            {0x2193, "Downwards arrow"}, // ↓
            {0x2194, "Left right arrow"}, // ↔
            {0x2195, "Up down arrow"}, // ↕
            {0x2196, "North west arrow"}, // ↖
            {0x2197, "North east arrow"}, // ↗
            {0x2198, "South east arrow"}, // ↘
            {0x2199, "South west arrow"}, // ↙
        };
        constexpr Char kArrows1[] = {
            {0x21D0, "Leftwards double arrow"}, // ⇐
            {0x21D1, "Upwards double arrow"}, // ⇑
            {0x21D2, "Rightwards double arrow"}, // ⇒
            {0x21D3, "Downwards double arrow"}, // ⇓
            {0x21D4, "Left right double arrow"}, // ⇔
            {0x21D5, "Up down double arrow"}, // ⇕
            {0x21D6, "North west double arrow"}, // ⇖
            {0x21D7, "North east double arrow"}, // ⇗
            {0x21D8, "South east double arrow"}, // ⇘
            {0x21D9, "South west double arrow"}, // ⇙
            {0x21DA, "Leftwards triple arrow"}, // ⇚
            {0x21DB, "Rightwards triple arrow"}, // ⇛
        };
        constexpr Char kArrows2[] = {
            {0x21E6, "Leftwards white arrow"}, // ⇦
            {0x21E7, "Upwards white arrow"}, // ⇧
            {0x21E8, "Rightwards white arrow"}, // ⇨
            {0x21E9, "Downwards white arrow"}, // ⇩
            {0x21EA, "Upwards white arrow from bar"}, // ⇪
            {0x21F3, "Up down white arrow"}, // ⇳
        };
        constexpr Char kArrows3[] = {
            {0x21AB, "Leftwards arrow with loop"}, // ↫
            {0x21AC, "Rightwards arrow with loop"}, // ↬
            {0x21AF, "Downwards zigzag arrow"}, // ↯
            {0x21B0, "Upwards arrow with tip leftwards"}, // ↰
            {0x21B1, "Upwards arrow with tip rightwards"}, // ↱
            {0x21B2, "Downwards arrow with tip leftwards"}, // ↲
            {0x21B3, "Downwards arrow with tip rightwards"}, // ↳
            {0x21B4, "Rightwards arrow with corner downwards"}, // ↴
            {0x21B5, "Downwards arrow with corner leftwards"}, // ↵
            {0x21B6, "Anticlockwise top semicircle arrow"}, // ↶
            {0x21B7, "Clockwise top semicircle arrow"}, // ↷
            {0x21BA, "Anticlockwise open circle arrow"}, // ↺
            {0x21BB, "Clockwise open circle arrow"}, // ↻
        };
        constexpr Char kArrows4[] = {
            {0x219C, "Leftwards wave arrow"}, // ↜
            {0x219D, "Rightwards wave arrow"}, // ↝
            {0x219E, "Leftwards two headed arrow"}, // ↞
            {0x219F, "Upwards two headed arrow"}, // ↟
            {0x21A0, "Rightwards two headed arrow"}, // ↠
            {0x21A1, "Downwards two headed arrow"}, // ↡
            {0x21A2, "Leftwards arrow with tail"}, // ↢
            {0x21A3, "Rightwards arrow with tail"}, // ↣
            {0x21A4, "Leftwards arrow from bar"}, // ↤
            {0x21A5, "Upwards arrow from bar"}, // ↥
            {0x21A6, "Rightwards arrow from bar"}, // ↦
            {0x21A7, "Downwards arrow from bar"}, // ↧
            {0x21AD, "Left right wave arrow"}, // ↭
            {0x21AE, "Left right arrow with stroke"}, // ↮
            {0x21BC, "Leftwards harpoon with barb upwards"}, // ↼
            {0x21BD, "Leftwards harpoon with barb downwards"}, // ↽
            {0x21C0, "Rightwards harpoon with barb upwards"}, // ⇀
            {0x21C1, "Rightwards harpoon with barb downwards"}, // ⇁
            {0x21C4, "Rightwards arrow over leftwards arrow"}, // ⇄
            {0x21C5, "Upwards arrow leftwards of downwards arrow"}, // ⇅
            {0x21C6, "Leftwards arrow over rightwards arrow"}, // ⇆
            {0x21C7, "Leftwards paired arrows"}, // ⇇
            {0x21C8, "Upwards paired arrows"}, // ⇈
            {0x21C9, "Rightwards paired arrows"}, // ⇉
            {0x21CA, "Downwards paired arrows"}, // ⇊
            {0x21CB, "Leftwards harpoon over rightwards harpoon"}, // ⇋
            {0x21CC, "Rightwards harpoon over leftwards harpoon"}, // ⇌
            {0x21DC, "Leftwards squiggle arrow"}, // ⇜
            {0x21DD, "Rightwards squiggle arrow"}, // ⇝
            {0x21E0, "Leftwards dashed arrow"}, // ⇠
            {0x21E1, "Upwards dashed arrow"}, // ⇡
            {0x21E2, "Rightwards dashed arrow"}, // ⇢
            {0x21E3, "Downwards dashed arrow"}, // ⇣
            {0x21E4, "Leftwards arrow to bar"}, // ⇤
            {0x21E5, "Rightwards arrow to bar"}, // ⇥
            {0x21F1, "North west arrow to corner"}, // ⇱
            {0x21F2, "South east arrow to corner"}, // ⇲
            {0x21F5, "Downwards arrow leftwards of upwards arrow"}, // ⇵
            {0x21F6, "Three rightwards arrows"}, // ⇶
            {0x21FD, "Leftwards open-headed arrow"}, // ⇽
            {0x21FE, "Rightwards open-headed arrow"}, // ⇾
            {0x21FF, "Left right open-headed arrow"}, // ⇿
        };

        // --- Shapes ---
        constexpr Char kShapes0[] = {
            {0x25A0, "Black square"}, // ■
            {0x25A1, "White square"}, // □
            {0x25A2, "White square with rounded corners"}, // ▢
            {0x25A3, "White square containing black small square"}, // ▣
            {0x25A4, "Square with horizontal fill"}, // ▤
            {0x25A5, "Square with vertical fill"}, // ▥
            {0x25A6, "Square with orthogonal crosshatch fill"}, // ▦
            {0x25A7, "Square with upper left to lower right fill"}, // ▧
            {0x25A8, "Square with upper right to lower left fill"}, // ▨
            {0x25A9, "Square with diagonal crosshatch fill"}, // ▩
            {0x25AA, "Black small square"}, // ▪
            {0x25AB, "White small square"}, // ▫
            {0x25AC, "Black rectangle"}, // ▬
            {0x25AD, "White rectangle"}, // ▭
            {0x25AE, "Black vertical rectangle"}, // ▮
            {0x25AF, "White vertical rectangle"}, // ▯
            {0x25B0, "Black parallelogram"}, // ▰
            {0x25B1, "White parallelogram"}, // ▱
            {0x25E7, "Square with left half black"}, // ◧
            {0x25E8, "Square with right half black"}, // ◨
            {0x25E9, "Square with upper left diagonal half black"}, // ◩
            {0x25EA, "Square with lower right diagonal half black"}, // ◪
            {0x25EB, "White square with vertical bisecting line"}, // ◫
            {0x25F0, "White square with upper left quadrant"}, // ◰
            {0x25F1, "White square with lower left quadrant"}, // ◱
            {0x25F2, "White square with lower right quadrant"}, // ◲
            {0x25F3, "White square with upper right quadrant"}, // ◳
            {0x25FB, "White medium square"}, // ◻
            {0x25FC, "Black medium square"}, // ◼
            {0x25FD, "White medium small square"}, // ◽
            {0x25FE, "Black medium small square"}, // ◾
        };
        constexpr Char kShapes1[] = {
            {0x25B2, "Black up-pointing triangle"}, // ▲
            {0x25B3, "White up-pointing triangle"}, // △
            {0x25B4, "Black up-pointing small triangle"}, // ▴
            {0x25B5, "White up-pointing small triangle"}, // ▵
            {0x25B6, "Black right-pointing triangle"}, // ▶
            {0x25B7, "White right-pointing triangle"}, // ▷
            {0x25B8, "Black right-pointing small triangle"}, // ▸
            {0x25B9, "White right-pointing small triangle"}, // ▹
            {0x25BA, "Black right-pointing pointer"}, // ►
            {0x25BB, "White right-pointing pointer"}, // ▻
            {0x25BC, "Black down-pointing triangle"}, // ▼
            {0x25BD, "White down-pointing triangle"}, // ▽
            {0x25BE, "Black down-pointing small triangle"}, // ▾
            {0x25BF, "White down-pointing small triangle"}, // ▿
            {0x25C0, "Black left-pointing triangle"}, // ◀
            {0x25C1, "White left-pointing triangle"}, // ◁
            {0x25C2, "Black left-pointing small triangle"}, // ◂
            {0x25C3, "White left-pointing small triangle"}, // ◃
            {0x25C4, "Black left-pointing pointer"}, // ◄
            {0x25C5, "White left-pointing pointer"}, // ◅
            {0x25E2, "Black lower right triangle"}, // ◢
            {0x25E3, "Black lower left triangle"}, // ◣
            {0x25E4, "Black upper left triangle"}, // ◤
            {0x25E5, "Black upper right triangle"}, // ◥
            {0x25EC, "White up-pointing triangle with dot"}, // ◬
            {0x25ED, "Up-pointing triangle with left half black"}, // ◭
            {0x25EE, "Up-pointing triangle with right half black"}, // ◮
            {0x25F8, "Upper left triangle"}, // ◸
            {0x25F9, "Upper right triangle"}, // ◹
            {0x25FA, "Lower left triangle"}, // ◺
            {0x25FF, "Lower right triangle"}, // ◿
        };
        constexpr Char kShapes2[] = {
            {0x25C6, "Black diamond"}, // ◆
            {0x25C7, "White diamond"}, // ◇
            {0x25C8, "White diamond containing black small diamond"}, // ◈
            {0x25C9, "Fisheye"}, // ◉
            {0x25CA, "Lozenge"}, // ◊
            {0x25CB, "White circle"}, // ○
            {0x25CC, "Dotted circle"}, // ◌
            {0x25CD, "Circle with vertical fill"}, // ◍
            {0x25CE, "Bullseye"}, // ◎
            {0x25CF, "Black circle"}, // ●
            {0x25D0, "Circle with left half black"}, // ◐
            {0x25D1, "Circle with right half black"}, // ◑
            {0x25D2, "Circle with lower half black"}, // ◒
            {0x25D3, "Circle with upper half black"}, // ◓
            {0x25D4, "Circle with upper right quadrant black"}, // ◔
            {0x25D5, "Circle with all but upper left quadrant black"}, // ◕
            {0x25D6, "Left half black circle"}, // ◖
            {0x25D7, "Right half black circle"}, // ◗
            {0x25D8, "Inverse bullet"}, // ◘
            {0x25D9, "Inverse white circle"}, // ◙
            {0x25DA, "Upper half inverse white circle"}, // ◚
            {0x25DB, "Lower half inverse white circle"}, // ◛
            {0x25DC, "Upper left quadrant circular arc"}, // ◜
            {0x25DD, "Upper right quadrant circular arc"}, // ◝
            {0x25DE, "Lower right quadrant circular arc"}, // ◞
            {0x25DF, "Lower left quadrant circular arc"}, // ◟
            {0x25E0, "Upper half circle"}, // ◠
            {0x25E1, "Lower half circle"}, // ◡
            {0x25E6, "White bullet"}, // ◦
        };
        constexpr Char kShapes3[] = {
            {0x2300, "Diameter sign"}, // ⌀
            {0x2301, "Electric arrow"}, // ⌁
            {0x2302, "House"}, // ⌂
            {0x2310, "Reversed not sign"}, // ⌐
            {0x2316, "Position indicator"}, // ⌖
            {0x2317, "Viewdata square"}, // ⌗
            {0x2318, "Place of interest sign"}, // ⌘
            {0x2325, "Option key"}, // ⌥
            {0x2326, "Erase to the right"}, // ⌦
            {0x2327, "X in a rectangle box"}, // ⌧
            {0x2328, "Keyboard"}, // ⌨
            {0x232B, "Erase to the left"}, // ⌫
            {0x235F, "Apl functional symbol circle star"}, // ⍟
            {0x2370, "Apl functional symbol quad question"}, // ⍰
            {0x238B, "Broken circle with northwest arrow"}, // ⎋
            {0x23CE, "Return symbol"}, // ⏎
            {0x23CF, "Eject symbol"}, // ⏏
        };
        constexpr Char kShapes4[] = {
            {0x23E9, "Black right-pointing double triangle"}, // ⏩
            {0x23EA, "Black left-pointing double triangle"}, // ⏪
            {0x23EB, "Black up-pointing double triangle"}, // ⏫
            {0x23EC, "Black down-pointing double triangle"}, // ⏬
            {0x23ED, "Black right-pointing double triangle with vertical bar"}, // ⏭
            {0x23EE, "Black left-pointing double triangle with vertical bar"}, // ⏮
            {0x23EF, "Black right-pointing triangle with double vertical bar"}, // ⏯
            {0x23F4, "Black medium left-pointing triangle"}, // ⏴
            {0x23F5, "Black medium right-pointing triangle"}, // ⏵
            {0x23F6, "Black medium up-pointing triangle"}, // ⏶
            {0x23F7, "Black medium down-pointing triangle"}, // ⏷
            {0x23F8, "Double vertical bar"}, // ⏸
            {0x23F9, "Black square for stop"}, // ⏹
            {0x23FA, "Black circle for record"}, // ⏺
        };

        // --- Symbols ---
        constexpr Char kSymbols0[] = {
            {0x2660, "Black spade suit"}, // ♠
            {0x2661, "White heart suit"}, // ♡
            {0x2662, "White diamond suit"}, // ♢
            {0x2663, "Black club suit"}, // ♣
            {0x2664, "White spade suit"}, // ♤
            {0x2665, "Black heart suit"}, // ♥
            {0x2666, "Black diamond suit"}, // ♦
            {0x2667, "White club suit"}, // ♧
        };
        constexpr Char kSymbols1[] = {
            {0x2605, "Black star"}, // ★
            {0x2606, "White star"}, // ☆
        };
        constexpr Char kSymbols2[] = {
            {0x2669, "Quarter note"}, // ♩
            {0x266A, "Eighth note"}, // ♪
        };
        constexpr Char kSymbols3[] = {
            {0x2601, "Cloud"}, // ☁
            {0x2602, "Umbrella"}, // ☂
            {0x2603, "Snowman"}, // ☃
            {0x2604, "Comet"}, // ☄
            {0x2607, "Lightning"}, // ☇
            {0x2608, "Thunderstorm"}, // ☈
            {0x2609, "Sun"}, // ☉
            {0x263D, "First quarter moon"}, // ☽
            {0x263E, "Last quarter moon"}, // ☾
            {0x263F, "Mercury"}, // ☿
            {0x2643, "Jupiter"}, // ♃
            {0x2645, "Uranus"}, // ♅
            {0x2646, "Neptune"}, // ♆
            {0x2647, "Pluto"}, // ♇
        };
        constexpr Char kSymbols4[] = {
            {0x260F, "White telephone"}, // ☏
            {0x2618, "Shamrock"}, // ☘
            {0x2620, "Skull and crossbones"}, // ☠
            {0x2621, "Caution sign"}, // ☡
            {0x2622, "Radioactive sign"}, // ☢
            {0x2623, "Biohazard sign"}, // ☣
            {0x262E, "Peace symbol"}, // ☮
            {0x262F, "Yin yang"}, // ☯
            {0x2640, "Female sign"}, // ♀
            {0x2642, "Male sign"}, // ♂
            {0x2668, "Hot springs"}, // ♨
        };
        constexpr Char kSymbols5[] = {
            {0x2656, "White chess rook"}, // ♖
            {0x2659, "White chess pawn"}, // ♙
            {0x265C, "Black chess rook"}, // ♜
            {0x265F, "Black chess pawn"}, // ♟
        };
        constexpr Char kSymbols6[] = {
            {0x261A, "Black left pointing index"}, // ☚
            {0x261B, "Black right pointing index"}, // ☛
            {0x261C, "White left pointing index"}, // ☜
            {0x261D, "White up pointing index"}, // ☝
            {0x261E, "White right pointing index"}, // ☞
            {0x261F, "White down pointing index"}, // ☟
        };
        constexpr Char kSymbols7[] = {
            {0x2610, "Ballot box"}, // ☐
            {0x2611, "Ballot box with check"}, // ☑
            {0x2612, "Ballot box with x"}, // ☒
            {0x2613, "Saltire"}, // ☓
        };

        // --- Numbers ---
        constexpr Char kNumbers0[] = {
            {0x2460, "Circled digit one"}, // ①
            {0x2461, "Circled digit two"}, // ②
            {0x2462, "Circled digit three"}, // ③
            {0x2463, "Circled digit four"}, // ④
            {0x2464, "Circled digit five"}, // ⑤
            {0x2465, "Circled digit six"}, // ⑥
            {0x2466, "Circled digit seven"}, // ⑦
            {0x2467, "Circled digit eight"}, // ⑧
            {0x2468, "Circled digit nine"}, // ⑨
            {0x2469, "Circled number ten"}, // ⑩
            {0x246A, "Circled number eleven"}, // ⑪
            {0x246B, "Circled number twelve"}, // ⑫
            {0x246C, "Circled number thirteen"}, // ⑬
            {0x246D, "Circled number fourteen"}, // ⑭
            {0x246E, "Circled number fifteen"}, // ⑮
            {0x246F, "Circled number sixteen"}, // ⑯
            {0x2470, "Circled number seventeen"}, // ⑰
            {0x2471, "Circled number eighteen"}, // ⑱
            {0x2472, "Circled number nineteen"}, // ⑲
            {0x2473, "Circled number twenty"}, // ⑳
            {0x24EA, "Circled digit zero"}, // ⓪
        };
        constexpr Char kNumbers1[] = {
            {0x24EB, "Negative circled number eleven"}, // ⓫
            {0x24EC, "Negative circled number twelve"}, // ⓬
            {0x24ED, "Negative circled number thirteen"}, // ⓭
            {0x24EE, "Negative circled number fourteen"}, // ⓮
            {0x24EF, "Negative circled number fifteen"}, // ⓯
            {0x24F0, "Negative circled number sixteen"}, // ⓰
            {0x24F1, "Negative circled number seventeen"}, // ⓱
            {0x24F2, "Negative circled number eighteen"}, // ⓲
            {0x24F3, "Negative circled number nineteen"}, // ⓳
            {0x24F4, "Negative circled number twenty"}, // ⓴
            {0x24FF, "Negative circled digit zero"}, // ⓿
        };
        constexpr Char kNumbers2[] = {
            {0x2474, "Digit in brackets one"}, // ⑴
            {0x2475, "Digit in brackets two"}, // ⑵
            {0x2476, "Digit in brackets three"}, // ⑶
            {0x2477, "Digit in brackets four"}, // ⑷
            {0x2478, "Digit in brackets five"}, // ⑸
            {0x2479, "Digit in brackets six"}, // ⑹
            {0x247A, "Digit in brackets seven"}, // ⑺
            {0x247B, "Digit in brackets eight"}, // ⑻
            {0x247C, "Digit in brackets nine"}, // ⑼
            {0x247D, "Number in brackets ten"}, // ⑽
            {0x247E, "Number in brackets eleven"}, // ⑾
            {0x247F, "Number in brackets twelve"}, // ⑿
            {0x2480, "Number in brackets thirteen"}, // ⒀
            {0x2481, "Number in brackets fourteen"}, // ⒁
            {0x2482, "Number in brackets fifteen"}, // ⒂
            {0x2483, "Number in brackets sixteen"}, // ⒃
            {0x2484, "Number in brackets seventeen"}, // ⒄
            {0x2485, "Number in brackets eighteen"}, // ⒅
            {0x2486, "Number in brackets nineteen"}, // ⒆
            {0x2487, "Number in brackets twenty"}, // ⒇
        };
        constexpr Char kNumbers3[] = {
            {0x2488, "Digit one with a dot"}, // ⒈
            {0x2489, "Digit two with a dot"}, // ⒉
            {0x248A, "Digit three with a dot"}, // ⒊
            {0x248B, "Digit four with a dot"}, // ⒋
            {0x248C, "Digit five with a dot"}, // ⒌
            {0x248D, "Digit six with a dot"}, // ⒍
            {0x248E, "Digit seven with a dot"}, // ⒎
            {0x248F, "Digit eight with a dot"}, // ⒏
            {0x2490, "Digit nine with a dot"}, // ⒐
            {0x2491, "Number ten with a dot"}, // ⒑
            {0x2492, "Number eleven with a dot"}, // ⒒
            {0x2493, "Number twelve with a dot"}, // ⒓
            {0x2494, "Number thirteen with a dot"}, // ⒔
            {0x2495, "Number fourteen with a dot"}, // ⒕
            {0x2496, "Number fifteen with a dot"}, // ⒖
            {0x2497, "Number sixteen with a dot"}, // ⒗
            {0x2498, "Number seventeen with a dot"}, // ⒘
            {0x2499, "Number eighteen with a dot"}, // ⒙
            {0x249A, "Number nineteen with a dot"}, // ⒚
            {0x249B, "Number twenty with a dot"}, // ⒛
        };
        constexpr Char kNumbers4[] = {
            {0x00B2, "Superscript two"}, // ²
            {0x00B3, "Superscript three"}, // ³
            {0x00B9, "Superscript one"}, // ¹
            {0x2074, "Superscript four"}, // ⁴
            {0x207B, "Superscript minus"}, // ⁻
            {0x207C, "Superscript equals sign"}, // ⁼
            {0x207F, "Superscript latin small letter n"}, // ⁿ
            {0x2080, "Subscript zero"}, // ₀
            {0x2081, "Subscript one"}, // ₁
            {0x2082, "Subscript two"}, // ₂
            {0x2083, "Subscript three"}, // ₃
            {0x2084, "Subscript four"}, // ₄
            {0x2085, "Subscript five"}, // ₅
            {0x2086, "Subscript six"}, // ₆
            {0x2087, "Subscript seven"}, // ₇
            {0x2088, "Subscript eight"}, // ₈
            {0x2089, "Subscript nine"}, // ₉
            {0x208A, "Subscript plus sign"}, // ₊
            {0x208B, "Subscript minus"}, // ₋
            {0x208C, "Subscript equals sign"}, // ₌
            {0x208D, "Subscript left parenthesis"}, // ₍
            {0x208E, "Subscript right parenthesis"}, // ₎
        };

        // --- Letters ---
        constexpr Char kLetters0[] = {
            {0x00C0, "Capital A with grave"}, // À
            {0x00C1, "Capital A with acute"}, // Á
            {0x00C2, "Capital A with circumflex"}, // Â
            {0x00C3, "Capital A with tilde"}, // Ã
            {0x00C4, "Capital A with diaeresis"}, // Ä
            {0x00C5, "Capital A with ring above"}, // Å
            {0x00C6, "Capital AE"}, // Æ
            {0x00C7, "Capital C with cedilla"}, // Ç
            {0x00C8, "Capital E with grave"}, // È
            {0x00C9, "Capital E with acute"}, // É
            {0x00CA, "Capital E with circumflex"}, // Ê
            {0x00CB, "Capital E with diaeresis"}, // Ë
            {0x00CC, "Capital I with grave"}, // Ì
            {0x00CD, "Capital I with acute"}, // Í
            {0x00CE, "Capital I with circumflex"}, // Î
            {0x00CF, "Capital I with diaeresis"}, // Ï
            {0x00D0, "Capital ETH"}, // Ð
            {0x00D1, "Capital N with tilde"}, // Ñ
            {0x00D2, "Capital O with grave"}, // Ò
            {0x00D3, "Capital O with acute"}, // Ó
            {0x00D4, "Capital O with circumflex"}, // Ô
            {0x00D5, "Capital O with tilde"}, // Õ
            {0x00D6, "Capital O with diaeresis"}, // Ö
            {0x00D8, "Capital O with stroke"}, // Ø
            {0x00D9, "Capital U with grave"}, // Ù
            {0x00DA, "Capital U with acute"}, // Ú
            {0x00DB, "Capital U with circumflex"}, // Û
            {0x00DC, "Capital U with diaeresis"}, // Ü
            {0x00DD, "Capital Y with acute"}, // Ý
            {0x00DE, "Capital THORN"}, // Þ
            {0x00DF, "Small sharp s"}, // ß
            {0x00E0, "Small a with grave"}, // à
            {0x00E1, "Small a with acute"}, // á
            {0x00E2, "Small a with circumflex"}, // â
            {0x00E3, "Small a with tilde"}, // ã
            {0x00E4, "Small a with diaeresis"}, // ä
            {0x00E5, "Small a with ring above"}, // å
            {0x00E6, "Small ae"}, // æ
            {0x00E7, "Small c with cedilla"}, // ç
            {0x00E8, "Small e with grave"}, // è
            {0x00E9, "Small e with acute"}, // é
            {0x00EA, "Small e with circumflex"}, // ê
            {0x00EB, "Small e with diaeresis"}, // ë
            {0x00EC, "Small i with grave"}, // ì
            {0x00ED, "Small i with acute"}, // í
            {0x00EE, "Small i with circumflex"}, // î
            {0x00EF, "Small i with diaeresis"}, // ï
            {0x00F0, "Small eth"}, // ð
            {0x00F1, "Small n with tilde"}, // ñ
            {0x00F2, "Small o with grave"}, // ò
            {0x00F3, "Small o with acute"}, // ó
            {0x00F4, "Small o with circumflex"}, // ô
            {0x00F5, "Small o with tilde"}, // õ
            {0x00F6, "Small o with diaeresis"}, // ö
            {0x00F8, "Small o with stroke"}, // ø
            {0x00F9, "Small u with grave"}, // ù
            {0x00FA, "Small u with acute"}, // ú
            {0x00FB, "Small u with circumflex"}, // û
            {0x00FC, "Small u with diaeresis"}, // ü
            {0x00FD, "Small y with acute"}, // ý
            {0x00FE, "Small thorn"}, // þ
            {0x0131, "Small dotless i"}, // ı
            {0x0141, "Capital L with stroke"}, // Ł
            {0x0142, "Small l with stroke"}, // ł
            {0x0152, "Capital ligature OE"}, // Œ
            {0x0153, "Small ligature oe"}, // œ
            {0x0160, "Capital S with caron"}, // Š
            {0x0161, "Small s with caron"}, // š
            {0x0178, "Capital Y with diaeresis"}, // Ÿ
            {0x017D, "Capital Z with caron"}, // Ž
            {0x017E, "Small z with caron"}, // ž
        };
        constexpr Char kLetters1[] = {
            {0x24B6, "Circled capital A"}, // Ⓐ
            {0x24B7, "Circled capital B"}, // Ⓑ
            {0x24B8, "Circled capital C"}, // Ⓒ
            {0x24B9, "Circled capital D"}, // Ⓓ
            {0x24BA, "Circled capital E"}, // Ⓔ
            {0x24BB, "Circled capital F"}, // Ⓕ
            {0x24BC, "Circled capital G"}, // Ⓖ
            {0x24BD, "Circled capital H"}, // Ⓗ
            {0x24BE, "Circled capital I"}, // Ⓘ
            {0x24BF, "Circled capital J"}, // Ⓙ
            {0x24C0, "Circled capital K"}, // Ⓚ
            {0x24C1, "Circled capital L"}, // Ⓛ
            {0x24C2, "Circled capital M"}, // Ⓜ
            {0x24C3, "Circled capital N"}, // Ⓝ
            {0x24C4, "Circled capital O"}, // Ⓞ
            {0x24C5, "Circled capital P"}, // Ⓟ
            {0x24C6, "Circled capital Q"}, // Ⓠ
            {0x24C7, "Circled capital R"}, // Ⓡ
            {0x24C8, "Circled capital S"}, // Ⓢ
            {0x24C9, "Circled capital T"}, // Ⓣ
            {0x24CA, "Circled capital U"}, // Ⓤ
            {0x24CB, "Circled capital V"}, // Ⓥ
            {0x24CC, "Circled capital W"}, // Ⓦ
            {0x24CD, "Circled capital X"}, // Ⓧ
            {0x24CE, "Circled capital Y"}, // Ⓨ
            {0x24CF, "Circled capital Z"}, // Ⓩ
            {0x24D0, "Circled small a"}, // ⓐ
            {0x24D1, "Circled small b"}, // ⓑ
            {0x24D2, "Circled small c"}, // ⓒ
            {0x24D3, "Circled small d"}, // ⓓ
            {0x24D4, "Circled small e"}, // ⓔ
            {0x24D5, "Circled small f"}, // ⓕ
            {0x24D6, "Circled small g"}, // ⓖ
            {0x24D7, "Circled small h"}, // ⓗ
            {0x24D8, "Circled small i"}, // ⓘ
            {0x24D9, "Circled small j"}, // ⓙ
            {0x24DA, "Circled small k"}, // ⓚ
            {0x24DB, "Circled small l"}, // ⓛ
            {0x24DC, "Circled small m"}, // ⓜ
            {0x24DD, "Circled small n"}, // ⓝ
            {0x24DE, "Circled small o"}, // ⓞ
            {0x24DF, "Circled small p"}, // ⓟ
            {0x24E0, "Circled small q"}, // ⓠ
            {0x24E1, "Circled small r"}, // ⓡ
            {0x24E2, "Circled small s"}, // ⓢ
            {0x24E3, "Circled small t"}, // ⓣ
            {0x24E4, "Circled small u"}, // ⓤ
            {0x24E5, "Circled small v"}, // ⓥ
            {0x24E6, "Circled small w"}, // ⓦ
            {0x24E7, "Circled small x"}, // ⓧ
            {0x24E8, "Circled small y"}, // ⓨ
            {0x24E9, "Circled small z"}, // ⓩ
        };
        constexpr Char kLetters2[] = {
            {0x249C, "Small letter in brackets a"}, // ⒜
            {0x249D, "Small letter in brackets b"}, // ⒝
            {0x249E, "Small letter in brackets c"}, // ⒞
            {0x249F, "Small letter in brackets d"}, // ⒟
            {0x24A0, "Small letter in brackets e"}, // ⒠
            {0x24A1, "Small letter in brackets f"}, // ⒡
            {0x24A2, "Small letter in brackets g"}, // ⒢
            {0x24A3, "Small letter in brackets h"}, // ⒣
            {0x24A4, "Small letter in brackets i"}, // ⒤
            {0x24A5, "Small letter in brackets j"}, // ⒥
            {0x24A6, "Small letter in brackets k"}, // ⒦
            {0x24A7, "Small letter in brackets l"}, // ⒧
            {0x24A8, "Small letter in brackets m"}, // ⒨
            {0x24A9, "Small letter in brackets n"}, // ⒩
            {0x24AA, "Small letter in brackets o"}, // ⒪
            {0x24AB, "Small letter in brackets p"}, // ⒫
            {0x24AC, "Small letter in brackets q"}, // ⒬
            {0x24AD, "Small letter in brackets r"}, // ⒭
            {0x24AE, "Small letter in brackets s"}, // ⒮
            {0x24AF, "Small letter in brackets t"}, // ⒯
            {0x24B0, "Small letter in brackets u"}, // ⒰
            {0x24B1, "Small letter in brackets v"}, // ⒱
            {0x24B2, "Small letter in brackets w"}, // ⒲
            {0x24B3, "Small letter in brackets x"}, // ⒳
            {0x24B4, "Small letter in brackets y"}, // ⒴
            {0x24B5, "Small letter in brackets z"}, // ⒵
        };
        constexpr Char kLetters3[] = {
            {0x2102, "Double-struck capital C"}, // ℂ
            {0x210A, "Script small g"}, // ℊ
            {0x210B, "Script capital H"}, // ℋ
            {0x210D, "Double-struck capital H"}, // ℍ
            {0x210E, "Planck constant"}, // ℎ
            {0x2110, "Script capital I"}, // ℐ
            {0x2111, "Black-letter capital I"}, // ℑ
            {0x2112, "Script capital L"}, // ℒ
            {0x2113, "Script small l"}, // ℓ
            {0x2115, "Double-struck capital N"}, // ℕ
            {0x2118, "Script capital P"}, // ℘
            {0x2119, "Double-struck capital P"}, // ℙ
            {0x211A, "Double-struck capital Q"}, // ℚ
            {0x211B, "Script capital R"}, // ℛ
            {0x211C, "Black-letter capital R"}, // ℜ
            {0x211D, "Double-struck capital R"}, // ℝ
            {0x2124, "Double-struck capital Z"}, // ℤ
            {0x2126, "Ohm sign"}, // Ω
            {0x2127, "Inverted ohm sign"}, // ℧
            {0x212C, "Script capital B"}, // ℬ
            {0x212D, "Black-letter capital C"}, // ℭ
            {0x212F, "Script small e"}, // ℯ
            {0x2130, "Script capital E"}, // ℰ
            {0x2131, "Script capital F"}, // ℱ
            {0x2133, "Script capital M"}, // ℳ
            {0x2134, "Script small o"}, // ℴ
            {0x2135, "Alef symbol"}, // ℵ
        };

        // --- Lines ---
        constexpr Char kLines0[] = {
            {0x2500, "Box drawings light horizontal"}, // ─
            {0x2501, "Box drawings heavy horizontal"}, // ━
            {0x2504, "Box drawings light triple dash horizontal"}, // ┄
            {0x2505, "Box drawings heavy triple dash horizontal"}, // ┅
            {0x2508, "Box drawings light quadruple dash horizontal"}, // ┈
            {0x2509, "Box drawings heavy quadruple dash horizontal"}, // ┉
            {0x250C, "Box drawings light down and right"}, // ┌
            {0x250F, "Box drawings heavy down and right"}, // ┏
            {0x2510, "Box drawings light down and left"}, // ┐
            {0x2513, "Box drawings heavy down and left"}, // ┓
            {0x252C, "Box drawings light down and horizontal"}, // ┬
            {0x2533, "Box drawings heavy down and horizontal"}, // ┳
            {0x2550, "Box drawings double horizontal"}, // ═
            {0x2554, "Box drawings double down and right"}, // ╔
            {0x2557, "Box drawings double down and left"}, // ╗
            {0x2566, "Box drawings double down and horizontal"}, // ╦
            {0x256D, "Box drawings light arc down and right"}, // ╭
            {0x256E, "Box drawings light arc down and left"}, // ╮
            {0x2571, "Box drawings light diagonal upper right to lower left"}, // ╱
            {0x2572, "Box drawings light diagonal upper left to lower right"}, // ╲
            {0x2573, "Box drawings light diagonal cross"}, // ╳
        };
        constexpr Char kLines1[] = {
            {0x2581, "Lower one eighth block"}, // ▁
            {0x2582, "Lower one quarter block"}, // ▂
            {0x2583, "Lower three eighths block"}, // ▃
            {0x2584, "Lower half block"}, // ▄
            {0x2585, "Lower five eighths block"}, // ▅
            {0x2586, "Lower three quarters block"}, // ▆
            {0x2587, "Lower seven eighths block"}, // ▇
            {0x2596, "Quadrant lower left"}, // ▖
            {0x2597, "Quadrant lower right"}, // ▗
        };

        // --- CJK ---
        constexpr Char kCjk0[] = {
            {0x3001, "Ideographic comma"}, // 、
            {0x3002, "Ideographic full stop"}, // 。
            {0x3003, "Ditto mark"}, // 〃
            {0x3005, "Ideographic iteration mark"}, // 々
            {0x3007, "Ideographic number zero"}, // 〇
            {0x3012, "Postal mark"}, // 〒
            {0x3013, "Geta mark"}, // 〓
            {0x301C, "Wave dash"}, // 〜
            {0x301D, "Reversed double prime quotation mark"}, // 〝
            {0x301E, "Double prime quotation mark"}, // 〞
            {0x301F, "Low double prime quotation mark"}, // 〟
        };
        constexpr Char kCjk1[] = {
            {0x3008, "Left angle bracket"}, // 〈
            {0x3009, "Right angle bracket"}, // 〉
            {0x300A, "Left double angle bracket"}, // 《
            {0x300B, "Right double angle bracket"}, // 》
            {0x300C, "Left corner bracket"}, // 「
            {0x300D, "Right corner bracket"}, // 」
            {0x300E, "Left white corner bracket"}, // 『
            {0x300F, "Right white corner bracket"}, // 』
            {0x3010, "Left black lenticular bracket"}, // 【
            {0x3011, "Right black lenticular bracket"}, // 】
            {0x3014, "Left tortoise shell bracket"}, // 〔
            {0x3015, "Right tortoise shell bracket"}, // 〕
            {0x3016, "Left white lenticular bracket"}, // 〖
            {0x3017, "Right white lenticular bracket"}, // 〗
            {0x3018, "Left white tortoise shell bracket"}, // 〘
            {0x3019, "Right white tortoise shell bracket"}, // 〙
            {0x301A, "Left white square bracket"}, // 〚
            {0x301B, "Right white square bracket"}, // 〛
        };

        constexpr Group kPunctuationGroups[] = {
            {TX("Dashes and dots"), kPunctuation0, std::size(kPunctuation0)},
            {TX("Quotes"), kPunctuation1, std::size(kPunctuation1)},
            {TX("Marks"), kPunctuation2, std::size(kPunctuation2)},
        };
        constexpr Group kMoneyGroups[] = {
            {TX("Money"), kMoney0, std::size(kMoney0)},
            {TX("Signs"), kMoney1, std::size(kMoney1)},
        };
        constexpr Group kMathsGroups[] = {
            {TX("Basic"), kMaths0, std::size(kMaths0)},
            {TX("Relations"), kMaths1, std::size(kMaths1)},
            {TX("Sets and logic"), kMaths2, std::size(kMaths2)},
            {TX("Operators"), kMaths3, std::size(kMaths3)},
        };
        constexpr Group kArrowsGroups[] = {
            {TX("Simple"), kArrows0, std::size(kArrows0)},
            {TX("Double"), kArrows1, std::size(kArrows1)},
            {TX("Outlined"), kArrows2, std::size(kArrows2)},
            {TX("Bent and round"), kArrows3, std::size(kArrows3)},
            {TX("More arrows"), kArrows4, std::size(kArrows4)},
        };
        constexpr Group kShapesGroups[] = {
            {TX("Squares"), kShapes0, std::size(kShapes0)},
            {TX("Triangles"), kShapes1, std::size(kShapes1)},
            {TX("Diamonds and circles"), kShapes2, std::size(kShapes2)},
            {TX("Technical"), kShapes3, std::size(kShapes3)},
            {TX("Play buttons"), kShapes4, std::size(kShapes4)},
        };
        constexpr Group kSymbolsGroups[] = {
            {TX("Cards"), kSymbols0, std::size(kSymbols0)},
            {TX("Stars"), kSymbols1, std::size(kSymbols1)},
            {TX("Music"), kSymbols2, std::size(kSymbols2)},
            {TX("Weather and sky"), kSymbols3, std::size(kSymbols3)},
            {TX("Signs"), kSymbols4, std::size(kSymbols4)},
            {TX("Chess"), kSymbols5, std::size(kSymbols5)},
            {TX("Hands"), kSymbols6, std::size(kSymbols6)},
            {TX("Boxes"), kSymbols7, std::size(kSymbols7)},
        };
        constexpr Group kNumbersGroups[] = {
            {TX("Circled"), kNumbers0, std::size(kNumbers0)},
            {TX("Circled, filled"), kNumbers1, std::size(kNumbers1)},
            {TX("In brackets"), kNumbers2, std::size(kNumbers2)},
            {TX("With a dot"), kNumbers3, std::size(kNumbers3)},
            {TX("Small"), kNumbers4, std::size(kNumbers4)},
        };
        constexpr Group kLettersGroups[] = {
            {TX("With accents"), kLetters0, std::size(kLetters0)},
            {TX("Circled"), kLetters1, std::size(kLetters1)},
            {TX("In brackets"), kLetters2, std::size(kLetters2)},
            {TX("Letterlike"), kLetters3, std::size(kLetters3)},
        };
        constexpr Group kLinesGroups[] = {
            {TX("Line pieces"), kLines0, std::size(kLines0)},
            {TX("Blocks"), kLines1, std::size(kLines1)},
        };
        constexpr Group kCjkGroups[] = {
            {TX("Marks"), kCjk0, std::size(kCjk0)},
            {TX("Brackets"), kCjk1, std::size(kCjk1)},
        };

        constexpr Tab kTabs[] = {
            {TX("Punctuation"), kPunctuationGroups, std::size(kPunctuationGroups)},
            {TX("Money and signs"), kMoneyGroups, std::size(kMoneyGroups)},
            {TX("Maths"), kMathsGroups, std::size(kMathsGroups)},
            {TX("Arrows"), kArrowsGroups, std::size(kArrowsGroups)},
            {TX("Shapes"), kShapesGroups, std::size(kShapesGroups)},
            {TX("Symbols"), kSymbolsGroups, std::size(kSymbolsGroups)},
            {TX("Numbers"), kNumbersGroups, std::size(kNumbersGroups)},
            {TX("Letters"), kLettersGroups, std::size(kLettersGroups)},
            {TX("Lines and blocks"), kLinesGroups, std::size(kLinesGroups)},
            {TX("CJK"), kCjkGroups, std::size(kCjkGroups)},
        };
    }

    const Tab* Tabs() { return kTabs; }
    size_t TabCount() { return std::size(kTabs); }
}
