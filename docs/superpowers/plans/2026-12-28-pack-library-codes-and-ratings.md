# Pack Library: Share Codes and Ratings Implementation Plan (part 3, the packs repository)

> **For agentic workers:** REQUIRED SUB-SKILL: Use superpowers:subagent-driven-development or superpowers:executing-plans to implement this plan task-by-task. Steps use checkbox (`- [ ]`) syntax for tracking.

**Goal:** The **Share a pack** form takes a share code as well as a file, and players can rate a pack on
GitHub, with the numbers in `ratings.json` and on the website.

**Architecture:** A share code is decoded by one small script into the same bytes a file would have, and
then takes the same way as a file. Rating issues are read again as a whole each time the website is built;
a small workflow only answers and closes each one and starts that build.

**Tech Stack:** Python 3.13 (standard library only), GitHub Actions, plain HTML, CSS and JavaScript.

**Spec:** `docs/design.md` in `Marthisdil/GW2_Chat_Messages`, "Macro pack library": "Ratings", "The list and
the numbers" and "The form takes a code". The addon's side is
[its own plan](2026-12-28-rate-and-share-from-the-game.md) and starts after this one is live.

| PR | Branch | Tasks | Players see |
|---|---|---|---|
| 1 | `feature/share-codes` | 1 | A **Share code** field in the form |
| - | (no code) | 2 | A trial, sent by the owner |
| 2 | `feature/ratings` | 3 to 6 | **Rate this pack**, averages, **Best rated** |

## Global Constraints

- That repository's `CLAUDE.md` holds, above all: never push to `main`; no issue text in a `run:` line; player
  text only through `md_code`, `md_block`, `for_log` or `textContent`; `permissions: {}` at the top of every
  workflow; actions pinned to a commit; standard library only; a test before its code.
- **The addon will rely on these names. They can't change after its release:** the form files
  `share-a-pack.yml` and `rate-a-pack.yml`; the field ids `name`, `description`, `tags`, `author`,
  `update_of`, `pack`, `rating`; the label `rated:<id>` cut to 50 characters; `votes`, `average`, `score` and
  `comments` in `ratings.json`.
- `ratings.json` stays `format` 1: the released addon reads only `downloads` and ignores the rest.
- A code: `CHATMSG1:`, at most 65,536 characters, decoded to at most 1 MB (`MAX_FILE`).
- Comments to players repeat nothing they wrote.
- Tests: `py -m unittest discover -s tests`, and `deno test --no-check --allow-read tests/site`.

## Review Focus

1. **An empty Share code field.** With `render: text` GitHub may write `_No response_` or an empty code
   block. Both mean "empty" (task 1; the trial shows which one it is).
2. **A code pasted with its own code fence or line breaks,** as copied from Discord. White space is skipped;
   anything else is damaged (task 1).
3. **A player votes twice, then edits the older issue.** The newer issue still counts, unless it's not a
   valid vote (task 3).
4. **A deleted GitHub account.** All of them show as the same account "ghost" (id 10137) or as none, so
   their votes can't be told apart and don't count (task 3).
5. **The player changes the pack in an edited rating, or takes the comment out.** The old `rated:` label has to
   go (task 4).

---

### Task 1: The form takes a code

**Files:**
- Create: `scripts/share_code.py`, `tests/test_share_code.py`
- Modify: `.github/ISSUE_TEMPLATE/share-a-pack.yml`, `scripts/forms.py`, `scripts/submission.py`,
  `tests/samples/issue_share.md`, `tests/test_forms.py`, `tests/test_submission_read.py`, `README.md`

**Interfaces:**
- Produces: `share_code.decode(text: str) -> bytes`, `share_code.MAX_CODE = 65_536`;
  `forms.share_fields(body)` returns `"code"` next to `"file_url"`: one of them is `""`, never both.

- [ ] **Step 1: Write the failing tests** in `tests/test_share_code.py`:

