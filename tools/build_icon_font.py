# SPDX-License-Identifier: LGPL-3.0-only
"""Makes resources/fonts/game-icons.ttf, the font a button box's squares draw their icons with
(docs/design.md, "Button boxes", "Game symbols").

It holds only the icons of src/BoxSymbolTable.cpp (tests/BoxSymbolsTests.cpp checks that none is
missing), under the numbers they have there. They come from https://github.com/game-icons/icons at one
commit, and are under CC BY 3.0 (https://creativecommons.org/licenses/by/3.0/): their artists are
credited in THIRD-PARTY-NOTICES.txt and in the font. What's changed: made into a font, without the
black background.

Only run again when the table changes. How to add an icon, step by step:
docs/reference/button-box-symbols.md, "Adding an icon". It needs fonttools (made with 4.69.1) and a bare
clone of the icons at that commit:
  py -m venv build\\venv
  build\\venv\\Scripts\\python -m pip install fonttools==4.69.1
  git init --bare build\\game-icons.git
  git -C build\\game-icons.git fetch --depth 1 https://github.com/game-icons/icons <COMMIT below>
  build\\venv\\Scripts\\python -I -X utf8 tools\\build_icon_font.py build\\game-icons.git
  build\\venv\\Scripts\\python -I -X utf8 tools\\build_icon_font.py --credits   (the notices' list)
"""
import re
import subprocess
import sys
import textwrap
from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent
NAME = "Chat Game Icons"
COMMIT = "82d948812bfe3f269ef8f731dcdb07b08160edc4"
# Each artist's folder there. An artist who isn't here isn't in that commit's license.txt yet, or wasn't
# checked: look them up before adding them.
FOLDERS = {
    "Lorc": "lorc", "Delapouite": "delapouite", "Skoll": "skoll", "Sbed": "sbed", "Caro Asercion": "caro-asercion",
    "HeavenlyDog": "heavenly-dog", "John Colburn": "john-colburn", "DarkZaitzev": "darkzaitzev",
    "Carl Olsen": "carl-olsen", "Aussiesim": "aussiesim",
}
# Their addresses, from that commit's license.txt (the others give none).
ADDRESSES = {
    "Lorc": "http://lorcblog.blogspot.com", "Delapouite": "http://delapouite.com",
    "Sbed": "http://opengameart.org/content/95-game-icons", "HeavenlyDog": "http://www.gnomosygoblins.blogspot.com",
    "John Colburn": "http://ninmunanmu.com", "DarkZaitzev": "http://darkzaitzev.deviantart.com",
    "Carl Olsen": "https://twitter.com/unstoppableCarl",
}
SIZE = 512    # an icon's drawing
SCALE = 4
UPEM = SIZE * SCALE
# An icon's file, exactly: the black square and one white shape. Anything else (a group, a transform, a
# second shape) would be drawn wrong, so it stops the script.
SVG = re.compile(r'<svg xmlns="http://www\.w3\.org/2000/svg" viewBox="0 0 512 512"[^<>]*>'
                 r'<path d="M0 0h512v512H0z"\s*/?>(?:</path>)?'
                 r'<path (?:fill="#fff" d="([^"]+)"|d="([^"]+)" fill="#fff")\s*/?>(?:</path>)?</svg>')


def table():
    text = (ROOT / "src" / "BoxSymbolTable.cpp").read_text(encoding="utf-8")
    return [(int(cp, 16), name, icon, artist)
            for cp, name, icon, artist in re.findall(r'\{0x(E[0-9A-F]{3}), "([^"]*)", "([^"]*)", "([^"]*)"\}', text)]


def credits_text(rows):
    by_artist = {}
    for _, name, icon, artist in rows:
        by_artist.setdefault(artist, []).append(icon)
    lines = []
    for artist in sorted(by_artist, key=lambda a: (-len(by_artist[a]), a)):
        who = "%s (%s)" % (artist, ADDRESSES[artist]) if artist in ADDRESSES else artist
        lines += textwrap.wrap("Icons made by %s: %s." % (who, ", ".join(sorted(by_artist[artist]))), 100,
                               subsequent_indent="    ", break_on_hyphens=False) + [""]
    return "\n".join(lines[:-1])


