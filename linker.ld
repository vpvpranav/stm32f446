ENTRY(_reset)
MEMORY
{
    flash(rx): ORIGIN = 0x08000000, LENGTH = 2M
    sram (rwx): ORIGIN = 0x20000000, LENGTH = 196K
}

_estack     = ORIGIN(sram) + LENGTH(sram); 

SECTIONS
{
    .vectors  : { KEEP(*(.vectors)) }   > flash
    .text     : { *(.text*) }           > flash
    .rodata   : { *(.rodata*) }         > flash

    .data : {
        _startdata = .;
        *(.data)
        *(SORT(.data.*))
        _enddata = .;
    } > sram AT> flash
    
    _data_load = LOADADDR(.data);

    .bss : {
        _startbss = .;
        *(.bss)
        *(SORT(.bss.*))
        *(COMMON)
        _endbss = .;
    } > sram 
}