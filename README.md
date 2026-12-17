# Full Versions Door

Geode mod by aalezz. Adds a door button to the main menu. Inside, a level menu with two sections:

- **Full Version**: reads every `.gmd` in `resources/full/`
- **More Coins**: reads every `.gmd` in `resources/coins/`

- **Official +5**: Stereo Madness, Back on Track, Polargeist and Can't Let Go with 5 extra coins. The mod copies the official level from your own installed game and adds the coins when you open it. No level data is stored in this repo.

## Adding levels

Export your edited levels from the editor as `.gmd` and drop them in those two folders, then rebuild. The file name is shown in the list.

## Achievements and cubes

A third tab, **Achievements**, lists three achievements. Each one unlocks a custom cube you can equip:

- Knock Knock (open the door) -> door cube
- Full Version (complete a Full Version level) -> crown cube
- Coin Hunter (complete a More Coins level) -> coin cube

The cubes only show inside levels opened from the door. Progress is saved in the mod's own data, not in your GD save.

## Credits

The four full versions in `resources/full/` (Back On Track, Base After Base, Polargeist, Stereo Madness) are community levels taken from the GD servers. They are not mine; the original authors keep the credit for them. If an author wants their level removed, open an issue and it will be taken out.

## Safety

Levels are opened as **local levels (ID 0)**. They are never uploaded, never give stars or rewards on the servers, and don't touch your account or your real save.

## Build

Push to GitHub, and the Actions workflow compiles the `.geode` files (Android 32 and 64). Download them from the run's "Build Output" artifact.
