    .section .rodata
    .balign 2
    .global scenery_map
scenery_map: .incbin "build/map.bin"
    .global scenery_palettes
scenery_palettes: .incbin "build/palettes.bin"

    .text
    .global start_world
start_world:
    move.w #0x2700,%sr
    lea 0x108000,%a5
    moveq #0,%d0
    jmp 0x444
    .global rom_callback_VBlank
rom_callback_VBlank:
    tst.w running
    beq.s 1f
    jsr render_world
    jsr 0x53e
    jsr sound_sync
1:  rts

    | Resolve the original floor material against the same ROM map used
    | by the CPS-1 scroll-2 writer. Leave its streaming cursor unchanged.
    .global floor_tile
floor_tile:
    movem.l %d5-%d6/%a1/%a6,-(%sp)
    lea 0x40c(%a5),%a6
    move.l 0x1c(%a6),-(%sp)
    move.l 0x22(%a6),-(%sp)
    move.w %d3,%d5
    move.w %d4,%d6
    not.w %d6
    jsr 0x62ce8
    moveq #0,%d0
    move.b 2(%a1),%d0
    lsr.w #2,%d0
    move.l (%sp)+,0x22(%a6)
    move.l (%sp)+,0x1c(%a6)
    movem.l (%sp)+,%d5-%d6/%a1/%a6
    rts

    .global clear_text
clear_text:
    lea 0x10dc00,%a0
    move.l #0x44200000,%d0
    move.w #2047,%d1
    jmp 0x264a

    | A complete CPS list is at most 256 independent 16x16 cells. Walk
    | backwards for Neo Geo priority and batch the position writes by plane.
    .text
    .global transfer_objects
transfer_objects:
    movem.l %d2-%d7/%a2-%a6,-(%sp)
    move.l 48(%sp),%a4
    move.l 52(%sp),%d7
    lea 0x3c0000,%a0
    lea 2(%a0),%a1
    lea object_attrs,%a2
    moveq #0,%d0
    move.w %d7,%d6
    subq.w #1,%d6
    bmi 4f
    move.w %d6,%d5
    move.l %a4,%a3
    move.w #2432,%d2
    move.w #0x4000,%d3
    moveq #64,%d4
1:  move.w -(%a3),%d1
    bset %d1,%d0
    andi.w #127,%d1
    add.w %d1,%d1
    move.w %d2,(%a0)
    move.w -(%a3),%d7
    add.w %d3,%d7
    move.w %d7,(%a1)
    move.w (%a2,%d1.w),(%a1)
    add.w %d4,%d2
    subq.l #4,%a3
    dbra %d5,1b
    lea horizontal_lut,%a2
    move.w #0x400,4(%a0)
    move.w #0x8026,%d2
    move.w %d6,%d5
    move.l %a4,%a3
2:  subq.l #8,%a3
    move.w (%a3),%d1
    andi.w #511,%d1
    lsl.w #2,%d1
    lea (%a2,%d1.w),%a5
    move.w %d2,(%a0)
    move.w (%a5)+,(%a1)
    move.w (%a5),(%a1)
    addq.w #1,%d2
    dbra %d5,2b
    move.w #1,4(%a0)
    move.w #0x8226,(%a0)
3:  subq.l #8,%a4
    move.w 2(%a4),%d1
    neg.w %d1
    lsl.w #7,%d1
    addq.w #1,%d1
    move.w %d1,(%a1)
    dbra %d6,3b
4:  movem.l (%sp)+,%d2-%d7/%a2-%a6
    rts
    .section .rodata
    | Map the edges independently so adjacent cells always meet at 5:6.
horizontal_lut:
    .set v,0
    .rept 512
    .set left,((v*5+3)/6)-53
    .set right,(((v+16)*5+3)/6)-53
    .word (right-left-1)*256+255,(left&511)*128
    .set v,v+1
    .endr
object_attrs:
    .set v,0
    .rept 128
    .word ((182+(v&31))*256)+(v>>5)
    .set v,v+1
    .endr
    .global color_lut
color_lut:
    .set v,0
    .rept 4096
    .word v+((v&2048)<<3)+((v&128)<<6)+((v&8)<<9)
    .set v,v+1
    .endr

    .balign 2
    .global menu_data
menu_data: .incbin "build/world/screens.bin"
    .global durations
durations: .incbin "build/world/audio/duration.bin"

    .text
    .global text_origin
text_origin:
    | Some intermission strings use signed offsets back from the second
    | page. Fold both into the 64 x 32 tile RAM owned by the FIX renderer.
    move.w (%a1)+,%d0
    andi.w #0x1fff,%d0
    lea 0x10dc00,%a0
    adda.w %d0,%a0
    rts
