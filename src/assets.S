    .section .rodata
    .balign 2
    .global scenery_map
scenery_map:
    .incbin "build/map.bin"
    .global scenery_palettes
scenery_palettes:
    .incbin "build/palettes.bin"
#ifdef SIXTH_AE
    .global ae_colors
ae_colors:
    .incbin "build/ae-palettes.bin"
#endif
