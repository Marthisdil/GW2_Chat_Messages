# VirusTotal scan of every release

Every release's DLL is uploaded to [VirusTotal](https://www.virustotal.com), which checks it
with about 70 antivirus engines. The GitHub release's text gets the DLL's SHA-256 and a link to
the report, so anyone can check the file they download. It runs by itself in the release
workflow; this page says how to set it up (once), how it decides, and how to reuse it in
another project.

## The pieces

| File | What it does |
|---|---|
| `tools/virustotal_scan.ps1` | Uploads files, waits for the scan, writes a Markdown table (for release notes) and a JSON summary. Self-contained: copy it into any project as it is. Windows PowerShell 5.1 or PowerShell 7 (Windows, Linux, macOS). |
| `.github/workflows/release.yml` | On a version tag: builds, runs the tests, scans, and publishes the GitHub release with the changelog section, the scan table and the build stamp. |
| `tools/release_notes.ps1` | Takes that version's section out of `CHANGELOG.md` for the release text. |

## Setting it up (once per GitHub account and repository)

### 1. A VirusTotal account and API key

1. Go to https://www.virustotal.com and click **Sign up** (top right). A free **Community**
   account is all this needs. Use any email you like; confirm it from the email they send.
2. Sign in, click your name or avatar (top right) and choose **API key**. The page shows your
   personal key (a 64-character hex string) with a copy button.
3. Keep the key private: anyone who has it can use your account's quota. Don't paste it into
   chat, an issue, a commit or a file in the repository. If it ever leaks, the same page lets you
   reset it (and then update the GitHub secret below).

One key is enough for all your projects: the limits below are per account, not per project.

### 2. The key as a GitHub Actions secret

In the repository on GitHub: **Settings > Secrets and variables > Actions > Secrets > New
repository secret**:

- **Name:** `VT_API_KEY`
- **Secret:** the key from step 1.

Or from a terminal in the repository (it asks for the value, so it never lands in your shell
history):

```powershell
gh secret set VT_API_KEY
```

GitHub never shows a secret again after it's saved, and hides it in the workflow logs. The
release workflow stops at its first step, before building, if the secret is missing.

To use the same key in several repositories without adding it to each, save it as an
**organization** secret instead (only for repositories under an organization), or simply repeat
this step per repository.

### 3. Optional: how many engines may flag it

**Settings > Secrets and variables > Actions > Variables > New repository variable**:
`VT_MAX_FLAGS`, a number (default **3**). If more engines than that call the DLL malicious or
suspicious, the release is saved as a **draft** for you to look at (below).

### 4. Try the key locally (optional)

```powershell
$env:VT_API_KEY = Read-Host "VirusTotal API key"
powershell -NoProfile -ExecutionPolicy Bypass -File tools\virustotal_scan.ps1 -Path build\Release\GW2_Chat_Messages.dll
```

This uploads the file, so the file becomes visible on VirusTotal (see "What gets shared"): use
a build you're happy to share. `Remove-Item Env:VT_API_KEY` afterwards.

## How a release runs

1. Prepare the release as before: `tools\set_version.ps1 -Channel Dev`, commit `src/Version.h`
   and `CHANGELOG.md` in a PR, merge it. In this project, a Rel release PR also checks the
   Raidcore listing (`CLAUDE.md`, "Raidcore listing").
2. Tag the merged commit with the version's numbers and push the tag:

   ```powershell
   git tag 2026.11.21.1412 <sha on main>
   git push origin 2026.11.21.1412
   ```

3. The **Release** workflow (Actions tab) then:
   - checks the tag is a release tag, matches `CHATMSG_VER_TAG` in `src/Version.h`, and is on
     `main`, and that the `VT_API_KEY` secret is set;
   - builds Release, checks the `GetAddonDef` export and runs the unit tests;
   - takes the version's section from `CHANGELOG.md` (it stops if there's none);
   - uploads the DLL to VirusTotal and waits for the result (usually 1 to 5 minutes; at most 20);
   - publishes the GitHub release: title = the version text (`2026.11.21.1412`), the DLL
     attached, a pre-release for Dev and Beta, a normal release for Rel. Its text is the
     changelog section, then the scan table (file, SHA-256, "0 of 70 engines flagged it" linked
     to the report, and any engine that flagged it), then the build stamp.
4. Nexus' updater sees the new release.

A **published** release is never changed: players already have its DLL, and a rebuild would
be a different file (the build stamp's time changes its SHA-256). A fix needs a new version.
Only a **draft** (one held for review, below) can be re-run: its DLL and text are replaced, and
it's published if the new scan is clean. To re-run for a tag that's already pushed: Actions >
**Release** > **Run workflow** > enter the tag.

## A test release

To check the scan and the release text without releasing a version: Actions > **Release** >
**Run workflow**, **Use workflow from: main**, leave the tag empty, tick **test**, **Run
workflow**. It builds `main` as it is, tags it `test-<short sha>`, takes the notes from
`[Unreleased]`, and publishes a pre-release titled "TEST ..., to be deleted" with a warning at
the top. `CHANGELOG.md` and the version aren't touched, and Nexus ignores the tag (it isn't
numbers only). Delete it afterwards, tag included:

```powershell
gh release delete test-<short sha> --cleanup-tag --yes
```

The DLL stays on VirusTotal (uploads can't be taken back), which is fine for a build of public
code.

## When it's held as a draft

The release is saved as a **draft** (not visible to players, not offered by Nexus) and the
workflow run fails with the reason when:

- more engines than `VT_MAX_FLAGS` flagged the DLL, or
- the scan didn't finish in 20 minutes.

Then:

1. Open the draft (Releases page, or the link in the run) and follow its VirusTotal link.
2. Look at which engines flagged it and what they call it. A few generic or "heuristic"
   detections (names like `Generic`, `ML`, `Heur`, `Suspicious`, `Malicious (score: ...)`) are
   common false positives for unsigned DLLs that hook a game's window or send keys; a detection
   from many well-known engines, or a named malware family, isn't. When in doubt, don't publish:
   build again from a clean checkout and compare.
3. If it's a false positive: **Edit** the draft and click **Publish release**. You can also
   report the false positive to that engine's vendor (each has its own form or address;
   VirusTotal's documentation keeps a list of vendors' false-positive contacts), then click
   **Reanalyze** on the report a few days later.
4. If the scan only timed out: open the link later; once the report is there, publish the draft
   (or re-run the workflow for the tag, which rebuilds and scans again).

## When a published release is flagged

Up to `VT_MAX_FLAGS` engines may flag a DLL and it's still published. Look at the report as in step 2
above, then:

1. Decide whether it stays a full release. Marking it as a pre-release takes it away from players who
   don't allow pre-releases, and can be undone. Whoever has updated keeps it.
2. If it stays, add a note under the flagged engine in the release text: what the result means, and that
   it's *likely* a false positive (never that it's proven to be one). Only the text changes, never the DLL.
3. Report the published DLL to the engine's vendor. Microsoft's form is
   https://www.microsoft.com/en-us/wdsi/filesubmission (**Software developer**, then **Incorrectly
   detected as malware/malicious**). Its engine is Windows Defender's, so a flag there can mean that
   players' PCs block or remove the DLL.
4. When the vendor has answered, click **Reanalyze** on the report and update the note.

Past flags are listed below.

## Past flags

### 2027.01.02.1817: Microsoft, `Trojan:Win32/Wacatac.B!ml` (waiting for Microsoft's answer)

- **Flag:** 1 of 70 engines, at the release on 2027-01-02. DLL SHA-256
  `30efd00896a9b291bfd5e50e7fcf019f6d69a90785bae8aeb2e55d9be0305e5c`. It's the same detection as for
  the release before it (2027.01.01.0000, below), which Microsoft cleared.
- **What I did:** kept it a full release, and reported the file to Microsoft (submission
  `81de0d3b-42a6-429d-aa63-2a01ba4d0ffe`, submitted 2027-01-02).
- **Outcome:** none yet. When Microsoft answers: **Reanalyze** on the report, then update the
  release note and this entry.

### 2027.01.01.0000: Microsoft, `Trojan:Win32/Wacatac.B!ml` (cleared: false positive)

