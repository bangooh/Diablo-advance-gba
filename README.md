# Diablo Advance

**Hell in 3D fits in your pocket.** An unofficial shoulder-view fan port of Diablo for the Game Boy Advance, developed by **Bangoo**.

[Watch the trailer](https://youtu.be/zQKl2uAPoUY) · [Controls](#controls) · [Build notes](BUILDING.md) · [한국어](README.ko.md)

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

1. Follow the [build guide](BUILDING.md) to install the pinned toolchains and Python dependencies.
2. Run this command from the repository root with your own unmodified `DIABDAT.MPQ` and a new output directory.

   ```sh
   python -B -u recovery/from_mpq.py /path/to/DIABDAT.MPQ ../r82-output --r82
   ```

3. Open `Diablo-Advance-R82.gba` in mGBA or use a compatible flash cartridge. Select **FLASH 128K** on EZ-FLASH Omega DE. Back up saves, cold boot and keep saves separate from the isometric port.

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

The [source build](BUILDING.md) creates the full 32 MiB R82 image using this repository and your own MPQ. No existing ROM is required. The repository excludes ROM and MPQ files.

The Archive 1.0 build on Apple Silicon matched R82 byte for byte. GOG 1.09 is recognized by its digest. A full GOG build, Windows compilation and physical link-cable testing remain unverified.

The multiplayer trailer sequence uses two emulator sessions with scripted synchronization.

## Credits

GBA fan port by **Bangoo**. Special thanks to **DevilutionX** and **Team Mupung**.

This independent fan project is unaffiliated with Blizzard Entertainment or Nintendo. Diablo and its original assets belong to their respective owners. Third-party code retains its own notices. Please use your own game files and keep generated ROMs private.
