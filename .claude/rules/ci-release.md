---
paths:
  - ".github/workflows/**"
  - "tools/{virustotal_scan,release_notes}.ps1"
  - "docs/virustotal.md"
---

# CI and releases

- `.github/workflows/build.yml`: CI builds Debug and Release, checks the `GetAddonDef` export,
  and uploads the DLL.
- `.github/workflows/release.yml`: on a pushed version tag (on `main`, matching `Version.h`)
  builds Release, runs the tests, scans the DLL on VirusTotal (`tools/virustotal_scan.ps1`,
  secret `VT_API_KEY`) and publishes the GitHub release (changelog section from
  `tools/release_notes.ps1`, SHA-256, scan link, build stamp). Too many engines flagging it
  (variable `VT_MAX_FLAGS`, default 3) or an unfinished scan holds it as a draft. Setup and reuse
  in other projects: `docs/virustotal.md`. `virustotal_scan.ps1` stays self-contained (no
  project paths) so it can be copied as it is.
