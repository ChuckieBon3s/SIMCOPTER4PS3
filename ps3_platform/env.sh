export PS3DEV=${PS3DEV:-/usr/local/ps3dev}
export PSL1GHT=${PSL1GHT:-$PS3DEV}
export PATH="$PS3DEV/bin:$PS3DEV/ppu/bin:$PATH"
ppu=powerpc64-ps3-elf
flags=(-std=gnu11 -Os -fwrapv -fno-tree-vectorize -fno-tree-slp-vectorize -mcpu=cell -mhard-float -mstrict-align -ffunction-sections -fdata-sections -fno-strict-aliasing -DPROBE_PS3 -DRECOMP_LOCAL_REGS -DRECOMP_RETADDR=0u -DHLE_BOUNDED_MEMORY -DRECOMP_TRACE -Werror=attributes -fmax-errors=5 -Iinclude -I"$PSL1GHT/ppu/include")