```python
def code(data: bytes) -> str:
    return "CHATMSG1:" + base64.b64encode(data).decode()

class Decode(unittest.TestCase):
    def test_good(self):
        self.assertEqual(decode(code(b'{"format":2}')), b'{"format":2}')
        text = code(b"x" * 100)
        self.assertEqual(decode(f"\n {text[:40]}\r\n{text[40:]}\t"), b"x" * 100)

    def test_refused(self):
        for why, bad in (
                ("isn't a share code", "hello"), ("isn't a share code", "CHATMSG:e30="),
                ("newer version", "CHATMSG2:e30="), ("damaged", "CHATMSG1:"), ("damaged", "CHATMSG1:e30"),
                ("damaged", "CHATMSG1:e31="),                 # unused bits that aren't zero
                ("damaged", "CHATMSG1:e30=e30="), ("damaged", "CHATMSG1:e3-="), ("damaged", "CHATMSG1:e30=\u200b"),
                ("too long", "CHATMSG1:" + "A" * 65_536)):
            with self.subTest(bad[:20]), self.assertRaisesRegex(PackError, why):
                decode(bad)
```

  In `tests/test_forms.py`: `test_good` expects `"code": ""`; with the code field filled and the file
  `_No response_`, `file_url` is `""` and `code` the text without its fence, for `"```text\n<code>\n```"`,
  `"```\n<code>\n```"` and the bare code; the empty forms `_No response_`, `"```text\n\n```"` and `"```text\n```"`
  all count as empty; both filled is refused (`"not both"`); neither is refused (`"missing"`). Add
  `("```text\n" * 7_000, ...)` to `test_crafted_values_take_no_time`.
  In `tests/test_submission_read.py`: an issue with the code of a good sample gives the same `pack.json` as
  the file does, and `download` isn't called; a damaged code gives `ok` false with its reason.

- [ ] **Step 2: Run them.** Expected: they fail (no module `share_code`).
- [ ] **Step 3: Write `scripts/share_code.py`.** Skip only space, tab, CR and LF. Compare
  `base64.b64encode(data)` with the input: `validate=True` alone lets unused bits through. The texts:
  - `This isn't a share code: it has to start with CHATMSG1:. Copy it again in the game.`
  - `This share code was made by a newer version of the addon than the library knows. Attach the file instead.`
  - `The share code is damaged: a part is missing or changed. Copy it again in the game and paste all of it.`
  - `The share code is too long: at most 65,536 characters. Attach the file instead.`
- [ ] **Step 4: Change the form and `forms.py`.** `SHARE` gets `"code": "Share code"` right before `"file"`. In the
  form: a `textarea`, id `code`, `render: text`, not required, described as "In the game: right-click a
  folder, chain or macro > Export > Copy share code, then paste it here. Notes aren't in it: attach the file
  if you want them in the pack." The file field is no longer required, its label stays, and its description
  starts with "Only without a share code." The steps at the top of the form name both ways, the code first.
  Texts: `Please use the share code or the file, not both.` and
  `The pack is missing: paste its share code, or drag the .json file into the form.`
- [ ] **Step 5: `submission.read`** takes `fields.pop("code")` too, and uses `decode(code)` when there is one, else
  `download`. Neither goes into `result.json`. (`FIELDS` stays as it is.)
- [ ] **Step 6: README,** "Share a pack": the code first, the file for big packs or to keep the notes.
- [ ] **Step 7: Run all tests,** `check_jsonschema` on the form, and the real `PackCheck` on a code's JSON (it was
  tried on 2026-12-28 with `core-tyria-fr`: exit code 0). Commit, and open the pull request.

No submission may be waiting when this is merged: an open issue from the old form lacks the new heading,
and its next edit would be refused. (2026-12-28: none is open.)

### Task 2: The trial (the owner sends it)

- [ ] **Step 1: Make the test code:** the biggest that the addon will ever paste. Write a made-up pack with
  invented macro names and messages whose code has 59,900 to 60,000 characters, and save the code as a text
  file for the owner. No file of the released packs, and nothing from the owner's library.
- [ ] **Step 2: Ask the owner** to send it with the form, name `Library test`, and to close the issue when it's
  been read. Never send it yourself.
- [ ] **Step 3: Look at the result:** did the form's page take it, did the check read it, and how does the issue
  show the empty file field? Then the same with a small file and no code, for the empty code field.
- [ ] **Step 4: Tell the owner the biggest size that works.** If 60,000 doesn't, halve the gap until one does.
  The number goes into the addon's plan (`kMaxPasteCode`) and the design, through the addon's session.

### Task 3: Count the ratings

**Files:** Create `scripts/ratings.py`, `tests/test_ratings.py`, `tests/samples/issue_rate.md`,
`.github/ISSUE_TEMPLATE/rate-a-pack.yml`

**Interfaces:**
- Consumes: `forms.parse`, `packlib.valid_id`, `PackError`.
- Produces: `RATE = {"pack": "Pack", "rating": "Rating", "comment": "Comment"}`;
  `read_rating(body: str) -> tuple[str, int, bool]` (id, stars, has a comment);
  `count(issues: list[dict], packs: dict[str, dict]) -> dict[str, dict]`, `packs` being id to `info.json`.

- [ ] **Step 1: Write the failing tests:**

```python
def test_read(self):
    self.assertEqual(read_rating(body("end-of-dragons", "4", "Nice")), ("end-of-dragons", 4, True))
    self.assertEqual(read_rating(body(" End-of-Dragons ", " 5 ", "_No response_")), ("end-of-dragons", 5, False))
    for bad in ("0", "6", "4.5", "5; rm", "five", "٤", "", "55", "-1"):
        with self.assertRaisesRegex(PackError, "1 to 5"): read_rating(body("end-of-dragons", bad))
    with self.assertRaisesRegex(PackError, "id"): read_rating(body("../x", "5"))

def test_count(self):
    # pack a: account 1 gives 1, then 5 in a newer issue; account 2 gives 4 with a comment. Pack b: account 1 gives 2.
    self.assertEqual(count(issues, packs), {
        "a": {"votes": 2, "average": 4.5, "score": 3.905, "comments": 1},  # (9 + 5 * 11/3) / 7
        "b": {"votes": 1, "average": 2.0, "score": 3.389, "comments": 0}})  # (2 + 5 * 11/3) / 6
```

  And not counted: the submitter's own vote (`packs[id]["submitter"]["id"]`), an unknown id, a pull request,
  `user` none, account 10137, a user of type `Bot`, an issue without the label `rating`, a body that isn't the
  form. The newest **valid** issue (highest number) of an account counts, open or closed. No votes at all: `{}`.

- [ ] **Step 2: Run them.** Expected: they fail.
- [ ] **Step 3: Write `count`.** Score as in the design, rounded to 3 places, the average to 1. The rating is
  matched with `[1-5]` and `re.fullmatch`, not `int()`, which takes other scripts' digits.
- [ ] **Step 4: The form:** title `"[RATING] "`, label `rating`, `pack` and `rating` as `input`, required, `comment` as
  `textarea`, not required. Its top text: everyone can read the rating and the comment, a new rating replaces
  the older one, and nothing about other players belongs there. A test compares ids and labels with `RATE`, as
  `TheFormItself` does.
- [ ] **Step 5: Run the tests, commit.**

### Task 4: Answer a rating

**Files:** Modify `scripts/ratings.py`, `tests/test_ratings.py`, `tests/fake_api.py`. Create
`.github/workflows/rate.yml`

**Interfaces:**
- Consumes: task 3; `submission.post_comment(api, issue, text, mark)`; `check_packs.read_info`.
- Produces: `answer(api, issue: int, packs: dict) -> None`; `py scripts/ratings.py answer <issue>`.

