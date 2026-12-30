/* Картинки из data/data.bin вшиваются прямо в EBOOT.PBP */
    .section .rodata
    .global pirogi_data
    .balign 16
pirogi_data:
    .incbin "data.bin"
