# Macro Pack Library Implementation Plan (part 1, the packs repository)

> **For agentic workers:** REQUIRED SUB-SKILL: Use superpowers:subagent-driven-development or superpowers:executing-plans to implement this plan task-by-task. Steps use checkbox (`- [ ]`) syntax for tracking.

**Goal:** `Marthisdil/GW2_Chat_Messages_Macro_Packs` takes packs through a GitHub form, checks them,
lets the owner or a helper approve them, and publishes them with a searchable website and the two
list files the addon will read.

**Architecture:** Small Python scripts hold all the logic and are tested without a network; the
workflows only call them. A submission is read by a job that can't write; a second job checks that
job's result again and writes. Publishing trusts nothing from before the merge: it checks the packs on
`main` and who approved them once more.

**Tech Stack:** Python 3.13 (standard library only), GitHub Actions, GitHub Pages, plain HTML, CSS and
JavaScript, `PackCheck.exe` ([its plan](2026-12-25-pack-check.md)).

**Spec:** `docs/design.md` in `Marthisdil/GW2_Chat_Messages`, "Macro pack library", up to "Ratings", and
"Our 48 packs", "Setting it up" and "Checks". Ratings are part 3 and not in this plan.

## Global Constraints

- Everything a player wrote is untrusted: issue texts, file names, files, pack names.
- **No `${{ }}` with issue text in a `run:` line.** Only issue numbers and ids that were checked;
  everything else is read from `$GITHUB_EVENT_PATH` or the API by the scripts.
- Player text goes into comments and pull requests only through `md_code` or `md_block` (task 3), so it
  can't ping anyone, link or format; on the website only through `textContent`.
- Every workflow starts with `permissions: {}`, and each job lists only what it needs. No secrets, no
  caches (the job that reads a submission could fill one). `persist-credentials: false` at every checkout.
- Actions are pinned to a commit with the version as a comment (looked up 2026-12-25):

| Action | Version | Commit |
|---|---|---|
| `actions/checkout` | v7.0.1 | `3d3c42e5aac5ba805825da76410c181273ba90b1` |
| `actions/setup-python` | v7.1.0 | `6d4fd22b20465ccc0f7354476588e8df7c9ca0e0` |
| `actions/upload-artifact` | v7.0.2 | `cf430e030ddbb5b0abf93d22962f4752f3646cd9` |
| `actions/download-artifact` | v8.0.2 | `9000827ccba6bdab643e8b6fd33ac0654aef8333` |
| `actions/upload-pages-artifact` | v5.0.1 | `184611a949513b20f61dfa428290541c8711cfdf` |
| `actions/deploy-pages` | v5.0.1 | `368f82528645a54fb793d4d04e342629a3f51346` |

- Limits: file 1 MB; name 3 to 60 characters; description 300; 15 tags of 30; names in the list 32 KB
  a pack; `packs.json` 4 MB.
