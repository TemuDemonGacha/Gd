# Full Versions Door

Geode mod by aalezz. Adds a door button to the main menu. Inside, a level menu with two sections:

- **Full Version**: reads every `.gmd` in `resources/full/`
- **More Coins**: reads every `.gmd` in `resources/coins/`

## Adding levels

Export your edited levels from the editor as `.gmd` and drop them in those two folders, then rebuild. The file name is shown in the list.

## Safety

Levels are opened as **local levels (ID 0)**. They are never uploaded, never give stars or rewards on the servers, and don't touch your account or your real save.

## Build

Push to GitHub, and the Actions workflow compiles the `.geode` files (Android 32/64 and Windows). Download them from the run's "Build Output" artifact.
