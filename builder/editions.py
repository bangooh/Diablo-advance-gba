"""Known DIABDAT editions from bangooh/diablo-gba docs/BUILDING.md."""
import hashlib
from pathlib import Path

EDITIONS = {
    517501242: ('Archive 1.0', '6bc120a603fdb383ff91f374e7db599765d6230d81e5a4c1b33f8254911774e7'),
    517501282: ('GOG 1.09', '63fb47d9c76484024c7640d90ab6b7ec5e13f567a7e1a917b6c03a6631d3f2b0'),
}

def identify(size, digest):
    entry = EDITIONS.get(size)
    if not entry or entry[1] != digest:
        raise ValueError('Unrecognized DIABDAT.MPQ. Expected the original Archive 1.0 or GOG 1.09 file.')
    return entry[0]

def verify_mpq(path):
    path = Path(path)
    size = path.stat().st_size
    if size not in EDITIONS:
        raise ValueError(f'Unsupported MPQ size ({size} bytes). Extract DIABDAT.MPQ first.')
    digest = hashlib.sha256()
    with path.open('rb') as source:
        for block in iter(lambda: source.read(1048576), b''):
            digest.update(block)
    edition = identify(size, digest.hexdigest())
    print('Verified DIABDAT.MPQ:', edition, flush=True)
    return edition
