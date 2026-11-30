# 0030: QGPUI tells its users about a new version

- Status: accepted
- Date: 2026-11-30

## Context

Before this change, a user found out about a new QGPUI only by visiting the releases page. New
recipes and fixes come out often, and each release ships a new catalog inside the installer
([decision 0023](0023-no-catalog-release-asset.md)), so an old copy of QGPUI also shows an old game
list.

The author's other apps already do this with the `update-check` module of
[personal-ai-shared](https://github.com/RangelReale/personal-ai-shared). It reads an `update.json`
manifest attached to each GitHub release, has no UI of its own, and never downloads or installs
anything. The module needs Qt 6.10, so QGPUI moved from Qt 6.8.3 to 6.10.3 first.

## Decision

- QGPUI links `shared::update_check` from personal-ai-shared, fetched by CMake's FetchContent at a
  release tag (`v0.2.0`), and builds only that module.
- `UpdateNotifier` checks
  `https://github.com/RangelReale/qgpui/releases/latest/download/update.json` 10 seconds after
  start-up, then every 6 hours while QGPUI runs. The module allows at most one automatic check a
  day. File > Check for Updates (in the QGPUI menu on a Mac) checks at once and always answers,
  including "QGPUI is the latest version" and errors. An automatic check is silent unless it finds
  a newer version.
- A newer version opens a notice that does not block the window: Download (the installer or the
  disk image for this platform, or the release page), Skip This Version, or Later. Show Details
  holds the release notes.
- File > Settings has a "Check for a new version of QGPUI once a day" box, on by default. The
  setting, the last check and a skipped version are in QSettings under `updates/`.
- The release workflow attaches `update.json`, with the same format as personal-ai-rules'
  `release-publish.yml`, which QGPUI's own release workflow does not use. Its downloads are
  `windows-x86_64` (the installer) and `macos` (the disk image).
- `QGPUI_UPDATE_URL` points the check at another manifest URL or file, for testing.

## Consequences

- QGPUI makes one request to GitHub a day at most, with a `User-Agent` of `qgpui/<version>` and
  nothing else about the user.
- Copies released before this change never check, so users of 1.5.0 and older must update by
  hand once.
- A release must keep the file names `qgpui-<version>-setup.exe` and `qgpui-<version>-macos.dmg`.
  The publish step fails if either file is missing.
- A build needs network access to GitHub the first time it configures, to fetch personal-ai-shared.
  `-DFETCHCONTENT_SOURCE_DIR_PERSONAL_AI_SHARED=<folder>` uses a local checkout instead.