- Status names, exactly: `pack-check` and `reviewer-check`. Labels: `pack`, `report`, `publishing-problem`.
- Owner: GitHub account `Marthisdil`, id `98221`. Compare ids, never names.
- Never push to `main`: branches and pull requests, merged by the owner. Tests locally:
  `py -m unittest discover -s tests` (Node isn't on the owner's PC: the website's tests run in CI).

## Review Focus

1. **A pack id that Windows can't have as a folder** (`con`, `aux`, `nul`, `com1`): a clone of the
   repository would break. Such a name gets `-pack` (task 2).
2. **The submitter edits the issue again after the pack was approved, merged or published:** a changed
   pack needs a new approval, the same pack keeps it, and a closed issue does nothing (task 6).
3. **Two people submit packs with the same name before either is merged:** the second can't overwrite
   the first; its next check gives it `-2` (task 6).
4. **The GW2 API is down when the list is made:** packs are still published, with the map names the
   website had before (task 9).
5. **Someone changes a published file:** the list leaves that pack out and the run fails loudly, so the
   owner gets GitHub's mail (task 9).

## Decisions this plan adds to the design

- The form also asks whether the texts are machine-translated (`info.json` has the field).
- `info.json`'s dates come from the issue, so checking the same submission twice gives the same commit
  and doesn't throw an approval away.
- `packs/retired.json` belongs to the owner in `CODEOWNERS`, so only the owner can take a pack down.
- Setup step 5 gets one more tick, **Require approval of the most recent reviewable push**: a helper who
  changed a submission can't be the one who approves it.

## Files

| File | What it does |
|---|---|
| `scripts/packlib.py` | Ids, types, languages, `info.json`, the name tree and facts of a pack |
| `scripts/contents.py` | `contents.md`, the reviewer's points, safe Markdown |
| `scripts/forms.py` | Reads an issue made with a form |
| `scripts/github_api.py` | A small GitHub API client, replaced by a fake in the tests |
| `scripts/submission.py` | Commands `read`, `apply`, `withdraw` |
| `scripts/approval.py` | Who approved a pull request; command `status` |
| `scripts/publish.py` | Commands `plan`, `verify`, `release` |
| `scripts/build_site.py` | `packs.json`, `ratings.json` and the website's folder |
| `scripts/take_down.py`, `scripts/import_official.py` | Taking a pack down; our own packs |
| `scripts/pack_check_pin.json` | `{"commit": "<40 hex>", "max_format": 2}` |
| `.github/actions/pack-check/action.yml` | Builds `PackCheck.exe` from the pin |
| `.github/workflows/` | `check-submission`, `review-check`, `publish`, `take-down`, `tests` |
| `site/index.html`, `app.js`, `search.js`, `style.css` | The website |
| `tests/` | `test_*.py`, `site/search.test.mjs`, `samples/` |

---

### Task 1: The base

**Files:** Create `README.md`, `REVIEWING.md`, `CLAUDE.md`, `LICENSE`, `LICENSE-CODE`, `.gitignore`,
`.gitattributes` (`* text=auto eol=lf`), `.github/CODEOWNERS`, `.github/actions/pack-check/action.yml`,
`.github/workflows/tests.yml`, `scripts/pack_check_pin.json`, `packs/retired.json` (`{}`: id -> date)

**Interfaces:**
- Produces: the action `./.github/actions/pack-check` with the output `exe` (full path of
  `PackCheck.exe`), only on `windows-2022`.

- [ ] **Step 1: The licences.** Download both texts, never from memory: CC BY 4.0's legal code
  (`https://creativecommons.org/licenses/by/4.0/legalcode.txt`) into `LICENSE`, and the addon's
  `COPYING.LESSER` followed by its `COPYING` into `LICENSE-CODE`. README says which covers what.
- [ ] **Step 2: `CODEOWNERS`:** `* @Marthisdil`, then `/packs/` with no owner, then
  `/packs/retired.json @Marthisdil`.
- [ ] **Step 3: The action.** Reads the pin with PowerShell, refuses a commit that isn't 40 hex digits,
  checks out `Marthisdil/GW2_Chat_Messages` at it into `addon/`, runs
  `git submodule update --init vendor/json`, then `tools/pack_check/build.ps1`. The pin is the merge
  commit of the addon's PackCheck pull request. Until that's merged, do tasks 2 to 4.
- [ ] **Step 4: `tests.yml`:** on `push` to every branch but `submission-*` and `take-down-*`; on
  `pull_request` only from forks (`if: github.event_name != 'pull_request' ||
  github.event.pull_request.head.repo.fork`); by hand. Job `python` (ubuntu): the unit tests, and
  `check-jsonschema==0.40.0` with `vendor.github-workflows` on every workflow. Job `site` (ubuntu):
  `node --test tests/site/`. Job `packs` (windows, only when `packs/` changed): builds PackCheck,
  runs it on every pack and `PackCheck.exe official packs`.
- [ ] **Step 5: The labels.**
  `gh label create pack --color 1D76DB --description "A pack somebody shares"`, `report` (`D93F0B`,
  "A problem with a pack"), `publishing-problem` (`B60205`, "An approved pack wasn't published").
- [ ] **Step 6: `README.md`** (for players: what this is, the website, how to share, rate later, report,
  licences; and how to switch the daily run on again after 60 quiet days: **Actions > Publish >
  Enable workflow**), **`REVIEWING.md`** (the list of the design's reviewer duties; "refuse when in
  doubt"; to refuse, comment why and close the issue; direct pull requests with packs: point to the
  form), **`CLAUDE.md`** (this plan's Global Constraints, the wording rules below, how to test).
  Plain words, "I" for the owner, American date order never; an "AI Disclosure" as README's last section
  with the wording of the addon's README.
- [ ] **Step 7: Commit, push, open the PR** "Set up the pack library". Expected: `tests` is green
  (`packs` is skipped).

### Task 2: What a pack is (`packlib.py`)

**Files:** Create `scripts/packlib.py`, `tests/test_packlib.py`

**Interfaces:**
- Produces:

```python
TYPES = {"metas": "Metas and world bosses", "raids": "Raids and strikes", "fractals": "Fractals",
         "dungeons": "Dungeons", "wvw": "WvW", "pvp": "PvP", "squad": "Squad leading", "guild": "Guild",
         "roleplay": "Roleplay", "fun": "Fun and greetings", "other": "Other"}
LANGUAGES = {"en": "English", "de": "German", "fr": "French", "es": "Spanish", "zh": "Chinese", "other": "Other"}
OWNER_ID = 98221
class PackError(Exception): ...                                  # a text the submitter can read
def clean_line(text: str, what: str, low: int, high: int) -> str # one line, white space joined
def clean_tags(text: str) -> list[str]                           # commas; lower case; no doubles
def valid_id(text: str) -> bool
def make_id(name: str, taken: set[str], issue: int) -> str
def check_info(info: dict) -> None                               # raises PackError
def name_tree(pack: dict) -> dict     # {"library": [...], "chains": [...], "scheduled": [...]}
def facts(pack: dict) -> dict         # counts, map_ids, game_modes, needs_advanced, export_format
def dump(value) -> bytes              # UTF-8, 2 spaces, sorted keys, LF, a final line break
```

  In `name_tree` a macro is its name, a folder `["f", name, [...]]`, a chain `["c", name, [...]]`; empty
  sections are left out. `info.json` has exactly the design's fields; `submitter` is
  `{"id": 1, "name": "x"}`; dates are `2026-12-25T13:32:31Z`.

- [ ] **Step 1: Write the failing tests.**

```python
eq(make_id("Dragon's End: fast run", set(), 7), "dragons-end-fast-run")
eq(make_id("Équipe Métá!", set(), 7), "equipe-meta")
eq(make_id("团队", set(), 7), "pack-7")
eq(make_id("My run v2", set(), 7), "my-run-v2-pack")       # an id never ends in -v and a number
eq(make_id("Con", set(), 7), "con-pack")                   # and aux, nul, prn, com1, lpt9
eq(make_id("Raids", {"raids", "raids-2"}, 7), "raids-3")
assert len(make_id("a" * 60, {"a" * 60}, 7)) == 60         # cut, so that "-2" fits
for bad in ("ab", "A-b", "-ab", "ab-", "a--b", "x-v2", "../x", "nul", "a" * 61): assert not valid_id(bad)
raises(clean_line, "a", "name", 3, 60); raises(clean_line, "ab\u202ecd", "name", 3, 60)  # hidden characters
eq(clean_line("  a \n b ", "name", 3, 60), "a b")
eq(clean_tags("Meta, meta ,Jade Sea,"), ["meta", "jade sea"]); raises(clean_tags, ",".join("abcdefghijklmnop"))
# check_info: a good one passes; each of these is refused: an extra field, a missing one, version 0,
# version True, type "nope", a date without Z, tags as text, submitter id "1", an id valid_id refuses.
eq(name_tree(SAMPLE)["chains"], [["f", "Test", [["c", "Meta", ["Formup", "Boss"]]]]])
eq(facts(SAMPLE), {"folders": 1, "chains": 1, "macros": 2, "map_ids": [1422], "game_modes": [],
                   "needs_advanced": False, "export_format": 2})
```

- [ ] **Step 2: Run** `py -m unittest discover -s tests`. Expected: import error.
- [ ] **Step 3: Implement.** Hidden characters: Unicode categories Cc, Cf, Cs, Co. `facts`: map ids and
  game modes of all items together, sorted; `needs_advanced` when an item has `cooldown_sec` over 0.
- [ ] **Step 4: Run the tests.** Expected: OK.
- [ ] **Step 5: Commit** "Add the pack rules".

### Task 3: What a reviewer reads (`contents.py`)

**Files:** Create `scripts/contents.py`, `tests/test_contents.py`

**Interfaces:**
- Consumes: `packlib`.
- Produces: `md_code(text) -> str` (inline code), `md_block(text) -> str` (a fence longer than any run of
  backticks in it), `contents_md(info, pack) -> str`, and
  `points(pack, checked: list[dict]) -> list[dict]`: PackCheck's points and these kinds, each
  `{"kind", "where", "text"}`: `note`, `web`, `account`, `command`, `broadcast`, `hidden`.

- [ ] **Step 1: Write the failing tests.**

```python
eq(md_code("a`b\n@me"), "``a`b @me``")
assert md_block("x\n````\ny").startswith("`````")
kinds = lambda message, **line: [p["kind"] for p in points(pack_with(message, **line), [])]
eq(kinds("see https://x.y"), ["web"]); eq(kinds("discord.gg/abc"), ["web"]); eq(kinds("www.x"), ["web"])
eq(kinds("ask Some Name.1234"), ["account"]); eq(kinds("1.1234"), [])
eq(kinds("/dance"), ["command"]); eq(kinds("  /w Some Name hi"), ["command"]); eq(kinds("and/or"), [])
eq(kinds("Stack", channel="squad", squad_broadcast=True), ["broadcast"])
eq(kinds("a\u202eb"), ["hidden"])                          # shown as <U+202E> in contents.md
eq(kinds("Stack on tag. Go!"), [])
# notes of macros and chains give "note"; names and notes are searched for web and account too
# contents_md: every folder, chain, macro, message ("[Squad broadcast] ..."), whisper name, map id and
# note is in it, in the pack's order, and all of it inside md_block.
```

- [ ] **Step 2: Run the tests** (they fail), **Step 3: implement**, **Step 4: run them** (OK). The
  patterns use no nested repeats, so a crafted message can't make them slow: a test runs all of them
  on 100,000 characters of `a.` in under a second.
- [ ] **Step 5: Commit** "Write a pack's contents and the reviewer's points".

### Task 4: The forms (`forms.py`)

**Files:** Create `.github/ISSUE_TEMPLATE/share-a-pack.yml`, `report-a-pack.yml`, `config.yml`,
`scripts/forms.py`, `tests/test_forms.py`

**Interfaces:**
- Produces: `parse(body: str, labels: list[str]) -> dict[str, str]` and `share_fields(body) -> dict` with
  `name, description, type, language, tags, author, machine_translated, update_of, file_url`, both
  raising `PackError`.

- [ ] **Step 1: The forms.** `share-a-pack.yml`: title `[PACK] `, label `pack`; ids and labels in this
  order: `name` "Pack name" (input), `description` "What is it for?" (input), `type` "Type"
  (dropdown, the labels of `TYPES`), `language` "Language" (dropdown), `tags` "Tags" (input,
  optional), `author` "Name to credit" (input), `update_of` "New version of a pack" (input,
  optional), `file` "The pack's file" (`type: upload`, `validations: {required: true, accept: ".json"}`),
  `translated` "Translation" (checkbox, optional), `rules` "Before you send it" (three required ticks,
  the design's texts). A `markdown` part at the top says that the file is public at once and how to
  export a folder. `report-a-pack.yml`: title `[REPORT] `, label `report`, `pack` "Pack" (input, id or
  name), `what` "What's wrong?" (textarea). `config.yml`: `blank_issues_enabled: false` and a contact
  link to the addon's repository for problems with the addon.
- [ ] **Step 2: Check them:** `py -m check_jsonschema --builtin-schema vendor.github-issue-forms <file>`.
  If it doesn't know `upload` yet (the element is a public preview), say so in the PR and look at the
  form on GitHub instead.
- [ ] **Step 3: Write the failing tests** with `tests/samples/issue_share.md` (the body GitHub makes:
  `### Label`, a blank line, the value; `_No response_` for an empty one).

```python
eq(share_fields(GOOD)["type"], "metas"); eq(share_fields(GOOD)["update_of"], "")
eq(share_fields(GOOD)["file_url"], "https://github.com/user-attachments/files/123/end.json")
for bad in (no_file, two_files, file_on_other_host, http_file, unknown_type, heading_twice,
            heading_missing, tick_missing): raises(share_fields, bad)
eq(share_fields(GOOD_WITH_CRLF), share_fields(GOOD))
```

- [ ] **Step 4: Implement:** every label exactly once and in order, or "Please use the form".
  The file's address must match
  `https://github\.com/user-attachments/files/[0-9]{1,20}/[A-Za-z0-9._%()+-]{1,200}` as a whole.
- [ ] **Step 5: Run the tests** (OK). **Commit** "Add the forms".

### Task 5: Read a submission, without any right to write

**Files:** Create `scripts/github_api.py`, `scripts/submission.py` (`read`), `tests/fake_api.py`,
`tests/test_submission_read.py`

**Interfaces:**
- Produces:

```python
class ApiError(Exception): status: int
class Api:                                      # token from GITHUB_TOKEN, paths under /repos/<repo>/
    def get(self, path: str, **query): ...
    def get_all(self, path: str, **query) -> list: ...            # every page, 100 a page
    def send(self, method: str, path: str, body: dict | None): ...
def download(url: str, limit: int) -> bytes
def read(api, issue: int, exe: str, out: Path) -> None
```

  `read` writes `out/result.json`: `{"issue", "ok", "errors", "cleaned", "points", "fields"}`, and
  `out/pack.json` when it passed.

- [ ] **Step 1: Write the failing tests** with a fake API, a fake PackCheck (a Python script with the same
  exit codes) and a local HTTP server for `download`: a good issue gives `ok`; exit code 1 gives its
  errors; exit code 2 raises (the run fails, no "refused" comment); a form error gives `ok: false`; a
  file over the limit is refused after reading `limit + 1` bytes; a redirect to any host but
  `objects.githubusercontent.com` is refused, and so is `http`; names over 32 KB as
  `name_tree` in compact JSON are refused.
- [ ] **Step 2: Implement.** `download` sends no token, follows at most 2 redirects (checked
  2026-12-25: `github.com` answers 302 to `objects.githubusercontent.com`), and stops after 30 seconds.
  The issue's text comes from the API, not the event, so the last of several quick edits counts.
  PackCheck runs with a list of arguments, no shell, and a time limit of 60 seconds.
- [ ] **Step 3: Run the tests** (OK). **Commit** "Read and check a submission".

### Task 6: Answer it and open its pull request

**Files:** Modify `scripts/submission.py` (`apply`, `withdraw`); create
`.github/workflows/check-submission.yml`, `tests/test_submission_apply.py`

**Interfaces:**
- Consumes: `read`'s two files, as untrusted.
- Produces: branch `submission-<issue>` with one commit holding `packs/<id>/pack.json`, `info.json` and
  `contents.md`; a pull request "Pack: <name>"; the status `pack-check` on its head; one comment that
  starts with `<!-- pack-check -->` and is edited, never repeated.
  `set_status(api, sha, context, state, text)`, used by task 7.

- [ ] **Step 1: The workflow.**

```yaml
name: Check a submission
on:
  issues: {types: [opened, edited, reopened, closed]}
  workflow_dispatch: {inputs: {issue: {description: Issue number, required: true, type: number}}}
permissions: {}
concurrency: {group: "submission-${{ github.event.issue.number || inputs.issue }}", cancel-in-progress: false}
jobs:
  read:      # windows-2022, 15 minutes; only an open issue with the label "pack"
    permissions: {contents: read, issues: read}
  apply:     # ubuntu-latest, needs read
    permissions: {contents: write, pull-requests: write, issues: write, statuses: write}
  withdraw:  # ubuntu-latest, only for "closed"
    permissions: {contents: write, pull-requests: write, issues: read}
```

- [ ] **Step 2: Write the failing tests** (fake API that keeps branches, trees, statuses and comments).
  - New pack: id from the name, version 1, submitter from the issue, `official` false, both dates the
    issue's `created_at`; the status is `success`, or `failure` with the errors in the comment and no
    pull request.
  - The same submission again: no new commit. A changed one: one new commit on today's `main`.
  - It was good and is bad now: `failure` on the pull request's head; the branch stays.
  - `update_of`: the same account gives version + 1, keeps `added`, `official` and the id; another
    account is refused; the owner may; an unknown or a retired id is refused.
  - Ids in `packs/` and `retired.json` are taken. Another open submission with the same name isn't
    looked at: both add the same folder, so GitHub shows a conflict for the second once the first is
    merged, and checking it again gives it `-2`.
  - A closed issue: nothing, except `withdraw`: it closes the pull request and deletes the branch,
    unless it's merged.
  - `result.json` changed by hand: an extra field, `ok: true` without a pack, a pack of 2 MB, a pack that
    isn't an export, another issue's number: `apply` fails without writing.
  - The comment and the pull request hold a name like `` `@everyone` <b> `` only as code.
- [ ] **Step 3: Implement** with the git data API (blobs in one tree, one commit), so nothing from the
  submission is ever a file name or an argument. The pull request's text: a link to the issue without
  "closes" (publishing closes it), the points by kind, then the contents, cut at 60,000 characters with
  a link to `contents.md`. After opening it: `reviewer-check` as `pending`, "Waiting for an approval".
- [ ] **Step 4: Run the tests** (OK) and check the workflow's schema. **Commit** "Open a pull request
  for a checked pack".

### Task 7: The reviewer check

**Files:** Create `scripts/approval.py`, `.github/workflows/review-check.yml`, `tests/test_approval.py`

**Interfaces:**
- Produces: `approved(api, number: int) -> tuple[bool, str]` (and why), used by task 8; the command
  `approval.py status <number>`, which posts `reviewer-check`.

- [ ] **Step 1: Write the failing tests** for `approved`: the owner approved: yes, also their own pack; a
  helper (permission `write` or more) who isn't the submitter: yes; the submitter as helper: no; a bot:
  no; somebody without write access: no; an approval of an older commit, or dismissed, or followed by
  the same person's "changes requested": no; a pull request the owner opened and merged: yes; one the
  owner opened and a helper merged without an approval: no; a base other than `main`, or a head in
  another repository: no.
- [ ] **Step 2: Implement.** The submitter is the author of the issue in the branch name
  `submission-<n>`, by id; other branches have none. Permission:
  `collaborators/<name>/permission`.
- [ ] **Step 3: The workflow:** `pull_request_review` (submitted, edited, dismissed) and by hand with a
  number; permissions `contents: read, issues: read, pull-requests: read, statuses: write`. The checkout
  takes `main`, not the pull request.
- [ ] **Step 4: Run the tests** (OK). **Commit** "Check who approved a pack".

### Task 8: Publish

**Files:** Create `scripts/publish.py`, `.github/workflows/publish.yml`, `tests/test_publish.py`

**Interfaces:**
- Consumes: `approved`, `packlib`, `contents_md`, the `pack-check` action.
- Produces: releases `<id>-v<version>` titled "<name> (version <n>)" with the file `<id>.json`,
  byte-identical to `packs/<id>/pack.json`, never marked "latest".

- [ ] **Step 1: The workflow:** on `push` to `main` (paths `packs/**`, `site/**`, `scripts/**`), daily at
  04:17 UTC, by hand; `concurrency: {group: publish, cancel-in-progress: false}`. Every job checks out
  `github.sha`.
  - `plan` (ubuntu, `contents: read`): the packs on `main` without their release, and the retired ids
    that still have one.
  - `verify` (windows, `contents: read, pull-requests: read, issues: read`; only if there are some).
  - `release` (ubuntu, `contents: write, issues: write`).
  - `site` (ubuntu, `contents: read, pages: write, id-token: write`, environment `github-pages`), also
    when `verify` found nothing to do or refused a pack (task 9).
- [ ] **Step 2: Write the failing tests.** `verify` refuses a pack, with the reason, when: `info.json`
  isn't valid or its id isn't the folder's name; the id is retired; the version doesn't follow the
  newest release (or 1); PackCheck refuses it or gives other bytes; `contents.md` isn't what
  `contents_md` writes; its newest commit's pull request (`commits/<sha>/pulls`) isn't merged or
  `approved` says no; `info.json`'s submitter isn't the issue's author (for a branch `submission-<n>`).
  `release` takes only ids and versions from `verify` and reads the rest from `main`; makes the release;
  comments the website link and closes the issue; opens one issue `[PUBLISHING] <id> v<n>` per refused
  version with `@Marthisdil`, not a second one the next day; deletes the releases and tags of retired
  ids; run twice, it does nothing the second time.
- [ ] **Step 3: Implement.** Releases with `gh release create <tag> <file> --target <sha>
  --latest=false --notes-file <file>` as an argument list, no shell.
- [ ] **Step 4: Run the tests** (OK). **Commit** "Publish approved packs".

### Task 9: The two lists

**Files:** Create `scripts/build_site.py`, `tests/test_build_site.py`

**Interfaces:**
- Produces `_site/` with `site/`'s files, `packs.json`, `ratings.json` and `packs/<id>.json` (a copy, for
  the website to show):

```json
{"format": 1, "updated": "2026-12-25T14:10:00Z", "packs": [{
  "id": "end-of-dragons", "name": "End of Dragons", "description": "...", "type": "metas",
  "language": "en", "tags": ["meta"], "author": "Chat Messages", "version": 1,
  "added": "2026-12-25T14:00:00Z", "updated": "2026-12-25T14:00:00Z",
  "official": true, "machine_translated": false,
  "size": 41234, "sha256": "<64 hex>", "export_format": 2, "needs_advanced": false,
  "game_modes": [], "maps": [{"id": 1422, "name": "Dragon's End"}],
  "folders": 1, "chains": 7, "macros": 37, "tree": {"chains": [["f", "End of Dragons", []]]}}]}
```

```json
{"format": 1, "updated": "2026-12-25T14:10:00Z", "packs": {"end-of-dragons": {"downloads": 142}}}
```

- [ ] **Step 1: Write the failing tests.** The submitter's account number is nowhere in the output.
  Only packs whose current version has its release are listed. A release file whose `digest` or size
  isn't the one on `main` leaves the pack out, and the script exits with 3 **after** writing everything
  else. Downloads add up over all versions (`<id>-v<n>` exactly, so `raids-2` never counts for
  `raids`). Map names come from `https://api.guildwars2.com/v2/maps?lang=en&ids=...` (200 ids a call);
  when that fails, from the website's present `packs.json`; else the name is `""`. Over 4 MB it fails and
  writes nothing. Packs are sorted by id, and the JSON is compact UTF-8.
- [ ] **Step 2: Implement.** In `publish.yml` the `site` job deploys first and fails on exit code 3
  afterwards, so players get the rest and the owner a mail.
- [ ] **Step 3: Run the tests** (OK). **Commit** "Make the pack list".

### Task 10: The website

**Files:** Create `site/index.html`, `site/app.js`, `site/search.js`, `site/style.css`,
`tests/site/search.test.mjs`

**Interfaces:**
- Consumes: `packs.json`, `ratings.json`, `packs/<id>.json` from its own address.
- Produces: `search.js` with `fold(text)`, `matches(pack, query, filters) -> {hit, why}` and
  `sort(packs, ratings, how)`; addresses `#pack=<id>` that open one pack (linked from the issue comment).

- [ ] **Step 1: Write the failing tests** (run in CI): every word must be found, in any order and
  anywhere (name, description, author, tags, type's label, map names, folder, chain and macro names);
  "metá" finds "Meta"; `why` names what matched when it isn't the pack's name (`macro "Soo-Won"`);
  filters for type and language; sorting by downloads (ties by name), newest, A-Z; an unknown type
  counts as Other; a pack without downloads counts as 0.
- [ ] **Step 2: Build the page** after the window's sketch in the design: search box, type, language,
  sorting, list, and one pack with its details, all its messages, **Download** (the release file) and
  **Report a problem** (the form with `template=report-a-pack.yml&pack=<id>`). How to import a downloaded
  file is said next to the button. Works from 360 pixels wide, by keyboard, light and dark.
  `Content-Security-Policy` in a `meta` tag: `default-src 'none'; script-src 'self'; style-src 'self';
  connect-src 'self'; img-src 'self'; base-uri 'none'; form-action 'none'`. No `innerHTML`: a test
  searches `site/` for it.
  The footer has ArenaNet's notice, copied from the addon's README.
- [ ] **Step 3: Look at it.** `py scripts/build_site.py --local tests/samples/packs`, then
  `py -m http.server 8123 --directory _site` and the app's Browser pane: search, filters, a pack named
  `<img src=x onerror=alert(1)>` shown as text, phone width, dark.
- [ ] **Step 4: Commit** "Add the website".

### Task 11: Taking a pack down

**Files:** Create `scripts/take_down.py`, `.github/workflows/take-down.yml`, `tests/test_take_down.py`

- [ ] **Step 1: Write the failing tests:** an unknown id is refused; a pull request from
  `take-down-<id>` deletes `packs/<id>/` and adds the id with today's date to `packs/retired.json`;
  `pack-check` is set to `success` on it. (Publishing then deletes the releases: task 8.)
- [ ] **Step 2: Implement,** with a workflow by hand (input: the id, checked with `valid_id`). README says
  how an author asks for it, REVIEWING how it's done.
- [ ] **Step 3: Run the tests** (OK). **Commit** "Take a pack down".

### Task 12: Try it for real

**Files:** Modify what the tries show; `REVIEWING.md`

Each line is one try; note the result in the pull request. The owner sends the issues, since they're
public; the session says exactly what to fill in.

- [ ] **Step 1: A good pack** (two macros, name "Library test"): comment, pull request, `pack-check`
  green, `reviewer-check` waiting. This run makes both names known to GitHub.
- [ ] **Step 2: The owner protects `main`** (setup step 5, with the extra tick), adding both checks.
- [ ] **Step 3: Approve and merge it.** Expected: `reviewer-check` turns green, the release, the website
  with the pack, the comment and the closed issue, within about 5 minutes. Import the downloaded file in
  the game: the preview shows no warning.
- [ ] **Step 4: Broken packs:** a `.json` that isn't an export, a line over 199, a library file, a
  written-out whisper name. Expected: a comment saying what to do, no pull request; editing the issue to
  a good file goes on as in step 1.
- [ ] **Step 5: Hostile ones:** the name `` `; rm -rf / # @Marthisdil <b>x</b> ``, a description with
  `$(whoami)` and `${{ github.token }}`, a file address from another site typed into the form's text.
  Expected: shown as plain text or refused, nobody pinged, nothing run.
- [ ] **Step 6: A new version** from the same account: version 2, the old approval gone after an edit,
  downloads added up. **Then take the pack down:** gone from the website, no release left, its id in
  `retired.json`.
- [ ] **Step 7:** What can't be tried without a second account (a helper approving their own pack, another
  account updating a pack) is only covered by tests: say so in the pull request.
- [ ] **Step 8: Check the design's list** ("Checks", the packs repository's line) against the tests.

### Task 13: Our 48 packs, then open it

**Files:** Create `scripts/import_official.py`, `tests/test_import_official.py`, `packs/<id>/` (48)

**Interfaces:**
- Consumes: the addon repository's `packs/<lang>/*.json` and `PackCheck.exe`.
- Produces: `import_official.py <folder> --exe <PackCheck.exe>`; ids `end-of-dragons` and
  `end-of-dragons-de`; `official` true, `machine_translated` true but for English, type `metas`, author
  "Chat Messages", submitter the owner. Run again with a changed file it raises the version, and
  leaves unchanged packs alone.

- [ ] **Step 1: Tests** for the ids, the version rule and "nothing changed, nothing written". Names are the
  packs' folder names; descriptions and tags are in a table in the script, written by hand for the 12
  packs and the same in every language (English), with the event and map names as tags.
- [ ] **Step 2: Run it,** then `PackCheck.exe official packs`. Expected: no problems.
- [ ] **Step 3: The pull request** (the owner's, merged by the owner). Expected: 48 releases, 48 packs on
  the website, `packs.json` under 150 KB (the names alone are 48 KB), every search in the design's examples finds what it should
  ("soo-won", "dragon's end", "jade sea").
- [ ] **Step 4: Tell the addon's session** that task 5 of its plan can start.

---

## Start message for the packs repository's session

Paste this into a new session on Opus in `C:\Dropbox\~ Github\GW2_Chat_Messages_Macro_Packs`:

```text
Build the macro pack library in this repository. The plan is
"C:\Dropbox\~ Github\GW2_Chat_Messages\docs\superpowers\plans\2026-12-25-macro-pack-library-repo.md"
and the design is the section "Macro pack library" in
"C:\Dropbox\~ Github\GW2_Chat_Messages\docs\design.md". Read both, and that repository's CLAUDE.md for
how I work (branches and pull requests, never push to main, I merge). Change nothing in that
repository. Setup steps 1 to 4 are done. Start with task 1. PackCheck may not be merged there yet: do
tasks 2 to 4 first in that case, and tell me when you need its commit. Stop and ask before anything
that's public beyond pull requests in this repository.
```
