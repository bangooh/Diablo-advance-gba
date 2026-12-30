# Build Diablo Advance 0.8.1 (R114)

Install the R82 dependencies below and GNU coreutils (on macOS put its gnubin directory first on PATH). Use the 15.3 toolchain on PATH and set ARM14_BIN to the 14.2 bin directory, including arm-none-eabi-g++. Install the extra asset tools in the same Python environment.

```sh
python3 -m pip install mpyq==0.2.5 dclimplode==0.0.1.0
bash build-0.8.1.sh /path/to/DIABDAT.MPQ ../advance-081
```

Use a new output directory outside this checkout. The script first builds R82 from your own MPQ. If you already have the verified R82 intermediate, append `--verified-base /path/to/Diablo-Advance-R82.gba` to skip that stage. Keep all output private, including the work directory with links to your inputs.

The verified-base path was tested on Linux with Archive 1.0 and Arm GCC 14.2.1. The original R82 source stage was verified separately on Apple Silicon. The complete single-command build across both stages has not been verified. If the audio checksum differs on Linux, check the R82 environment below. Keep all checksum checks enabled.

Expected output **Diablo-Advance-0.8.1.gba**, 33,554,432 bytes, SHA-256 `3b035556d69c359f324d5b7e14316ccc5cb7280276bbddfe9a41e80684589b6c`.

---

# Intermediate build for 0.8.0 (R82)

The only game file you supply is an unmodified `DIABDAT.MPQ` from your own installation. The build compiles the engine, converts assets locally and applies the historical source revisions in a temporary directory. It accepts no base ROM. Keep your archive, build directory and saves outside the checkout.

## Tested environment

- Apple Silicon macOS with Apple Command Line Tools, including `cc`, `c++`, `xcrun`, Bash and `patch`
- CPython 3.9.6 with the packages in [requirements.txt](recovery/requirements.txt)
- FFmpeg 7.1.1 available on PATH
- Arm GNU Toolchain **15.3.Rel1** (GCC 15.3.1) and **14.2.Rel1** (GCC 14.2.1), both targeting `arm-none-eabi`

The initial and final stages use the 15.3 tools. The audio, rendering and gameplay revisions use 14.2. The generated instructions, linker layout and ROM checksums depend on these versions. Install the two toolchains in separate directories. The 14.2 directory below may be an extracted tarball.

## Build

Run in the repository root. Replace the paths with your own. The output directory must be new. The build needs several GiB of free temporary space on its volume. Run with Python assertions enabled.

```sh
python3.9 -m venv .venv
. .venv/bin/activate
python -m pip install -r recovery/requirements.txt

export PATH="/Applications/ArmGNUToolchain/15.3.rel1/arm-none-eabi/bin:$PATH"
export ARM14_BIN="$HOME/toolchains/arm-gnu-toolchain-14.2.rel1-darwin-arm64-arm-none-eabi/bin"
arm-none-eabi-gcc -dumpfullversion
"$ARM14_BIN/arm-none-eabi-gcc" -dumpfullversion
ffmpeg -version

python -B -u recovery/from_mpq.py "$HOME/Downloads/DIABDAT.MPQ" ../r82-output --r82
```

Once the dependencies are installed, compilation and asset conversion run locally. The build verifies each major revision before continuing. The full build publishes one file in the output directory after verification. If a stage fails, check the first reported mismatch, the compiler versions and the MPQ hash.

## Verify

```sh
shasum -a 256 ../r82-output/Diablo-Advance-R82.gba
```

The file must contain **33,554,432 bytes** and match this SHA-256.

```text
bc0b63c0dc58369dfdecb371e1d1d29c82e8a9c3d3bcbeeb9a314477dead88bf
```

| MPQ edition | Bytes | Source-build coverage |
| --- | ---: | --- |
| Archive 1.0 | 517,501,242 | Full R82 build and byte comparison |
| GOG 1.09 | 517,501,282 | Recognized by [size and SHA-256](recovery/editions.py). Full build unverified |

The final checksum applies to either input. The build stops if the generated ROM differs. Other operating systems and toolchain versions have not been tested end to end.

## Source layout

- [native](native) contains the campaign engine and conversion tools.
- [recovery](recovery) orchestrates the complete source build and verifies the generated assets.
- [history](history) contains revision-specific source snapshots. The orchestrator selects the branches used in R82.
- [builder](builder) contains the historical incremental tools and [final revisions](builder/r82). Their standalone base-image arguments are internal intermediate files in the full build.

Third-party code retains its original notices. Keep all generated game data private.
