; WarpOS synchronous callback. A0 points to the immutable batch.
; This section is appended to the existing 68k startup hunk.
        section startup,code
        xdef    _Paint68
_Paint68:
        movem.l d2-d7/a2-a6,-(sp)
        cmpa.l  d1,a0          ; redundant pointer and count from PPC
        bne     .error
        cmp.l   28(a0),d0
        bne     .error
        move.l  a0,a5
        move.l  (a5),a6       ; graphics.library
        move.l  4(a5),a3      ; window RastPort
        move.l  8(a5),a4      ; scratch RastPort
        move.l  28(a5),d7
        beq     .done
        cmpi.l  #1024,d7
        bhi     .error
        lea     32(a5),a2
.next:
        cmpi.l  #1,(a2)
        beq     .clear
        ; Only change the pens and mode when the previous run differs.
        lea     32(a5),a0
        cmpa.l  a0,a2
        beq.s   .pens
        cmpi.l  #1,-32(a2)
        beq.s   .pens
        move.l  -28(a2),d0
        cmp.l   4(a2),d0
        bne.s   .pens
        move.l  -24(a2),d0
        cmp.l   8(a2),d0
        beq.s   .style
.pens:
        move.l  a3,a1
        move.l  4(a2),d0
        jsr     -342(a6)       ; SetAPen
        move.l  a3,a1
        move.l  8(a2),d0
        jsr     -348(a6)       ; SetBPen
        move.l  a3,a1
        moveq   #1,d0
        jsr     -354(a6)       ; SetDrMd JAM2
.style:
        tst.l   (a2)
        bne     .scratch
        move.l  a3,a1
        move.l  12(a2),d0
        moveq   #-1,d1
        jsr     -90(a6)        ; SetSoftStyle
        move.l  a3,a1
        move.l  16(a2),d0
        move.l  20(a2),d1
        jsr     -240(a6)       ; Move
        move.l  a3,a1
        move.l  24(a2),a0
        move.l  28(a2),d0
        jsr     -60(a6)        ; Text
        bra     .advance
.clear:
        move.l  a3,a1
        move.l  4(a2),d0
        jsr     -342(a6)
        move.l  a3,a1
        moveq   #1,d0
        jsr     -354(a6)
        move.l  a3,a1
        movem.l 16(a2),d0-d3
        jsr     -306(a6)       ; RectFill
        bra     .advance
.scratch:
        ; Bold or italic. PPC splits into blocks of at most 32 cells.
        move.l  a4,a1
        move.l  8(a2),d0
        jsr     -348(a6)
        move.l  a4,a1
        move.l  12(a2),d0
        moveq   #-1,d1
        jsr     -90(a6)
        move.l  a4,a1
        move.l  8(a2),d0
        jsr     -342(a6)
        move.l  28(a2),d4
        mulu.w  18(a5),d4      ; pixels = count * font width
        move.l  a4,a1
        moveq   #0,d0
        moveq   #0,d1
        move.l  16(a5),d2
        add.l   d2,d2
        add.l   d4,d2
        subq.l  #1,d2
        move.l  20(a5),d3
        subq.l  #1,d3
        jsr     -306(a6)
        move.l  a4,a1
        move.l  4(a2),d0
        jsr     -342(a6)
        move.l  a4,a1
        move.l  16(a5),d0
        move.l  24(a5),d1
        jsr     -240(a6)
        move.l  a4,a1
        move.l  24(a2),a0
        move.l  28(a2),d0
        jsr     -60(a6)
        move.l  12(a5),a0
        move.l  16(a5),d0
        moveq   #0,d1
        move.l  a3,a1
        move.l  16(a2),d2
        move.l  20(a2),d3
        sub.l   24(a5),d3
        move.l  20(a5),d5
        move.l  #$c0,d6
        jsr     -606(a6)       ; BltBitMapRastPort
.advance:
        lea     32(a2),a2
        subq.l  #1,d7
        bne     .next
.done:
        move.l  #$414c5932,d0
        bra.s   .out
.error:
        moveq   #0,d0
.out:
        movem.l (sp)+,d2-d7/a2-a6
        rts
