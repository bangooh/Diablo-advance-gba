.section __TEXT,__const
.p2align 2
.globl _monsterPixels
_monsterPixels:
.incbin "monster-pixels.bin"
.p2align 2
.globl _rangedPixels
_rangedPixels:
.incbin "ranged-pixels.bin"

.balign 4
.globl _floorRotations
_floorRotations:
.incbin "floor-rotations.bin"

.balign 4
.globl _floorPackedLight
_floorPackedLight:
.incbin "floor-light.bin"

.balign 4
.globl _wallTextureBank
_wallTextureBank:
.incbin "wall-textures.bin"

.balign 4
.globl _doorTextureBank
_doorTextureBank:
.incbin "door-textures.bin"

.balign 4
.globl _fireFlightPixels
_fireFlightPixels:
.incbin "fireflight-pixels.bin"

.p2align 2
.globl _magicPixels
_magicPixels:
.incbin "magic-pixels.bin"

.balign 4
.globl _masonryTextures
_masonryTextures:
.incbin "masonry-textures.bin"
