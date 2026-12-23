# Diablo Advance

**Hell in 3D fits in your pocket.** An unofficial shoulder-view fan port of Diablo for the Game Boy Advance, developed by **Bangoo**.

[Watch the trailer](https://youtu.be/zQKl2uAPoUY) · [Get the ROM builder](https://drive.google.com/file/d/1Do6U4eopNJ2uLenQJy4ZJIJ0D2_uCa-7/view?usp=drivesdk) · [Controls](#controls) · [Build notes](BUILDING.md) · [한국어](README.ko.md)

[![Diablo Advance — Now in 3D on Game Boy Advance](https://img.youtube.com/vi/zQKl2uAPoUY/hqdefault.jpg)](https://youtu.be/zQKl2uAPoUY)

Walk through Tristram, turn the camera toward the cathedral and descend through 16 dungeon levels. The camera follows your hero from behind. Use the shoulder buttons to look around a corner or line up your next shot.

This is **Diablo Advance 0.8.0 (R82)**. For the classic isometric view, see [Diablo GBA](https://github.com/bangooh/diablo-gba).

## Choose a hero

| Hero | Class skill | Effect |
| --- | --- | --- |
| Warrior | Frenzy | Spend 30% mana to attack faster in melee for 15 seconds. |
| Rogue | Arrow Barrage | Spend 30% mana to fire 10 arrows. Cast again immediately if you have enough mana. |
| Sorcerer | Meditation | Recover about 0.67% of maximum mana per second while meditating. |

Play solo or explore together in link multiplayer. Each player controls their own camera. The host leads the party between floors.

## Build and play

1. [Download the offline builder for Windows x64 and macOS](https://drive.google.com/file/d/1Do6U4eopNJ2uLenQJy4ZJIJ0D2_uCa-7/view?usp=drivesdk). Extract the entire ZIP. The Mac app supports Intel and Apple Silicon on macOS 11 or later.
2. Run the builder and select an unmodified `DIABDAT.MPQ` from your copy of Diablo. Supported editions are original 1.0 (517,501,242 bytes) and GOG 1.09 (517,501,282 bytes). The builder checks the file contents.
3. Choose a new `.gba` filename. Load the verified 32 MiB output in mGBA or on a compatible flash cartridge. Use **FLASH 128K** on EZ-FLASH Omega DE. Back up saves and start with a cold boot. Keep saves separate from the isometric port.

The builder works offline. It uses your MPQ to restore and verify an encrypted game image. It does not compile this repository. The fan tools are not commercially signed or notarized.

## Controls

| Button | Action |
| --- | --- |
| D-pad | Move |
| L / R | Rotate the camera left / right |
| A | Attack or interact |
| B | Close a panel |
| SELECT | Open the quick slots |
| START | Open the menu |

Attacks prioritize the enemy straight ahead, then enemies at 45° and 90° to either side. Auto Potion starts at 30% for both life and mana.

## What's new in 0.8.0

- Other players scale with distance in town and in combat.
- The Skeleton King uses a corrected palette. His guards keep the same size as ordinary dungeon skeletons. The tomb loader prepares the king’s first animation frames on entry.
- Hit reactions use class and equipment poses in place of a brown flash.

## Source and testing

[Build notes](BUILDING.md) describe the engine, tools and earlier revisions. The [R82 update](builder/r82) requires a verified private R81 image and your MPQ. A clean checkout plus an MPQ cannot yet compile the full game. No ROM or MPQ is included in this repository.

The macOS builder reproduced the R82 image byte for byte with the original 1.0 archive. The GOG path was checked against the recorded digest. Testing with a physical GOG file, the Windows GUI and a hardware link cable is still pending. The multiplayer trailer sequence uses two emulator sessions with scripted synchronization.

## Credits

GBA fan port by **Bangoo**. Special thanks to **DevilutionX** and **Team Mupung**.

This independent fan project is unaffiliated with Blizzard Entertainment or Nintendo. Diablo and its original assets belong to their respective owners. Third-party code retains its own notices. Please use your own game files and keep generated ROMs private.
