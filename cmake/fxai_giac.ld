/* ld -r: le variabili globali di Giac in tre sezioni sue (vedi src/cas_memory.cpp). */
SECTIONS
{
    /* PC (PIC): costanti con indirizzi, non sono variabili */
    .data.rel.ro 0 : { *(.data.rel.ro .data.rel.ro.*) }
    fxcas_data 0 : ALIGN(16) { *(.data .data.*) }
    fxcas_bss 0 : ALIGN(16) { *(.bss .bss.* COMMON) }
    fxcas_init 0 : { *(SORT_BY_INIT_PRIORITY(.init_array.*)) *(.init_array) }
}
