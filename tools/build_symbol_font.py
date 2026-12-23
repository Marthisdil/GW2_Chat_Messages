# SPDX-License-Identifier: LGPL-3.0-only
"""Makes resources/fonts/symbols.ttf, the font the special character picker draws with
(docs/design.md, "Special character picker").

It holds only the characters of src/CharTable.cpp (tests/CharPickerTests.cpp checks that none is
missing), taken from two fonts under the SIL Open Font License 1.1:
  - JuliaMono-Regular.ttf (https://github.com/cormullion/juliamono), for almost everything
  - MPLUS1p-Regular.ttf   (https://github.com/google/fonts, ofl/mplus1p), for what it lacks (CJK)
Their licences are next to the font in resources/fonts/. "JuliaMono" is a reserved font name, so
the result has a name of its own; the copyright notices and the licence are in its name table.

Needs fonttools (py -m pip install fonttools). Only run again when the table changes:
  py -X utf8 tools/build_symbol_font.py <JuliaMono-Regular.ttf> <MPLUS1p-Regular.ttf>
"""
import re
import sys
from pathlib import Path

from fontTools.fontBuilder import FontBuilder
from fontTools.pens.recordingPen import DecomposingRecordingPen
from fontTools.pens.transformPen import TransformPen
from fontTools.pens.ttGlyphPen import TTGlyphPen
from fontTools.ttLib import TTFont

ROOT = Path(__file__).resolve().parent.parent
NAME = "Chat Symbols"


def table_characters():
    text = (ROOT / "src" / "CharTable.cpp").read_text(encoding="utf-8")
    return sorted({int(m, 16) for m in re.findall(r'\{0x([0-9A-F]+), "', text)})


def main():
    if len(sys.argv) != 3:
        sys.exit(__doc__)
    fonts = [TTFont(p, lazy=True) for p in sys.argv[1:3]]
    main_font = fonts[0]
    upem = main_font["head"].unitsPerEm
    characters = table_characters()

    pen = TTGlyphPen(None)  # what a missing character draws as: a plain box
    for points in ([(60, 0), (60, 700), (540, 700), (540, 0)], [(120, 60), (480, 60), (480, 640), (120, 640)]):
        pen.moveTo(points[0])
        for p in points[1:]:
            pen.lineTo(p)
        pen.closePath()
    glyphs = {".notdef": pen.glyph()}
    widths = {".notdef": 600}
    cmap, source, missing = {}, [0, 0], []
    for cp in characters:
        for i, font in enumerate(fonts):
            name = font.getBestCmap().get(cp)
            if name is None:
                continue
            scale = upem / font["head"].unitsPerEm
            glyph_set = font.getGlyphSet()
            parts = DecomposingRecordingPen(glyph_set)  # no glyph refers to one that's left out
            glyph_set[name].draw(parts)
            pen = TTGlyphPen(None)
            parts.replay(TransformPen(pen, (scale, 0, 0, scale, 0, 0)))
            ours = "uni%04X" % cp
            glyphs[ours] = pen.glyph()
            widths[ours] = round(glyph_set[name].width * scale)
            cmap[cp] = ours
            source[i] += 1
            break
        else:
            missing.append("U+%04X" % cp)

    fb = FontBuilder(upem, isTTF=True)
    fb.setupGlyphOrder(list(glyphs))
    fb.setupCharacterMap(cmap)
    fb.setupGlyf(glyphs)
    glyf = fb.font["glyf"]
    fb.setupHorizontalMetrics({n: (w, getattr(glyf[n], "xMin", 0)) for n, w in widths.items()})
    ascent, descent = main_font["hhea"].ascent, main_font["hhea"].descent
    fb.setupHorizontalHeader(ascent=ascent, descent=descent)
    fb.setupNameTable({
        "copyright": "Made for GW2 Chat Messages from JuliaMono (Copyright (c) 2020 - 2023, cormullion, with "
                     "Reserved Font Name JuliaMono) and M PLUS 1p (Copyright 2016 The M+ Project Authors).",
        "familyName": NAME,
        "styleName": "Regular",
        "uniqueFontIdentifier": NAME + " (GW2 Chat Messages)",
        "fullName": NAME,
        "psName": NAME.replace(" ", ""),
        "version": "Version 1.000",
        "licenseDescription": "This Font Software is licensed under the SIL Open Font License, Version 1.1. "
                              "This license is available with a FAQ at: https://openfontlicense.org",
        "licenseInfoURL": "https://openfontlicense.org",
    }, mac=False)
    fb.setupOS2(sTypoAscender=ascent, sTypoDescender=descent, usWinAscent=ascent, usWinDescent=abs(descent))
    fb.setupPost(keepGlyphNames=False)
    fb.updateHead(created=3870000000, modified=3870000000)  # fixed: the same input gives the same file
    fb.font.recalcTimestamp = False
    out = ROOT / "resources" / "fonts" / "symbols.ttf"
    fb.save(out)
    print("%s: %d characters (%d JuliaMono, %d M PLUS 1p), %d bytes" % (out.name, len(cmap), *source, out.stat().st_size))
    if missing:
        sys.exit("In neither font: " + " ".join(missing))


if __name__ == "__main__":
    main()