- [ ] **Step 1: Write the failing tests,** each on the fake API:
  - a good one with a comment: title `[RATING] End of Dragons` (the name from `info.json`), labels exactly
    `rating` and `rated:end-of-dragons`, closed as `completed`, no comment by the bot;
  - without a comment: only the label `rating`;
  - a 60-character id: the label has 50 characters;
  - a bad one: one comment with the reason, labels only `rating`, closed as `not_planned`; what the player
    wrote isn't in the comment;
  - the submitter's own: the same, with `You shared this pack, so your own rating doesn't count.`;
  - a bad one edited into a good one: closed as `completed`, and the bot's comment now says `This rating counts now.`;
  - the pack changed or the comment taken out: the old `rated:` label is gone;
  - the label `rating` is missing by now: nothing is written;
  - every case but the last ends with one `POST actions/workflows/publish.yml/dispatches`, `{"ref": "main"}`.
- [ ] **Step 2: Run them.** Expected: they fail.
- [ ] **Step 3: Write `answer`.** Labels with `PUT issues/<n>/labels`, which replaces all of them. (GitHub makes a label
  that doesn't exist yet: the trial in task 6 confirms it.)
- [ ] **Step 4: `rate.yml`:** on `issues: [opened, edited, reopened]` with
  `contains(github.event.issue.labels.*.name, 'rating')`; one job, `contents: read`, `issues: write`,
  `actions: write` (to start Publish, the one thing a workflow's own token may start); concurrency per issue;
  only the issue's number gets into the command. One job is enough here: no file is read, and nothing a player
  wrote is written back.
- [ ] **Step 5: Run the tests** and `check_jsonschema` on the workflow. Commit.

### Task 5: The numbers in the list and on the website

**Files:** Modify `scripts/build_site.py`, `tests/test_build_site.py`, `site/index.html`, `site/app.js`,
`site/search.js`, `site/style.css`, `tests/site/search.test.mjs`

**Interfaces:**
- Consumes: `ratings.count`.
- Produces: `ratings.json`, per id: `downloads`, and for a pack with votes also `votes`, `average`, `score`, `comments`.

- [ ] **Step 1: Write the failing tests.** `build` with two rating issues gives
  `{"downloads": 5, "votes": 2, "average": 4.5, "score": ..., "comments": 1}`; a pack without votes keeps
  `{"downloads": 5}`; a pack that isn't listed isn't in it; a comment's text is nowhere in `_site/`; when GitHub
  doesn't give the issues, the run fails and the website stays as it is. In `search.test.mjs`:
  `sort(packs, ratings, "best")` puts the higher score first and packs without votes last, by name.
- [ ] **Step 2: Run them.** Expected: they fail.
- [ ] **Step 3: Build it.** `build` asks once: `api.get_all("issues", labels="rating", state="all")`. `--local` has no votes.
- [ ] **Step 4: The page:** **Best rated** in **Sort by**; in the list "4.6 of 5 (12)" next to the downloads; in the
  details a **Rating** row ("4.6 of 5, from 12 players" or "Not rated yet") and two links:
  `issues/new?template=rate-a-pack.yml&pack=<id>` (**Rate this pack**) and, with comments,
  `issues?q=is%3Aissue+label%3A%22rated%3A<id>%22` (**Read 5 comments**), the label cut to 50 characters as in
  task 4. Player text only through `textContent`, as everywhere.
- [ ] **Step 5: Look at it** with `--local` and a hand-written `ratings.json`, wide and narrow. Run the tests, commit.

### Task 6: The texts, then the trial

- [ ] **Step 1: README:** "Rate a pack" says how, that the newest rating counts, and that nobody rates their own
  pack. `REVIEWING.md`: a bad comment is hidden or deleted on its issue; taking the label `rating` off takes the
  vote out. `CLAUDE.md`: the labels `rating` and `rated:<id>`, "a rating is counted by `scripts/ratings.py` only",
  the names the addon relies on (above), and the code's limit.
- [ ] **Step 2: Ask the owner to make the label `rating`** before the merge, or to say yes to making it: a form can't set
  a label that doesn't exist.
- [ ] **Step 3: The pull request,** merged by the owner.
- [ ] **Step 4: The trial.** The owner's own packs can't be rated by the owner, so a vote that counts needs a second
  account (a friend's). Without one: the owner rates an official pack, which shows the answer for "you shared
  this pack", the title and the labels; counting stays covered by tests only. Say so in the report.
- [ ] **Step 5: Tell the owner** that the addon's plan can start, with the size from task 2, and that GitHub mails
  every rating: the filter for `[RATING]` in the design's setup step 7 is due now.

---

## Start message for the packs repository's session

Paste this into a new session on Opus in `C:\Dropbox\~ Github\GW2_Chat_Messages_Macro_Packs`:

```text
Build share codes and ratings in this repository. The plan is
"C:\Dropbox\~ Github\GW2_Chat_Messages\docs\superpowers\plans\2026-12-28-pack-library-codes-and-ratings.md"
and the design is the section "Macro pack library" in
"C:\Dropbox\~ Github\GW2_Chat_Messages\docs\design.md". Read both, and this repository's CLAUDE.md. Change
nothing in that repository. This checkout may be on an old branch: fetch, and start from origin/main.
Start with task 1 and stop after its pull request, because task 2 needs me to send a trial submission.
Stop and ask before anything that's public beyond a pull request: issues, comments, labels, settings.
Tell me the results the addon's session needs: the biggest code that works, and when ratings are live.
```
