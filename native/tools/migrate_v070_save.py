"""Convert a v0.70 SRAM save to the v0.71 two-bank Flash layout."""
import argparse
from pathlib import Path

SRAM_SLOT_SIZE = 8192
FLASH_BANK_SIZE = 65536
COMMIT = 0xA7
SNAPSHOT_VERSION = 0x44513730
SNAPSHOT_SIZE = 0x1414


def slot_valid(slot):
    if slot[0] != COMMIT or int.from_bytes(slot[1:5], "little") != SNAPSHOT_VERSION:
        return False
    checksum = 2166136261
    data = slot[1:1 + SNAPSHOT_SIZE]
    for byte in data[:-4]:
        checksum = ((checksum ^ byte) * 16777619) & 0xFFFFFFFF
    return checksum == int.from_bytes(data[-4:], "little")


def convert(sram):
    if len(sram) not in (16 * 1024, 32 * 1024, 64 * 1024):
        raise ValueError("Expected a v0.70 SRAM file")
    flash = bytearray(b"\xFF" * (2 * FLASH_BANK_SIZE))
    installed = 0
    for i in range(2):
        slot = sram[i * SRAM_SLOT_SIZE:(i + 1) * SRAM_SLOT_SIZE]
        if slot_valid(slot):
            offset = i * FLASH_BANK_SIZE
            flash[offset:offset + SNAPSHOT_SIZE + 1] = slot[:SNAPSHOT_SIZE + 1]
            installed += 1
    if not installed:
        raise ValueError("No valid v0.70 save slots")
    return flash


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("source", type=Path)
    parser.add_argument("destination", type=Path)
    args = parser.parse_args()
    try:
        result = convert(args.source.read_bytes())
        with args.destination.open("xb") as file:
            file.write(result)
    except (OSError, ValueError) as exc:
        parser.exit(1, f"{exc}\n")


if __name__ == "__main__":
    main()
