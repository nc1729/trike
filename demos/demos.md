# demos
Demo programs and demo disks are here.

## programs
Demo programs should expect to be loaded into trike memory at $MMMM; they should be
drop-in replacements for a suitable ROM. Programs will need to do all setup as necessary - no interrupt handlers are loaded.
Demo programs should be built with the "-t" flag (output a ternary file) in the tas assembler - these will be automatically setup by tas to be linked relative to the "ROM_START" address $MMMM.

## disks
Demo disks can expect to have all devices and interrupts ready for use.
Demo disks should be built with the "--diskmap" and "--diskname" options in tas. By default, disks printed by tas will expect to have their start address at $DMMM, the "WORK_RAM" start address. The default ROM (at demos/programs/ROM/ROM.tri) will load the first page of disk 0 (sans its header) into this address.