def read_icons(clone, rows):
    """Each icon's path data, out of the commit itself: git checks the content by its hash."""
    asked = "".join("%s:%s/%s.svg\n" % (COMMIT, FOLDERS[artist], icon) for _, _, icon, artist in rows)
    answer = subprocess.run(["git", "-C", clone, "cat-file", "--batch"], input=asked.encode(), stdout=subprocess.PIPE, check=True).stdout
    at, paths = 0, []
    for _, _, icon, artist in rows:
        end = answer.index(b"\n", at)
        head = answer[at:end].split()
        if len(head) != 3 or head[1] != b"blob":
            sys.exit("Not in the clone: %s by %s (%s)" % (icon, artist, answer[at:end].decode(errors="replace")))
        size = int(head[2])
        m = SVG.fullmatch(answer[end + 1:end + 1 + size].decode("utf-8").strip())
        if not m:
            sys.exit("Not one white shape on the black square: %s by %s" % (icon, artist))
        paths.append(m[1] or m[2])
        at = end + 1 + size + 1
    return paths


def main():
    rows = table()
    if sys.argv[1:] == ["--credits"]:
        print(credits_text(rows))
        return
    if len(sys.argv) != 2:
        sys.exit(__doc__)

    from fontTools.fontBuilder import FontBuilder
    from fontTools.pens.cu2quPen import Cu2QuPen
    from fontTools.pens.transformPen import TransformPen
    from fontTools.pens.ttGlyphPen import TTGlyphPen
    from fontTools.svgLib.path import parse_path

    pen = TTGlyphPen(None)  # what a missing character draws as: a plain box
    for points in ([(256, 256), (256, 1792), (1792, 1792), (1792, 256)], [(384, 384), (1664, 384), (1664, 1664), (384, 1664)]):
        pen.moveTo(points[0])
        for p in points[1:]:
            pen.lineTo(p)
        pen.closePath()
    glyphs, cmap = {".notdef": pen.glyph()}, {}
    for (cp, _, _, _), path in zip(rows, read_icons(sys.argv[1], rows)):
        ours = "uni%04X" % cp
        pen = TTGlyphPen(None)
        # A font's y goes up, a drawing's down.
        parse_path(path, TransformPen(Cu2QuPen(pen, max_err=1.0), (SCALE, 0, 0, -SCALE, 0, UPEM)))
        glyphs[ours] = pen.glyph()
        cmap[cp] = ours

    artists = ", ".join(sorted({artist for _, _, _, artist in rows}, key=str.lower))
    fb = FontBuilder(UPEM, isTTF=True)
    fb.setupGlyphOrder(list(glyphs))
    fb.setupCharacterMap(cmap)
    fb.setupGlyf(glyphs)
    glyf = fb.font["glyf"]
    fb.setupHorizontalMetrics({n: (UPEM, getattr(glyf[n], "xMin", 0)) for n in glyphs})
    fb.setupHorizontalHeader(ascent=UPEM, descent=0)  # an icon fills its line exactly
    fb.setupNameTable({
        "copyright": "Made for GW2 Chat Messages from icons by %s (https://game-icons.net)." % artists,
        "familyName": NAME,
        "styleName": "Regular",
        "uniqueFontIdentifier": NAME + " (GW2 Chat Messages)",
        "fullName": NAME,
        "psName": NAME.replace(" ", ""),
        "version": "Version 1.000",
        "licenseDescription": "The icons are licensed under the Creative Commons Attribution 3.0 licence (CC BY 3.0). "
                              "Changed: made into a font, without the black background.",
        "licenseInfoURL": "https://creativecommons.org/licenses/by/3.0/",
    }, mac=False)
    fb.setupOS2(sTypoAscender=UPEM, sTypoDescender=0, usWinAscent=UPEM, usWinDescent=0)
    fb.setupPost(keepGlyphNames=False)
    fb.updateHead(created=3870000000, modified=3870000000)  # fixed: the same input gives the same file
    fb.font.recalcTimestamp = False
    out = ROOT / "resources" / "fonts" / "game-icons.ttf"
    fb.save(out)
    print("%s: %d icons, %d bytes" % (out.name, len(cmap), out.stat().st_size))


if __name__ == "__main__":
    main()
