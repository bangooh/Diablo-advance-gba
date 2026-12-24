# Source build pipeline

Start with the [R82 build guide](../BUILDING.md). The entry point is `from_mpq.py`. It takes a private MPQ and a new output directory. Specify `--r82` for the release image.

| Option | Last verified stage |
| --- | --- |
| No option | Independent terrain, projectile and sound components |
| `--campaign` | Combat, armor, monster, ranged and magic banks |
| `--runtime` | Town, interface, quest, prop and dungeon inputs |
| `--sight` | Compiled native campaign |
| `--r32` | Audio, rendering, dungeon and attack revisions through R32 |
| `--r43` | Gameplay and performance revisions through R43 |
| `--r82` | Complete release, including multiplayer and the final actor changes |

The historical revision numbers include parallel experiments. The scripts follow predecessor checksums. For example, R5 starts from the performance R3, R21 uses R18, R40 uses R38, R50 uses R49 and R41, and R74 uses R71. Intermediate ROMs exist only in the private build tree during a full build.

- [sight.py](sight.py) reconstructs the hardware renderer and links the native campaign. The hardware build uses the required palette and sine table from the renderer header. Unused software renderer demo assets are omitted.
- [audio_stages.py](audio_stages.py) converts music and speech. The FullBGM revision has a separate directory because the later performance revision also used the name R3.
- [performance.py](performance.py) builds the graphics stages. [stable_kd.py](stable_kd.py) normalizes nearest-color selection across standard library implementations.
- [gameplay.py](gameplay.py) compiles the town collision initializer against generated headers and rebuilds sound banks from MPQ paths.
- [features.py](features.py) builds the interface and multiplayer revisions, including the ARM/Thumb linker veneer ordering.
- [R82.md](R82.md) lists the release checkpoints. The historical archive index is provenance information. The listed QA ZIP files are unnecessary for a source build.

The small 8×8 project bitmap and custom skill artwork are source inputs. The font notice is preserved in [SOURCE-COPYRIGHT.txt](../native/reference/gba-ui/SOURCE-COPYRIGHT.txt).
