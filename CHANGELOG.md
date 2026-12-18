# Changelog

All notable changes to QGPUI are documented in this file. The format is based on [Keep a Changelog](https://keepachangelog.com/en/1.1.0/), and QGPUI follows [Semantic Versioning](https://semver.org/spec/v2.0.0.html). A pull request does not edit this file. It adds a fragment to [changelog.d](changelog.d/README.md), and the release moves the fragments here. See [decision 0027](docs/decisions/0027-changelog-fragments.md).

## [Unreleased]

## [1.8.0] - 2026-12-18

### Added

- Install recipes for the 10 games QuestPorts added since the last release: 18 Wheeler VR, Black VR, Borderlands 2 VR Standalone, M64Plus Quest, Mareshine Quest (Super Mario Sunshine VR), Mario Kart Arcade GP VR, REDRIVER: VR Enhanced, SplatQuest, Surgeon Simulator VR and TimeSplitters: Future Perfect VR. Mario Kart Arcade GP VR and SplatQuest are built on your PC, so QGPUI points to their own build tools.

### Changed

- Gran Turismo 4 VR now installs GT4 Revisited, the port QuestPorts lists today. It takes a US, PAL, Japanese or Asian disc as .iso or .chd. The game dialog still links to the earlier GT4 Online VR and Spec II builds.
- Fate of the Galaxy VR no longer asks for the game data from your PC: the app downloads it by itself on the first start.

## [1.7.0] - 2026-11-30

### Added

- Mark games as favorites to install later: Game > Favorite (Ctrl+D), the cover's context menu or
  the star button in the game dialog. Favorites get a Favorite tag on their cover, and Favorites
  only shows just them. Combine it with Installed > Not on my headset to see what is left to install.

## [1.6.0] - 2026-11-30

### Added

- QGPUI tells you when a new version is out. It checks once a day and offers to download the new
  installer or disk image, or to skip that version. File > Check for Updates (QGPUI > Check for
  Updates on a Mac) checks right away, and File > Settings turns the daily check off.

### Changed

- QGPUI now uses Qt 6.10. On a Mac it needs macOS 13 or later; macOS 12 is no longer supported.

## [1.5.0] - 2026-11-30

### Added

- The Installed filter has a Ready to install choice. It shows the games that need your files, such
  as a PC game, when QGPUI finds all of them in your Steam, GOG or Epic library or your files folder.
  Games that need no files from you are left out.
- Install recipes for the 18 games QuestPorts added since the last release, among them Gran Turismo 4 VR, Jak and Daxter VR, Silent Hill 3 VR, Bully VR, Forza Horizon VR, Ridge Racer V VR, 0 A.D. VR, Warzone 2100 VR, Wario Land 4 VR, WarioWare: Twisted! VR, VTMB re:source and BioShock Infinite Quest. Every game in the catalog now has install steps in QGPUI; a few that you build or set up on the PC still point to the port's own installer.

## [1.4.0] - 2026-11-18

### Changed

- QGPUI always shows the catalog that came with it, so an update brings its new games straight
  away. File > Open Catalog is gone, and QGPUI no longer opens a catalog given on its command line
  or one placed in its data folder.

### Fixed

- After an update, QGPUI could keep showing an older catalog that it had opened before, and miss
  the games the new version added.

## [1.3.0] - 2026-11-18

### Added

- Install recipes for three new QuestPorts games: Futurama Quest, Silent Hill VR and Silent Scope VR.
  QGPUI installs each one and copies your own disc files to the headset.

## [1.2.0] - 2026-11-13

### Added

- QGPUI finds the PC games a port needs in the Epic Games Launcher's library too. The Store filter, the game dialog's store links and the recipes know Epic.
- The game dialog has an Uninstall button when the game is on the headset. It asks first, then removes the game with its saves and the files copied into its folders.

### Changed

- An install no longer waits at its last "do this in the headset" step. That step's text shows in the result banner instead.

### Fixed

- When the adb server stops while QGPUI runs, QGPUI starts it again. Before, the status bar showed "Starting adb..." until QGPUI was restarted.

## [1.1.0] - 2026-11-12

### Added

- The game dialog names the store that sells the original game, just above Install, with a link to its store page.

### Changed

- A release no longer has the catalog as a download of its own. The installer and the disk image still include one.

### Fixed

- Details opens the installation guide at the top. Before, it opened scrolled to the end.

## [1.0.0] - 2026-11-12

### Added

- The first release: browse the QuestPorts games as covers, sort and filter them, find the files each port needs in Steam, GOG and the files folder, and install and update games on a Meta Quest over USB or Wi-Fi.
- A Windows installer and a signed and notarized macOS disk image, each with a catalog.

[Unreleased]: https://github.com/RangelReale/qgpui/compare/v1.8.0...HEAD
[1.8.0]: https://github.com/RangelReale/qgpui/compare/v1.7.0...v1.8.0
[1.7.0]: https://github.com/RangelReale/qgpui/compare/v1.6.0...v1.7.0
[1.6.0]: https://github.com/RangelReale/qgpui/compare/v1.5.0...v1.6.0
[1.5.0]: https://github.com/RangelReale/qgpui/compare/v1.4.0...v1.5.0
[1.4.0]: https://github.com/RangelReale/qgpui/compare/v1.3.0...v1.4.0
[1.3.0]: https://github.com/RangelReale/qgpui/compare/v1.2.0...v1.3.0
[1.2.0]: https://github.com/RangelReale/qgpui/compare/v1.1.0...v1.2.0
[1.1.0]: https://github.com/RangelReale/qgpui/compare/v1.0.0...v1.1.0
[1.0.0]: https://github.com/RangelReale/qgpui/releases/tag/v1.0.0
