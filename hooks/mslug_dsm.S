/* Fast fixed-width (W = 8 bytes/row, H = 224 rows = 1,792 bytes) DSM1 + 1-step
 * xvm_sub 4bpp strip decoder for Metal Slug PS1 Restored (SLPS_009.50).
 *
 * Adapted directly from KOF '99 Restored's proven R3000 asm decoder (kof99_dsm.S).
 *
 * ABI:
 *   void mslug_dsm_decode_1792(uint8_t *dst, const uint8_t *model, const uint8_t *src);
 *   $a0 = dst (4-byte aligned 1,792-byte output buffer)
 *   $a1 = model (4-byte aligned DSM1 model blob)
 *   $a2 = src (DSM1 bitstream)
 *
 * Leaf function: preserves $s0-$s7, $fp, $sp, $gp, $ra!
 * Scratchpad safety: saves/restores ONLY 8 bytes at 0x1F800280..0x1F800287 into
 * g_st->spad_save (STATE_LO + DSM_SP_BAK_OFF).
 */
        .set    noreorder
        .set    noat
        .section .text.dsm, "ax"
        .globl  mslug_dsm_decode_1792

#include "mslug_state.h"

#define RB_OFF  0x0280

mslug_dsm_decode_1792:
        /* Rearrange regs: $a0 = src, $a1 = dst, $a3 = model, $a2 = model + sub_off */
        move    $t5, $a0                /* dst */
        move    $a3, $a1                /* model */
        move    $a0, $a2                /* src */
        move    $a1, $t5                /* dst */
        addiu   $t5, $a1, 1792          /* $t5 = dst_end = dst + 1792 */

        /* Save 8 bytes of scratchpad 0x1F800280..0x1F800287 -> g_st->spad_save */
        lui     $t2, 0x1f80
        ori     $t2, $t2, RB_OFF        /* $t2 = &rb[0] */
        addiu   $t6, $t2, 8             /* $t6 = &rb[8] (W = 8) */
        lui     $t8, %hi(STATE_LO + DSM_SP_BAK_OFF)
        addiu   $t8, $t8, %lo(STATE_LO + DSM_SP_BAK_OFF)
        lw      $v0, 0($t2)
        lw      $v1, 4($t2)
        addiu   $t9, $zero, -1          /* 0xFFFFFFFF for row-0 init */
        sw      $v0, 0($t8)
        sw      $v1, 4($t8)
        sw      $t9, 0($t2)
        sw      $t9, 4($t2)

        /* Load first 32 bitstream bits (big-endian) into $t0 */
        lbu     $v0, 0($a0)
        lbu     $v1, 1($a0)
        lbu     $t8, 2($a0)
        lbu     $t9, 3($a0)
        sll     $v0, $v0, 24
        sll     $v1, $v1, 16
        sll     $t8, $t8, 8
        or      $v0, $v0, $v1
        or      $t8, $t8, $t9
        or      $t0, $v0, $t8           /* $t0 = 32-bit MSB-first bit buffer */
        lhu     $t9, 8($a3)             /* sub_off */
        addiu   $a0, $a0, 4
        ori     $t1, $zero, 16          /* c = 16 */
        ori     $t4, $zero, 0xff        /* P = 0xFF */
        addu    $a2, $t9, $a3           /* $a2 = model + sub_off */
        b       msym
        addiu   $t3, $a3, 0xf00         /* $t3 = model + ((P>>4) << 8) */

mesc:   srl     $v0, $t0, 24            /* escape: 8 raw bits -> literal with len 0 */
        sll     $t0, $t0, 8
        addiu   $t1, $t1, -8
        b       mgot + 4
        sll     $v0, $v0, 4

/* Main byte-decode hot loop */
msym:   lbu     $v0, 0($t2)             /* U = byte above (0-wait scratchpad!) */
msym1:  srl     $t8, $t0, 25
        addu    $v0, $v0, $t3
        lbu     $t7, 76($v0)            /* table = map[(P>>4)<<8 | U] */
        andi    $t8, $t8, 0x7e          /* next 6 bits * 2 */
        addu    $t8, $t8, $a3
        addiu   $a1, $a1, 1
        sll     $v0, $t7, 7
        addu    $v0, $v0, $t8
        lh      $v0, 4172($v0)          /* 6-bit primary LUT entry */
        addiu   $t2, $t2, 1
mgot:   bltz    $v0, mspecial
        andi    $v1, $v0, 15            /* code length */
        srl     $t4, $v0, 4             /* literal byte */
        sllv    $t0, $t0, $v1
        subu    $t1, $t1, $v1
        andi    $t3, $v0, 0xf00
        sb      $t4, -1($a1)
        sb      $t4, -1($t2)
        bltz    $t1, mrefill
        addu    $t3, $t3, $a3
mchk:   bne     $t2, $t6, msym1
        lbu     $v0, 0($t2)
mrow:   lui     $t2, 0x1f80             /* wrap to start of row */
        bne     $a1, $t5, msym
        ori     $t2, $t2, RB_OFF

/* Done! Restore 8 saved scratchpad bytes and return */
dret:   lui     $t2, 0x1f80
        ori     $t2, $t2, RB_OFF
        lui     $t8, %hi(STATE_LO + DSM_SP_BAK_OFF)
        addiu   $t8, $t8, %lo(STATE_LO + DSM_SP_BAK_OFF)
        lw      $v0, 0($t8)
        lw      $v1, 4($t8)
        sw      $v0, 0($t2)
        sw      $v1, 4($t2)
        jr      $ra
        nop

