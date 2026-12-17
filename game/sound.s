; ngdevkit's reset and NMI handlers own the f800-f841 queue.
; The game provides the original command number + 20h.
.module sixth_sound
.area SIXTH (ABS)
.org 0x4000
init:
    di
    xor a
    ld (0xf842),a
    ld bc,#0x013f
    call write
poll:
    ld a,(0xf841)
    ld b,a
    ld a,(0xf840)
    cp b
    jr z,poll
    inc a
    and #63
    ld (0xf840),a
    ld l,a
    ld h,#0xf8
    ld a,(hl)
    cp #0xf0
    jr nz,trigger
    ld bc,#0x00bf
    call write
    jr poll
trigger:
    sub #32
    cp #128
    jr nc,poll
    ld l,a
    ld h,#0
    add hl,hl
    add hl,hl
    ld de,#0x5000
    add hl,de
    ld d,#5
    cp #0x40
    jr c,effect
    cp #0x5d
    jr c,play
effect:
    ld a,(0xf842)
    ld d,a
    inc a
    cp #5
    jr c,save
    xor a
save:
    ld (0xf842),a
play:
    ld a,d
    ld e,#1
mask:
    or a
    jr z,stop
    sla e
    dec a
    jr mask
stop:
    ld a,e
    or #0x80
    ld c,a
    ld b,#0
    call write
    ld a,d
    add a,#8
    ld b,a
    ld c,#0xdf
    cp #13
    jr nz,volume
    ld c,#0xd9
volume:
    call write
    ld d,#4
address:
    ld a,b
    add a,#8
    ld b,a
    ld c,(hl)
    inc hl
    call write
    dec d
    jr nz,address
    ld b,#0
    ld c,e
    call write
    jp poll
write:
    in a,(4)
    and #128
    jr nz,write
    ld a,b
    out (6),a
    nop
    nop
    nop
    nop
    nop
    ld a,c
    out (7),a
    ret
