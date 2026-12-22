/* DSM3 for 16 x 224 strips. Keep the current eight bytes in scratchpad.
 * A copy from above just advances the cursor. Commit two aligned words
 * per row in either scan direction. The caller saves the two words.
 *
 * a0 stream, a1 row output, a2 subtable base, a3 model, at row stride
 * t0 MSB-first window, t1 available bits minus 16, t2 cursor, t3 context
 * t4 previous byte, t5 stop address, t6 scratch end, t8 remaining run
 */
    .set noreorder
    .set noat
    .text
    .globl dsm2_dec, dsm2_end
dsm2_dec:
    xori    $v0,$a0,1
    lb      $v0,0($v0)
    addiu   $a0,$a0,1
    addu    $t5,$a1,$a2
    bgez    $v0,forward
    addiu   $at,$zero,8
    addiu   $at,$zero,-8
    addiu   $t5,$a1,-8
    addu    $a1,$t5,$a2
forward:
    andi    $t7,$a0,1
    subu    $a0,$a0,$t7
    lhu     $v0,0($a0)
    lhu     $v1,2($a0)
    sll     $v0,$v0,16
    or      $t0,$v0,$v1
    sll     $t7,$t7,3
    addiu   $t1,$zero,16
    subu    $t1,$t1,$t7
    lhu     $a2,8($a3)
    sllv    $t0,$t0,$t7
    addu    $a2,$a2,$a3
    addiu   $a0,$a0,4
    lui     $t6,0x1f80
    addiu   $t6,$t6,0x308
    addiu   $v0,$zero,-1
    sw      $v0,-8($t6)
    sw      $v0,-4($t6)
    addiu   $t4,$zero,255
    addiu   $t2,$t6,-8
    b       symbol
    addiu   $t3,$a3,4096

refill:
    lhu     $v0,0($a0)
    subu    $t7,$zero,$t1
    sllv    $v0,$v0,$t7
    or      $t0,$t0,$v0
    addiu   $t1,$t1,16
    addiu   $a0,$a0,2
symbol:
    lbu     $v0,0($t2)
lookup:
    srl     $t7,$t0,25
    addu    $v0,$v0,$t3
    lbu     $v0,12($v0)
    andi    $t7,$t7,126
    addu    $t7,$t7,$a3
    sll     $v0,$v0,7
    addu    $v0,$v0,$t7
    lh      $v0,4364($v0)
    addiu   $t2,$t2,1
entry:
    bltz    $v0,special
    andi    $v1,$v0,15
    srl     $t4,$v0,4
    sllv    $t0,$t0,$v1
    subu    $t1,$t1,$v1
literal:
    andi    $t3,$v0,0xf00
    sb      $t4,-1($t2)
    beq     $t2,$t6,commit
    addu    $t3,$t3,$a3
    bgez    $t1,lookup
    lbu     $v0,0($t2)
    b       refill
    nop

commit:
    lw      $v0,-8($t6)
    lw      $v1,-4($t6)
    sw      $v0,0($a1)
    sw      $v1,4($a1)
    addu    $a1,$a1,$at
    beq     $a1,$t5,done
    addiu   $t2,$t6,-8
    addiu   $t3,$a3,4096
    bgez    $t1,symbol
    nop
    b       refill
    nop

special:
    sll     $t9,$v0,17
    bltz    $t9,subtable
    sll     $t9,$v0,19
    sllv    $t0,$t0,$v1
    bltz    $t9,escape
    subu    $t1,$t1,$v1
    addiu   $t2,$t2,-1
    srl     $t8,$v0,4
    andi    $t8,$t8,255
    addiu   $t8,$t8,1
    andi    $t9,$v0,8192
segment:
    /* For copies the previous row is already in place. Repeats
     * replace only the part of this row covered by the run. */
    addu    $t7,$t2,$t8
    subu    $t8,$t7,$t6
    beqz    $t9,copied
    nop
    bltz    $t8,fill
    move    $v0,$t7
    move    $v0,$t6
fill:
    sb      $t4,0($t2)
    addiu   $t2,$t2,1
    bne     $t2,$v0,fill
    nop
copied:
    bgez    $t8,run_row
    nop
    move    $t2,$t7
    lbu     $t4,-1($t2)
    nop
    andi    $t3,$t4,240
    sll     $t3,$t3,4
    bgez    $t1,symbol
    addu    $t3,$t3,$a3
    b       refill
    nop
run_row:
    lw      $v0,-8($t6)
    lw      $v1,-4($t6)
    sw      $v0,0($a1)
    sw      $v1,4($a1)
    addu    $a1,$a1,$at
    beq     $a1,$t5,done
    addiu   $t2,$t6,-8
    bgtz    $t8,segment
    lbu     $t4,-1($t6)
    addiu   $t3,$a3,4096
    bgez    $t1,symbol
    nop
    b       refill
    nop
done:
    jr      $ra
    nop

escape:
    srl     $t4,$t0,24
    sll     $t0,$t0,8
    addiu   $t1,$t1,-8
    b       literal
    sll     $v0,$t4,4
subtable:
    srl     $t7,$v0,11
    andi    $t7,$t7,7
    addiu   $t7,$t7,24
    sll     $t9,$t0,6
    srlv    $t9,$t9,$t7
    andi    $v0,$v0,2047
    sll     $v0,$v0,1
    addu    $v0,$v0,$t9
    sll     $v0,$v0,1
    addu    $v0,$v0,$a2
    lh      $v0,0($v0)
    b       entry
    nop
dsm2_end:
