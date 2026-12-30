# SPDX-License-Identifier: LGPL-3.0-only
"""Writes the made-up files the import and export pictures need, next to this script:

- macros.db: a Blish HUD Chat Shorts database (a LiteDB 5 file, laid out as tests/LiteDbTests.cpp does);
- raid-night-v1.json, raid-night-v2.json: two versions of a pack that isn't in the macro pack library;
- raid-night-old.json: version 1 without what says which pack it is, for connecting a folder to its pack;
- guild-evenings.json: scheduled macros, one with a sound file that isn't there, for the import's preview;
- wvw-evening.json: a schedule chain with three stages, for the import's preview;
- friend-code.txt: a friend's share code, a folder with three macros;
- guild-library.json: a folder with 160 macros, too long to paste into the macro pack library's form with its notes;
- raid-night-list1.json, raid-night-list2.json: the library's list, with one and then the other;
- rated-list.json, rated-ratings.json: a list with version 1 and three more made-up packs, and made-up ratings.

Usage: py tools/doc_pictures/files/make_files.py
Every name and message is made up. The files with real content aren't made here: end-of-dragons.json is
the macro pack library's own file (version 2), as tests/samples/packs_list_full.json lists it.
"""
import base64
import hashlib
import json
import pathlib
import struct

HERE = pathlib.Path(__file__).resolve().parent
PAGE = 8192


def write(name, data):
    (HERE / name).write_bytes(data if isinstance(data, bytes) else data.encode("utf-8"))


# --- macros.db ---------------------------------------------------------------------------------

class Oid(bytes):
    """An ObjectId."""


def bson(doc):
    body = b""
    for key, value in doc.items():
        name = key.encode() + b"\0"
        if isinstance(value, Oid):
            body += b"\x07" + name + value
        elif isinstance(value, dict):
            body += b"\x03" + name + bson(value)
        elif isinstance(value, list):
            body += b"\x04" + name + bson({str(i): v for i, v in enumerate(value)})
        elif isinstance(value, bool):
            body += b"\x08" + name + bytes([value])
        elif isinstance(value, int):
            body += b"\x10" + name + struct.pack("<i", value)
        else:
            text = value.encode("utf-8") + b"\0"
            body += b"\x02" + name + struct.pack("<i", len(text)) + text
    return struct.pack("<i", len(body) + 5) + body + b"\0"


def page(number, kind, collection, items=()):
    data = bytearray(PAGE)
    struct.pack_into("<IBII", data, 0, number, kind, 0xFFFFFFFF, 0xFFFFFFFF)
    struct.pack_into("<I", data, 19, collection)
    data[30] = len(items) - 1 if items else 0xFF  # the highest slot in use
    data[23] = len(items)
    at = 32
    for slot, item in enumerate(items):
        block = b"\0" + struct.pack("<IB", 0xFFFFFFFF, 0) + item  # one block: nothing after it
        data[at:at + len(block)] = block
        struct.pack_into("<HH", data, PAGE - (slot + 1) * 4, len(block), at)
        at += len(block)
    struct.pack_into("<H", data, 28, at)
    return bytes(data)


def database(collections):
    pages, names = [b""], {}
    for name, documents in collections.items():
        number = names[name] = len(pages)
        pages.append(page(number, 2, number))
        pages.append(page(number + 1, 4, number, [bson(d) for d in documents]))
    header = bytearray(page(0, 1, 0xFFFFFFFF))
    header[32:59] = b"** This is a LiteDB file **"
    header[59] = 8
    listed = bson(names)
    header[192:192 + len(listed)] = listed
    return bytes(header) + b"".join(pages[1:])


SHORTS = [  # title, game modes, lines
    ("World boss call", "PvE", [("Map", "World boss in 5 minutes, waypoint in squad chat!"), ("Squad", "On me, please.")]),
    ("Fractal greeting", "PvE", [("Party", "Hi all! Daily fractals, any order.")]),
    ("Keep under attack", "WvW", [("Team", "Our keep is under attack, all hands!")]),
    ("Good game", "PvP", [("Say", "Good game, everyone!")]),
    ("Guild hall open", "PvE, WvW, PvP", [("Guild", "The guild hall is open, come and say hi.")]),
    ("Looking for healer", "PvE", [("Party", "We still need a healer."), ("Guild", "Is a healer free for a strike?")]),
]


def chat_shorts():
    lines, macros = [], []
    for title, modes, texts in SHORTS:
        refs = []
        for channel, message in texts:
            oid = Oid(struct.pack(">I", 0x6A637797) + bytes(5) + struct.pack(">I", len(lines) + 1)[1:])
            lines.append({"_id": oid, "channel": channel, "whisper_to": "", "squad_broadcast": False, "message": message})
            refs.append({"$id": oid, "$ref": "chat_lines"})
        oid = Oid(struct.pack(">I", 0x6A637798) + bytes(5) + struct.pack(">I", len(macros) + 1)[1:])
        macros.append({"_id": oid, "lines": refs, "title": title, "voice_commands": [], "key_binding": "",
                       "game_mode": modes, "map_ids": [], "link_file": ""})
    return database({"chat_macros": macros, "chat_lines": lines})


# --- A pack with two versions ------------------------------------------------------------------

PACK = {"id": "raid-night", "name": "Raid night", "author": "A made-up guild"}
VERSIONS = {
    1: [("Welcome", "Welcome to raid night! Take a look at the squad message."),
        ("Groups", "Five players in each subgroup, please."),
        ("Break bars", "Keep your stuns for the break bars."),
        ("Voice chat", "Voice chat is optional tonight."),
        ("Thanks", "Thanks for coming, everyone!")],
    2: [("Welcome", "Welcome to raid night! Take a look at the squad message."),
        ("Groups", "Five players in each subgroup, one healer in each."),
        ("Food and utility", "Food and utility on, please."),
        ("Break bars", "Break bar in 5 seconds: stun, daze, knock back!"),
        ("Thanks", "Thanks for coming, everyone!")],
}


def pack_file(version):
    macros = [{"lines": [{"channel": "squad", "message": text, "squad_broadcast": False}], "name": name, "type": "macro"}
              for name, text in VERSIONS[version]]
    chain = {"children": macros, "name": "Before the first boss", "type": "chain"}
    folder = {"children": [chain], "name": PACK["name"], "type": "folder"}
    return json.dumps({"chains": {"children": [folder]}, "format": 2, "kind": "export",
                       "pack": {**PACK, "version": version}, "root": {"children": []}}, indent=2) + "\n"


# Three more for the picture of the ratings: only their names are shown, and none can be downloaded.
RATED = [({}, {"downloads": 86, "votes": 12, "average": 4.6, "score": 4.503, "comments": 5}),
         ({"id": "guild-parties", "name": "Guild parties", "type": "fun"}, {"downloads": 41, "votes": 3, "average": 4.7, "score": 4.4, "comments": 1}),
         ({"id": "keep-defence", "name": "Keep defence", "type": "wvw"}, {"downloads": 142, "votes": 21, "average": 3.9, "score": 3.968, "comments": 8}),
         ({"id": "story-night", "name": "Story night", "type": "roleplay"}, {"downloads": 9})]


def rated_list():
    out = json.loads(pack_list(1))
    out["packs"] = [{**out["packs"][0], **changes} for changes, _ in RATED]
    return json.dumps(out, indent=1) + "\n"


def rated_ratings():
    return json.dumps({"format": 1, "updated": "2026-12-26T10:58:47Z",
                       "packs": {changes.get("id", PACK["id"]): numbers for changes, numbers in RATED}}, indent=1) + "\n"


