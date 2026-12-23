.section .rodata
.balign 4
.global monsterPixels
monsterPixels:
.incbin "monster-pixels.bin"
.section .rodata
.balign 4
.global rangedPixels
rangedPixels:
.incbin "ranged-pixels.bin"
.section .rodata
.balign 4
.global floorRotations
floorRotations:
.incbin "floor-rotations.bin"
.section .rodata
.balign 4
.global floorPackedLight
floorPackedLight:
.incbin "floor-light.bin"
.section .rodata
.balign 4
.global fireFlightPixels
fireFlightPixels:
.incbin "fireflight-pixels.bin"
.section .rodata
.balign 4
.global magicPixels
magicPixels:
.incbin "magic-pixels.bin"
.section .rodata
.balign 4
.global masonryTextures
masonryTextures:
.incbin "masonry-textures.bin"
.section .rodata
.balign 4
.global doorTextureBank
doorTextureBank:
.incbin "door-textures.bin"
.section .rodata
.balign 4
.global audioPcm
audioPcm:
.incbin "audio-pcm.bin"
.section .note.GNU-stack,"",@progbits