- **Flag:** 1 of 63 engines, at the release on 2027-01-01. DLL SHA-256
  `1dac640706c0f31606f3ded6769a09bdc41c4026a25c628286f865a9dbb4a57f`. The release before it
  (2026.12.31.0551) had 0, and only `src/Ui.cpp` (the Ctrl+Z crash fix) and `src/Version.h` differ
  in the addon's code.
- **What I did:** kept it a full release with a note in the release text, and reported the file to
  Microsoft (submission `71065140-2f44-4513-a685-480900d3e258`, submitted 2027-01-01 UTC).
- **Outcome:** answered the same day, with the same text as for 2026.12.26.0130 (below): the file
  doesn't meet their criteria for malware or potentially unwanted applications, and the detection
  has been removed. **Reanalyze** on VirusTotal the same day: 0 of 64 engines. The release note was
  updated on 2027-01-01; the DLL wasn't changed.

### 2026.12.26.0130: Microsoft, `Trojan:Win32/Wacatac.B!ml` (cleared: false positive)

- **Flag:** 1 of 70 engines, at the release on 2026-12-26. DLL SHA-256
  `7ad6ca76bf077c7a8e253c2d5d84e2b76118716d219b8bafa0d7cd7c4c54775a`. The five releases before it
  had 0.
- **What I did:** kept it a full release with a note in the release text, and reported the file to
  Microsoft (submission `0a331578-168e-4e17-94ee-e52024c0c912`, submitted 2026-12-26 05:01 UTC,
  as "Incorrectly detected").
- **Outcome:** answered the same day: **Not malware**, detection removed. The release note was
  updated on 2026-12-26; the DLL wasn't changed.

Microsoft's answer (status "Completed"):

> At this time, the submitted files do not meet our criteria for malware or potentially unwanted
> applications. The detection has been removed. Please follow the steps below to clear cached
> detections and obtain the latest malware definitions.

Its page after a rescan (cloud and client: no malware detected, client definitions 1.467.180.0):

![Microsoft's rescan of gw2_chat_messages.dll: final determination "Not malware"](reference/microsoft-2026.12.26.0130-answer.png)

## What gets shared

- The DLL is uploaded to VirusTotal: their community (and paying customers, who can download
  files) can see it. That's fine for a file you're publishing on GitHub anyway; never scan
  private files this way.
- The free (public) API allows **4 requests a minute** and **500 a day**. One release uses about
  5 to 20 requests (a lookup, the upload, a check every 20 seconds). The script waits between
  calls and backs off for a minute if VirusTotal says it's too busy.
- VirusTotal's terms: the public API must not be used in commercial products or services. A
  free, open-source addon is fine; a paid product needs their premium API.

## Reusing it in another project

1. Copy `tools/virustotal_scan.ps1` into the project's `tools/` (no changes needed).
2. Add the `VT_API_KEY` secret to that repository (step 2 above; the same key works).
3. In that project's release workflow, after the build:

   ```yaml
   - name: VirusTotal scan
     shell: pwsh
     env:
       VT_API_KEY: ${{ secrets.VT_API_KEY }}
     run: |
       ./tools/virustotal_scan.ps1 -Path path/to/file.dll, path/to/other.exe -MarkdownOut vt.md -JsonOut vt.json
       if ($LASTEXITCODE -eq 1) { throw "VirusTotal scan failed" }
       exit 0
   ```

   then add `vt.md` to the release text (`gh release create ... --notes-file`). `vt.json` has
   per file: `Name`, `Sha256`, `Link`, `Status` (`completed` or `timeout`), `Malicious`,
   `Suspicious`, `Undetected`, `Harmless`, `Engines`, and `Flagged` (the engines that flagged
   it), for the workflow to decide whether to hold the release. This repository's
   `.github/workflows/release.yml` is a full example (the hold as a draft, pre-releases, re-runs).
4. Exit codes: `0` all scans finished, `2` a scan didn't finish in time, `1` an error (no key,
   a missing file, the API refused). A file over 32 MB needs VirusTotal's large-file upload,
   which the script doesn't do.
