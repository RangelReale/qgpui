# QGPUI documentation

The documents are in three folders.

## [`research/`](research)

What was found out, with the evidence: notes on external systems and on measurements. They record what was true when written, with the date.

- [QuestPorts data sources](research/questports-data-sources.md): where QuestPorts keeps its game list and install requirements, and how to read them.
- [Install processes](research/install-processes.md): the 145 games sorted by where their data comes from and how it reaches the headset.
- [How a Quest answers adb](research/quest-adb-behaviour.md): grants, pushes into `Android/data`, packages, storage, identity and keeping the screen on, measured on a Quest 3.

## [`architecture/`](architecture)

How QGPUI is built now. These documents change with the code.

- [Overview](architecture/overview.md): the data flow and the libraries.
- [Install recipes](architecture/install-recipes.md): the recipe format.

## [`decisions/`](decisions)

Why QGPUI is built this way. One numbered record per decision, with its context and consequences. A record is not edited once accepted; a new record replaces it and says so, and only the old record's status line changes to point to the new one.

| # | Decision |
|---|---|
| [0001](decisions/0001-catalog-from-payload-and-recipes.md) | Build a catalog from the payload and hand-written recipes |
| [0002](decisions/0002-picking-the-apk-release.md) | Pick the newest release that has a matching asset |
| [0003](decisions/0003-pushes-into-android-data.md) | Push into Android/data with mkdir, chmod and single files |
| [0004](decisions/0004-headset-identity.md) | Identify a headset by its hardware serial |
| [0005](decisions/0005-works-without-a-headset.md) | QGPUI works without a headset |
| [0006](decisions/0006-update-detection.md) | Detect updates from install records, then from versions |
| [0007](decisions/0007-finding-pc-installs.md) | Find PC installs by ID, folder name, then content |
| [0008](decisions/0008-install-records-on-the-headset.md) | Keep install records on the headset (replaces the storage part of 0006) |
| [0009](decisions/0009-files-folder.md) | Look for the user's files in one files folder, by game slug |
| [0010](decisions/0010-game-dialog-first.md) | Every action on a game starts in its game dialog |
| [0011](decisions/0011-checking-for-updates.md) | Check the headset's games for updates on their own |
| [0012](decisions/0012-single-instance.md) | Run one QGPUI per user; a second start activates the first |
| [0013](decisions/0013-keeping-the-headset-awake.md) | Keep the headset awake during installs, when the user asks |
| [0014](decisions/0014-keep-awake-button.md) | A toolbar button keeps the headset awake on demand |
| [0015](decisions/0015-sharing-the-keep-awake-override.md) | Leave another app's keep-awake alone, and release on exit |
| [0016](decisions/0016-checking-the-catalog-again.md) | QGPUI checks the catalog's paths and names again when it reads them |
| [0017](decisions/0017-other-ways-to-install.md) | The game dialog links to the port's own installers |
| [0018](decisions/0018-the-name-qgpui.md) | The app is named QGPUI; files and settings use qgpui |
| [0019](decisions/0019-releases-and-the-installer.md) | Release from a version tag, with a catalog in the installer |
| [0020](decisions/0020-macos-build.md) | How QGPUI builds and ships on macOS |
| [0021](decisions/0021-stopping-the-adb-server.md) | QGPUI stops the adb server it started |
| [0022](decisions/0022-macos-release.md) | Release a notarized macOS disk image |
| [0023](decisions/0023-no-catalog-release-asset.md) | Releases do not publish the catalog as a file |
| [0024](decisions/0024-final-tell-steps-do-not-wait.md) | An install does not wait for its final tell steps |
| [0025](decisions/0025-epic-games-installs.md) | Find Epic installs from the launcher's manifests |
| [0026](decisions/0026-uninstalling-a-game.md) | Uninstalling a game |
| [0027](decisions/0027-changelog-fragments.md) | Changelog fragments and release notes |
| [0028](decisions/0028-custom-games.md) | Custom games in the repository |
| [0029](decisions/0029-only-the-shipped-catalog.md) | QGPUI reads only the catalog it shipped with |
| [0030](decisions/0030-checking-for-a-new-version.md) | QGPUI tells its users about a new version |
| [0031](decisions/0031-favorite-games.md) | Favorite games, kept on this PC |
