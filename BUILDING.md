# Build notes for Diablo Advance

The [R82 build](builder/r82) requires a verified R81 ROM and your own DIABDAT.MPQ. The repository does not include the R81 ROM or a complete source build for it.

## Historical R78 pipeline

The target is a 32 MiB ROM with SHA-256
`07fbc5dc5b4282ec693f0db71909eb6521dd61c90cabf5fec802224cb282ff6a`.
The repository contains development sources and tests. It does not contain a ROM, an MPQ, a bundled game image, or a ready-to-use set of extracted game assets.

## Build status

A clean clone plus DIABDAT.MPQ can run the asset checks below. Building R78 currently also requires a private QR75.gba. The native asset pipeline and historical patches are still being reconstructed. The builder fails on a mismatched input or output instead of exporting an unverified ROM.

## Check your own DIABDAT.MPQ

Use Python 3.9–3.12 with audioop, a C compiler and FFmpeg 7.1.1. Extract the MPQ from your installation before running these commands. Keep private inputs and outputs outside the checkout.

```sh
cd builder
python3 -m unittest -v
python3 check_assets.py /path/to/DIABDAT.MPQ
```

| Edition | Bytes | Test coverage |
| --- | ---: | --- |
| Archive 1.0 | 517501242 | Full incremental R78 build |
| GOG 1.09 | 517501282 | Manifest identification only. A real GOG file is still needed for end-to-end verification. |

Both entries use exact SHA-256 values from the [original port build guide](https://github.com/bangooh/diablo-gba/blob/main/docs/BUILDING.md). The known difference in the logo video is outside the files read by this incremental builder.

## Export native build inputs without a ROM

With Pillow installed, run this command from the repository root. The output directory must be new and outside the repository.

```sh
python3 recovery/export_assets.py /path/to/DIABDAT.MPQ /path/to/private/verified-assets
```

This regenerates 982 wall faces, terrain tables, 224 firebolt frames and 149 sound slots. It uses the renderer's color and lighting lookup tables. Each output bank is checked against the source manifest. The export still lacks the full actor, town, equipment, music and UI banks, among other inputs. Keep the generated files private.

## Build R78 with a private reference

Install GNU Arm Embedded binutils and follow [the builder guide](builder/README.md). From the builder directory run

```sh
python3 build.py /path/to/DIABDAT.MPQ --base /path/to/QR75.gba -o /path/to/new/QR78.gba
```

## Source layout

- [builder](builder) converts terrain tables, firebolt frames and monster audio and assembles the R76–R78 changes.
- [native](native) contains the earlier Sight engine, campaign logic, rendering and conversion tools. Generated headers, art and sound banks must be restored separately.
- [history](history) preserves source snapshots and tests by revision. Historical scripts reference local files and toolchains. They are for review and reconstruction, and may write to fixed paths. Run them only in isolated working directories after reviewing the inputs.
- [recovery](recovery) records the known build chain, checksums and reproducibility tests. Its archive index describes private inputs. Those archives are not distributed here.

No release ROM is distributed. Third-party code retains its own notices.
