# Diablo Advance GBA · Shoulder-view · R78 incremental MPQ builder

For a complete build from your own MPQ, follow the [source build guide](../BUILDING.md). This directory documents an older incremental step.

This source package builds the exact R78 test ROM from a private R75 base and a retail DIABDAT.MPQ. Both inputs are required. The historical R75 engine and most asset banks are still provided by the base ROM. This is an incremental build. It cannot bootstrap the game from the MPQ alone.

## Inputs

Keep both files outside the checkout. The builder checks the exact byte length and SHA-256 of both before decoding.

| Input | Bytes | SHA-256 |
|---|---:|---|
| DIABDAT.MPQ (Archive) | 517501242 | 6bc120a603fdb383ff91f374e7db599765d6230d81e5a4c1b33f8254911774e7 |
| DIABDAT.MPQ (GOG, alternative) | 517501282 | 63fb47d9c76484024c7640d90ab6b7ec5e13f567a7e1a917b6c03a6631d3f2b0 |
| QR75.gba | 33554432 | 6568553d5e39c46bce0356822880cc5b7826175b0032cc67b33a7b5dd228d45f |

Run `python3 check_assets.py /path/to/DIABDAT.MPQ` for an MPQ-only conversion check. GOG identification follows [the port manifest](https://github.com/bangooh/diablo-gba/blob/main/docs/BUILDING.md). Only the Archive edition was available for an end-to-end build.

## Build on macOS

Tested with Python 3.9.6, Apple cc, FFmpeg 7.1.1 and GNU Arm Embedded 15.3.Rel1. Use little-endian Python 3.9–3.12 with audioop. The MPQ reader and blast decoder are vendored. Ensure cc, ffmpeg and arm-none-eabi-{as,ld,nm,objcopy} are on PATH. Other FFmpeg builds may produce different resampling bytes, in which case verification stops.

Run inside this directory, adjusting the paths to your own files.

```sh
export PATH="/Applications/ArmGNUToolchain/15.3.rel1/arm-none-eabi/bin:$PATH"
python3 -m unittest -v
python3 build.py "$HOME/Downloads/DIABDAT.MPQ" --base ../QR75.gba -o ../QR78.gba
```

Omit -o for a full verification run in memory. Output must be a new .gba file outside the source directory. Existing files are protected. The expected R78 SHA-256 is `07fbc5dc5b4282ec693f0db71909eb6521dd61c90cabf5fec802224cb282ff6a`.

## Data flow

1. Validate the inputs and discard the 156 regions to be replaced in a temporary memory image.
2. Extract L2, L3 and L4 TIL/SOL tables. Decode 16 directional CL2 animations, each with 14 frames. Map the original L1 colors to the engine palette and split firebolt heads and tails.
3. Convert 50 monster attack clips to signed 8-bit PCM and 99 hit/death clips to block ADPCM at 6144 Hz. Verify individual clip hashes, placement and the full intermediate image. The replaced banks total 960567 bytes.
4. Assemble and link the R76 renderer from engine/direct.s and the R78 targeting changes from priority.s and magic.s in temporary storage. Verify the complete output before writing.

## Git preparation

Run `python3 package.py ../Quarter-MPQ-R78.zip` for a source-only archive. Both the standalone .gitignore and the ZIP exporter use allowlists. Review git status and the staged diff before publishing. An ignore rule cannot untrack a previously committed file. Never commit or upload the MPQ, game ROMs, extracted media, memory dumps or save files. Keep this directory separate from the private development tree. No game data is downloaded during the build.

The slots manifest contains placement and validation metadata. The MPQ reader is mpyq 0.2.5 by Aku Kotkavuo, with its notice in codec/LICENSE. The blast decoder by Mark Adler retains its notices under codec/vendor/blast. These notices cover their respective code. The package includes no game distribution license.
