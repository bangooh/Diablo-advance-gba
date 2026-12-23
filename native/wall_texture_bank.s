@ Pixel SHA256: 6220c967eed5e617205e116605f09db273e0b3f0dccecc2a14502b504036ddaa
.section .rodata.wall_texture_bank,"a",%progbits
.balign 4
.global wallTextureBank
.type wallTextureBank,%object
wallTextureBank:
.incbin "wall-textures.bin"
.size wallTextureBank, .-wallTextureBank
