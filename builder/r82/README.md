# Diablo Advance R82

For a complete build from your own MPQ, follow the [source build guide](../../BUILDING.md). This directory documents an older incremental step.

This incremental update builds from the verified R81 image and a locally owned DIABDAT.MPQ. The source package contains neither input. Keep a backup of your save. Use a cold start for the new build because old emulator states can retain R81 image cache addresses.

## Build and verify

Run these commands from the directory containing builder and native with Python 3.9+, Pillow, a host C compiler and the GNU Arm Embedded toolchain in PATH. Tested on macOS with arm-none-eabi-gcc 15.3.1. Use an unused output path.

    python3 builder/r82/build.py R81.gba DIABDAT.MPQ R82.gba
    python3 builder/r82/verify.py R81.gba R82.gba

The input R81 SHA-256 is af5977bbca402ce23aa03f8aa94cdc2d551b094705d45192715fa3e45550bfe3.
The tested R82 SHA-256 is bc0b63c0dc58369dfdecb371e1d1d29c82e8a9c3d3bcbeeb9a314477dead88bf.

## Changes

- Scale remote town and combat sprites about their foot anchors with the projected depth. The link packet layout is unchanged.
- Decode all six Skeleton King animations at their original size. Apply SkelAxe/White then Monsters/GENRL before the GBA palette conversion. Maintain normal skeleton dimensions. Repack LZ blocks with the existing pose codec, retaining fast direct rows and the Diablo addressing threshold.
- At tomb load or restoration, prioritize the living king in the floor light table and prime up to four current animation frames. The shared pose cache can evict these during traversal. Later requests decode on demand.
- Sample first, middle and final MPQ hit poses for three classes, three equipment tiers and eight facings within the existing local damage timer. Remote damage uses the middle pose because the original wire format only carries a hit bit. Health, hit logic, controls and saves are unchanged.

## Checks

The verifier compares every non-boss frame with R81, checks raw pixels and bounds for changed compressed blocks, decodes every king frame and validates the 216 player hit poses. The checked source image is essential because the addresses and call contracts target R81. Validation used mGBA 0.10.5. No physical link or hardware test was performed. The paired video uses two emulator sessions with scripted state transfer and staged encounters. The performance sample uses the game frame counter over 1,080 GBA refreshes with one active king and no guards. It does not estimate worst-case frame rate.
