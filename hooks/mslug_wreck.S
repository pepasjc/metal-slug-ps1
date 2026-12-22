    .text
    .set noreorder
    .set noat
    .globl full_wreck
/* Final area only. Slots 7196 and 7199 precede the two wrecks.
 * Keep the decoder and pack arguments intact for the usual hints.
 * After this routine come the second list offset, the fallback offset
 * and two zero-terminated lists of one-based strip numbers. */
full_wreck:
    lw      $t0,28($a1)
    lui     $t1,0x8001
    lw      $t2,0x1d90($t1)
    addiu   $t1,$t1,0x0844
    subu    $t3,$t2,$t1
    addiu   $t3,$t3,-16
    sltiu   $t4,$t3,3345
    beqz    $t4,done
    andi    $t3,$t3,15
    bnez    $t3,done
    addu    $t0,$t0,$a1
    addiu   $t0,$t0,full_wreck_end-full_wreck
scan:
    lhu     $t3,6($t1)
    addiu   $t1,$t1,16
    addiu   $t4,$t3,-14392
    beqz    $t4,prepare
    addiu   $t5,$t0,4
    addiu   $t4,$t3,-14398
    beqz    $t4,second
    lhu     $t6,0($t0)
    bne     $t1,$t2,scan
    nop
    lhu     $t6,2($t0)
    nop
    addu    $t0,$t0,$t6
    jr      $t0
    nop
second:
    nop                         /* lhu in the taken branch delay slot */
    addu    $t5,$t0,$t6
prepare:
    lui     $t0,0x801f
    ori     $t0,$t0,0xda00
    lbu     $t1,0x15ec($t0)
    li      $t2,255
next:
    lhu     $t3,0($t5)
    addiu   $t5,$t5,2
    beqz    $t3,done
    addiu   $t3,$t3,-1
    addu    $t4,$t0,$t3
    lbu     $t4,0x300($t4)
    lui     $t6,0x1f80
    beq     $t4,$t2,missing
    addu    $t4,$t4,$t0
    b       next
    sb      $t1,0xd1c($t4)      /* Refresh age without marking a draw. */
missing:
    lhu     $t1,0x1110($t6)
    lhu     $t2,0x26($t0)
    lhu     $t4,0x2c($t0)
    subu    $t1,$t1,$t2
    andi    $t1,$t1,65535
    sltiu   $t1,$t1,300
    beqz    $t1,done
    addu    $t4,$t4,$t0
    /* The demand path can fence when all DMA sources are pending.
     * Require at least one free slot before issuing a single upload. */
free:
    beq     $t0,$t4,done
    nop
    lbu     $t2,0xd80($t0)
    addiu   $t0,$t0,1
    bnez    $t2,free
    nop
    sll     $t1,$t3,3
    subu    $t1,$t1,$t3
    sll     $t1,$t1,1
    addiu   $sp,$sp,-128
    sw      $ra,120($sp)
    addiu   $a0,$sp,16
    lui     $t9,0x8002
    ori     $t9,$t9,0x3b38
    jalr    $t9
    sw      $t1,0x14($a0)
    lw      $ra,120($sp)
    addiu   $sp,$sp,128
done:
    jr      $ra
    nop
    .globl full_wreck_end
full_wreck_end:
