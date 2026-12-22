    .set noreorder
    .set noat
    .text
    .globl msn3_decode
/* Cold MS3D bank, a0=stream, a1=destination, a2=1792, a3=section.
 * t0=bits, t1=bit count modulo 32, t2=twice the ANS state
 * t3,t4=overlapping windows onto the preceding row in t8,t9
 * t6=output, t7=left pixel. Each signed halfword packs a color or
 * escape in bits 11..15, base state in 6..10 and shift in 0..4. */
    .macro advance
    sllv    $at,$t5,$v1
    nor     $at,$at,$zero
    and     $at,$at,$t0
    srlv    $t0,$t0,$v1
    andi    $t2,$v1,1984
    srl     $t2,$t2,6
    addu    $t2,$t2,$at
    sll     $t2,$t2,1
    subu    $t1,$t1,$v1
    bgez    $v1,2f
    srl     $t7,$v1,11
    andi    $t7,$t0,15
    srl     $t0,$t0,4
    addiu   $t1,$t1,-4
2:
    .endm

/* Start the lookup for this pixel before consuming the previous
 * transition. The three neighbors above are already known. */
    .macro P k
    .if \k < 6
    srl     $v0,$t3,4*\k
    .else
    srl     $v0,$t4,4*(\k-6)
    .endif
    andi    $v0,$v0,4095
    addu    $v0,$v0,$a1
    lbu     $v0,0($v0)
    .if \k
    advance
    .else
    move    $t6,$zero
    .endif
    sll     $v0,$v0,4
    addu    $v0,$v0,$t7
    addu    $v0,$v0,$a1
    lbu     $v0,4096($v0)
    andi    $t1,$t1,31
    sltiu   $at,$t1,9
    .if \k
    sll     $v1,$t7,4*(\k-1)
    or      $t6,$t6,$v1
    .endif
    beqz    $at,1f
    addu    $v1,$t2,$a1
    lhu     $at,0($a2)
    addiu   $a2,$a2,2
    sllv    $at,$at,$t1
    or      $t0,$t0,$at
    addiu   $t1,$t1,16
1:
    sll     $v0,$v0,6
    addu    $v0,$v0,$v1
    lh      $v1,8192($v0)
    .endm
msn3_decode:
    move    $a2,$a0
    move    $a0,$a1
    addiu   $a1,$a3,4
    lhu     $t0,0($a2)
    addiu   $a3,$a0,1792
    addiu   $a2,$a2,2
    andi    $t2,$t0,31
    sll     $t2,$t2,1
#ifdef MSN4
    /* The hook saves the two scratchpad words at 0x1f800300.
     * Header bits 5..8 count the halfword commands after the header. */
    srl     $v0,$t0,4
    andi    $v0,$v0,30
    lui     $v1,0x1f80
    sw      $a2,0x300($v1)
    addu    $a2,$a2,$v0
    sw      $a2,0x304($v1)
    srl     $t0,$t0,9
    addiu   $t1,$zero,7
#else
    srl     $t0,$t0,5
    addiu   $t1,$zero,11
#endif
    addiu   $t5,$zero,-1
    move    $t8,$zero
    move    $t9,$zero
row:
    sll     $t3,$t8,4
    srl     $t4,$t8,20
    sll     $at,$t9,12
    or      $t4,$t4,$at
    move    $t7,$zero
half:
    /* States 8..30 in the transparent context emit eight zeroes. */
    andi    $at,$t4,65535
    or      $at,$at,$t3
    or      $at,$at,$t7
    bnez    $at,pixels
    addiu   $v1,$t2,-16
    sltiu   $at,$v1,46
    beqz    $at,pixels
    move    $t6,$zero
    b       store
    move    $t2,$v1
pixels:
    P 0
    P 1
    P 2
    P 3
    P 4
    P 5
    P 6
    P 7
    nop
    advance
    sll     $at,$t7,28
    or      $t6,$t6,$at
store:
    sw      $t6,0($a0)
    addiu   $a0,$a0,4
    subu    $at,$a3,$a0
    andi    $at,$at,4
    beqz    $at,nextrow
    srl     $t3,$t8,28
    sll     $at,$t9,4
    or      $t3,$t3,$at
    b       half
    srl     $t4,$t9,20
nextrow:
    lw      $t8,-8($a0)
    bne     $a0,$a3,row
    move    $t9,$t6
#ifdef MSN4
    lui     $v1,0x1f80
    lw      $t0,0x300($v1)
    lw      $t1,0x304($v1)
    addiu   $a0,$a0,-1792
    beq     $t0,$t1,done
    nop
#include "mslug_predict.inc"
done:
#endif
    jr      $ra
    nop
    .globl msn3_end
msn3_end:
