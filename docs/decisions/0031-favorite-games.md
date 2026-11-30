# 0031: Favorite games, kept on this PC

- Status: accepted
- Date: 2026-11-30

## Context

The catalog holds well over a hundred games. A user who browses it finds games they want to install
later, often before they have the PC game or the files a recipe needs, and had no way to keep a list
of them inside QGPUI.

## Decision

A user marks a game as a favorite with Game > Favorite (Ctrl+D, also in the cover's context menu) or
the toggle in the game dialog's header. A favorite gets a gold Favorite tag on its cover, and the
Favorites only box in the toolbar shows only favorites. It combines with the other filters, so
Favorites only with Installed > Not on my headset is the list of games still to install, and with
Installed > Ready to install the ones QGPUI can install now.

`Favorites` keeps the list in `QSettings` under `favorites`, as sorted slugs. Favorites belong to
this PC, not to a headset, and are not copied to the headset's install records: the list is about
what the user wants, before any headset is involved.

Installing a game does not unmark it. The filters above already separate installed favorites from the
rest, and a user may keep a favorite to find it again for updates.

The Favorites only box is not saved, like every other filter (the app starts with every filter
clear); the favorites themselves are.

## Consequences

- A slug that a new catalog no longer has stays in the list and matches no game. If the game comes
  back under the same slug, it is a favorite again.
- Favorites do not move with the user to another PC. Syncing them, or keeping them on the headset,
  would need a new decision.
