"""Prepare the native engine's compressed combat rows from fresh campaign banks."""
from pathlib import Path
from tools.campaign.build_combat_rows import build as combat_rows
from tools.campaign.pose_codec import repack
from tools.campaign.pack_hot_effects import pack
from tools.campaign.build_magic_direct import build as magic_direct
from tools.campaign.build_unique_monsters import build as unique_monsters

if __name__ == '__main__':
    root = Path(__file__).resolve().parent
    combat_rows(root, budget=802000)
    repack(root)
    pack(root)
    magic_direct(root)
    unique_monsters(root)
