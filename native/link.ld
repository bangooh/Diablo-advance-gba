ENTRY(_start)
MEMORY { ROM (rx) : ORIGIN = 0x08000000, LENGTH = 32M
IWRAM (rwx) : ORIGIN = 0x03000000, LENGTH = 30K
RAM (rwx) : ORIGIN = 0x02000000, LENGTH = 256K }
SECTIONS { .start : { KEEP(*(.start)) } > ROM
/* Soft-float, wide-division and generic memcpy helpers stay in ROM. Reserve IWRAM for
 * hot draw/decode loops and preserve the campaign stack headroom check. */
.rommath : { *(.text.__aeabi_f*) *(.text.__aeabi_i2f) *(.text.__aeabi_ui2f) *(.text.__udivmoddi4) *(.text.__divmoddi4) *(.text.__aeabi_ldivmod) *(.text.__aeabi_uldivmod) *(.text.__aeabi_memcpy*) } > ROM
.text : { __iwram_start = .; *(.text*) . = ALIGN(4); *(.iwram_data*) . = ALIGN(4); __iwram_end = .; } > IWRAM AT>ROM
__iwram_load = LOADADDR(.text);
.romtext : { *(.romtext*) } > ROM
.rodata : { KEEP(*(.rodata.systemsave)) *(.rodata*) } > ROM
/* Startup clears BSS and copies IWRAM only. Reject initialized RAM data
 * instead of allowing objcopy to span RAM -> ROM into a bogus 127 MiB ROM. */
.data : { *(.data*) } > RAM AT>ROM
ASSERT(SIZEOF(.data) == 0, "Initialized RAM data requires an explicit startup copy")
.bss (NOLOAD) : { __bss_start = .; *(.bss*) *(COMMON) . = ALIGN(4); __bss_end = .; } > RAM
/DISCARD/ : { *(.ARM.exidx*) *(.ARM.extab*) *(.comment*) } }
