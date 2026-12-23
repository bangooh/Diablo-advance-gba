"""Read the camera model shared by the GBA floor sampler and both bank builders."""
from pathlib import Path
import re

values = {
    key: int(value)
    for key, value in re.findall(r"^#define (\w+) (\d+)$", Path(__file__).with_name("camera.h").read_text(), re.M)
}
def trunc_div(a, b):
    return (abs(a) // abs(b)) * (-1 if (a < 0) != (b < 0) else 1)

def floor_geometry(y):
    rise = values["GROUND_Y"] - y
    pitch_z = values["CAMERA_PITCH_Z"]
    focal = values["CAMERA_FOCAL"]
    focal_unit = values["CAMERA_FOCAL_UNIT"]
    denominator = focal * values["CAMERA_PITCH_Y"] - rise * pitch_z * focal_unit
    if denominator <= 0:
        return None
    unit = values["CAMERA_PITCH_UNIT"]
    player_depth = values["CAMERA_PLAYER_DEPTH"]
    forward = trunc_div(rise * player_depth * unit * focal_unit, denominator)
    if forward >= values["VISIBILITY_TILES"] * 256:
        return None
    depth = player_depth + forward * pitch_z // unit
    return forward, trunc_div(-values["CAMERA_CENTER_X"] * depth * 256 * focal_unit, focal), trunc_div(depth * 256 * focal_unit, focal)