mrefill:
        lbu     $v0, 0($a0)             /* 16 more bits */
        lbu     $v1, 1($a0)
        subu    $t9, $zero, $t1
        sll     $v0, $v0, 8
        or      $v0, $v0, $v1
        sllv    $v0, $v0, $t9
        or      $t0, $t0, $v0
        addiu   $a0, $a0, 2
        bne     $t2, $t6, msym
        addiu   $t1, $t1, 16
        b       mrow
        nop

mspecial:
        sll     $t9, $v0, 17
        bltz    $t9, mlong              /* bit 14: code > 6 bits */
        sll     $t9, $v0, 19
        sllv    $t0, $t0, $v1
        bltz    $t9, mesc               /* bit 12: escape */
        subu    $t1, $t1, $v1
        srl     $t8, $v0, 3
        andi    $t8, $t8, 0x3e
        addu    $t8, $t8, $a3
        lhu     $t8, 12($t8)            /* run length */
        addiu   $a1, $a1, -1            /* undo literal pre-increments */
        addiu   $t2, $t2, -1
        andi    $at, $v0, 0x2000        /* 0 = copy from row above, else repeat P */
        sll     $t3, $t4, 8
        or      $t3, $t3, $t4
        sll     $v0, $t3, 16
        or      $t3, $t3, $v0           /* P replicated in all 4 bytes */

mseg:   subu    $v1, $t6, $t2           /* room left in row */
        sltu    $v0, $t8, $v1
        beqz    $v0, 1f
        subu    $t9, $t8, $v1           /* remaining for next row(s) */
        move    $v1, $t8
        move    $t9, $zero
1:      addu    $t7, $t2, $v1           /* segment end in rb */
        srl     $v0, $v1, 2
        sll     $v0, $v0, 2
        bnez    $at, mfill
        addu    $v0, $t2, $v0
        beq     $t2, $v0, 3f
        nop
2:      lwl     $t8, 3($t2)
        lwr     $t8, 0($t2)
        addiu   $t2, $t2, 4
        swl     $t8, 3($a1)
        swr     $t8, 0($a1)
        bne     $t2, $v0, 2b
        addiu   $a1, $a1, 4
3:      beq     $t2, $t7, 5f
        nop
4:      lbu     $t8, 0($t2)
        addiu   $t2, $t2, 1
        sb      $t8, 0($a1)
        bne     $t2, $t7, 4b
        addiu   $a1, $a1, 1
5:      b       mwrap
        lbu     $t4, -1($t2)            /* P = last byte copied */

mfill:  beq     $t2, $v0, 3f
        nop
2:      swl     $t3, 3($t2)
        swr     $t3, 0($t2)
        addiu   $t2, $t2, 4
        swl     $t3, 3($a1)
        swr     $t3, 0($a1)
        bne     $t2, $v0, 2b
        addiu   $a1, $a1, 4
3:      beq     $t2, $t7, mwrap
        nop
4:      sb      $t4, 0($t2)
        addiu   $t2, $t2, 1
        sb      $t4, 0($a1)
        bne     $t2, $t7, 4b
        addiu   $a1, $a1, 1

mwrap:  bne     $t2, $t6, 6f
        move    $t8, $t9
        lui     $t2, 0x1f80
        beq     $a1, $t5, dret
        ori     $t2, $t2, RB_OFF
6:      bnez    $t8, mseg
        nop
        andi    $t3, $t4, 0xf0
        sll     $t3, $t3, 4
        bltz    $t1, mrefill
        addu    $t3, $t3, $a3
        b       msym
        nop

/* Long code (>6 bits): 1-step xvm_sub + canonical fallback */
mlong:  srl     $t8, $v0, 11
        lhu     $t9, 10($a3)
        andi    $t8, $t8, 7
        andi    $at, $t9, 0x8000
        beqz    $at, mlong_canon
        addiu   $t8, $t8, 24
        sll     $t9, $t0, 6
        srlv    $t9, $t9, $t8
        andi    $v0, $v0, 0x7ff
        sll     $v0, $v0, 2
        addu    $v0, $v0, $t9
        sll     $v0, $v0, 1
        addu    $v0, $v0, $a2
        lh      $v0, 0($v0)
        b       mgot
        nop

mlong_canon:
        sll     $t9, $t7, 5
        addu    $t9, $t9, $a2
        lw      $v0, 0($t9)
        lw      $v1, 4($t9)
        srl     $t8, $t0, 20
        andi    $at, $v0, 0xffff
        sltu    $at, $t8, $at
        bnez    $at, mlf
        ori     $t7, $zero, 5
        andi    $at, $v1, 0xffff
        sltu    $at, $t8, $at
        move    $v0, $v1
        bnez    $at, mlf
        ori     $t7, $zero, 4
1:      lw      $v0, 8($t9)
        addiu   $t9, $t9, 4
        andi    $at, $v0, 0xffff
        sltu    $at, $t8, $at
        beqz    $at, 1b
        addiu   $t7, $t7, -1
mlf:    sra     $v0, $v0, 16
        srlv    $t8, $t8, $t7
        sll     $t8, $t8, 1
        addu    $v0, $v0, $t8
        addu    $v0, $v0, $a3
        lh      $v0, 0($v0)
        b       mgot
        nop
