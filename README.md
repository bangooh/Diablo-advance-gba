# Diablo Advance

**Hell in 3D fits in your pocket.** An unofficial shoulder-view fan port of Diablo for the Game Boy Advance, developed by **Bangoo**.

[Watch the trailer](https://youtu.be/zQKl2uAPoUY) · [Controls](#controls) · [Build notes](BUILDING.md) · [한국어](README.ko.md)

[![Diablo Advance — Now in 3D on Game Boy Advance](https://img.youtube.com/vi/zQKl2uAPoUY/hqdefault.jpg)](https://youtu.be/zQKl2uAPoUY)

Walk through Tristram, turn the camera toward the cathedral and descend through 16 dungeon levels. The camera follows your hero from behind. Use the shoulder buttons to look around a corner or line up your next shot.

This is **Diablo Advance 0.8.1 (R114)**. For the classic isometric view, see [Diablo GBA](https://github.com/bangooh/diablo-gba).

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
   bash build-0.8.1.sh /path/to/DIABDAT.MPQ ../advance-081
   ```

3. Open `Diablo-Advance-0.8.1.gba` in mGBA or use a compatible flash cartridge. Select **FLASH 128K** on EZ-FLASH Omega DE. Back up saves, cold boot and keep saves separate from the isometric port.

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

## Diablo Advance 0.8.1 • R114

Two players can now use a Game Link Cable or GBA Wireless Adapters. A friend can join a game in progress or reconnect while the host continues playing. Start both systems from a cold boot with 0.8.1 and keep separate save files. Back up your saves before updating.

- Improved remote movement and combat updates. A directional flash shows when the other player casts a spell. Some projectile paths, persistent effects and hits are still shown only on the casting system.
- Updated dungeon theme rooms and shrine placement. Added shrine effects, burning cross damage, trap behavior and exploding barrel chains.
- Restored player damage from monster attacks. Fixed spell input after casting, multi-target damage synchronization and the missing townsman’s status text.
- Reduced HUD transfers and optimized dungeon rendering and multiplayer processing.

### Build and testing

[Build from source](BUILDING.md) using your own DIABDAT.MPQ. Generated ROMs and game archives are excluded. The release was rebuilt from the verified R82 intermediate and the Archive 1.0 MPQ. Link tests used mGBA with simulated peripherals. Physical link hardware and a full GOG build remain unverified.

ROM SHA-256 `3b035556d69c359f324d5b7e14316ccc5cb7280276bbddfe9a41e80684589b6c`

The multiplayer trailer sequence uses two emulator sessions with scripted synchronization.

## Credits

GBA fan port by **Bangoo**. Special thanks to **DevilutionX** and **Team Mupung**.

This independent fan project is unaffiliated with Blizzard Entertainment or Nintendo. Diablo and its original assets belong to their respective owners. Third-party code retains its own notices. Please use your own game files and keep generated ROMs private.