def pack_list(version):
    data = pack_file(version).encode("utf-8")
    entry = {**PACK, "description": "Squad messages for a guild's raid night.", "type": "guild", "language": "en",
             "tags": ["raid"], "version": version, "added": "2026-12-20T18:00:00Z", "updated": "2026-12-20T18:00:00Z",
             "official": False, "machine_translated": False, "size": len(data), "sha256": hashlib.sha256(data).hexdigest(),
             "folders": 1, "chains": 1, "macros": len(VERSIONS[version]), "game_modes": [], "needs_advanced": False,
             "export_format": 2, "maps": [],
             "tree": {"chains": [["f", PACK["name"], [["c", "Before the first boss", [name for name, _ in VERSIONS[version]]]]]]}}
    return json.dumps({"format": 1, "updated": "2026-12-26T10:58:47Z", "packs": [entry]}, indent=1) + "\n"


write("macros.db", chat_shorts())
for v in VERSIONS:
    write(f"raid-night-v{v}.json", pack_file(v))
    write(f"raid-night-list{v}.json", pack_list(v))
write("rated-list.json", rated_list())
write("rated-ratings.json", rated_ratings())
old = json.loads(pack_file(1))
del old["pack"]  # as the oldest files: it doesn't say which pack it is
write("raid-night-old.json", json.dumps(old, indent=2) + "\n")


def scheduled(name, channel, message, schedule):
    return {"type": "macro", "name": name, "lines": [{"channel": channel, "message": message}], "schedule": schedule}


write("guild-evenings.json", json.dumps({
    "format": 3, "kind": "export", "root": {"children": []}, "scheduled": {"children": [
        {"type": "folder", "name": "Thursdays", "children": [
            scheduled("Guild missions", "guild1", "Guild missions start in 15 minutes.",
                      {"kind": "at", "at": "19:15", "days": ["thu"], "sound": "file:horn.wav"}),
            scheduled("Squad advert", "map", "Open squad for the world bosses, join in!",
                      {"kind": "every", "every_min": 15, "from": "19:30", "to": "22:00", "days": "daily"}),
        ]},
    ]}}, indent=2) + "\n")


# --- wvw-evening.json ---------------------------------------------------------------------------

def stage(name, every_min, times, *messages):
    lines = {"lines": [{"channel": "guild1", "message": m} for m in messages]} if messages else {"same_message": True}
    return {"type": "macro", "name": name, "stage": {"every_min": every_min, "times": times}, **lines}


write("wvw-evening.json", json.dumps({
    "format": 4, "kind": "export", "root": {"children": []}, "schedule_chains": {"children": [
        {"type": "schedule_chain", "name": "WvW evening", "start": {"kind": "at", "at": "19:45", "days": ["tue", "thu"]}, "children": [
            stage("Form Up", 3, 6, "WvW tonight: we form up now and start at 8. Join the squad!"),
            stage("1st Hour", 10, 6, "We're out in WvW with a full squad. Come and join us!"),
            stage("2nd Hour", 15, 2),
        ]},
    ]}}, indent=2) + "\n")


# --- friend-code.txt (docs/wiki/Share-Codes.md, "How a code is made and read") ----------------------

def macro(name, *messages):
    return {"lines": [{"channel": "party", "message": m} for m in messages], "name": name, "type": "macro"}


friend = {"format": 1, "root": {"children": [{"type": "folder", "name": "Fractal night", "children": [
    macro("Ready?", "Ready? Food and utility on, please."),
    macro("Break the bar", "Break the bar now!"),
    macro("Well played", "Well played, see you tomorrow!"),
]}]}}
write("guild-library.json", json.dumps({"format": 1, "kind": "export", "root": {"children": [
    {"type": "folder", "name": "Guild library", "children": [
        {"type": "folder", "name": f"Evening {evening}", "children": [
            {**macro(f"Step {step}", f"Evening {evening}, step {step}: gather at the tag, food and utility on, please.",
                     "Wait for the count before you start."),
             "note": f"Evening {evening}, step {step}. Say it slowly, wait until everyone has read it, and answer questions first."}
            for step in range(1, 17)]}
        for evening in range(1, 11)]}]}}, separators=(",", ":")) + "\n")

write("friend-code.txt", "CHATMSG1:" + base64.b64encode(json.dumps(friend, separators=(",", ":")).encode("utf-8")).decode("ascii"))
