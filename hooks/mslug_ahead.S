    .set noreorder
    .set noat
    .text
    .globl full_ahead
/* Full only. a0 = dcache_get_strip, a1 = MS2P. Walk the same bounded
 * 16-byte queue as MET 80073b74. Slot offsets are in bytes. Each of the
 * first 512 edit records holds one hint in its trailing halfword. */
full_ahead:
    lui $t0,0x8001
    lw $t1,0x1d90($t0)
    addiu $t0,$t0,0x0844
    subu $t2,$t1,$t0
    addiu $t2,$t2,-16
    sltiu $t2,$t2,3345
    beqz $t2,quit
    andi $t3,$t1,15
    addiu $t3,$t3,-4
    bnez $t3,quit
    nop
    addiu $sp,$sp,-40
    sw $ra,36($sp)
    sw $s0,32($sp)
    sw $s1,28($sp)
    sw $s2,24($sp)
    sw $s3,20($sp)
    sw $s4,16($sp)
    move $s0,$t0
    move $s1,$t1
    move $s2,$a0
    move $s3,$a1
    lui $s4,0x801f
    ori $s4,$s4,0xda00
/* Check the source tag before trying the target. A zero low field
 * means no hint. The packer checks every strip number against this bank. */
loop:
    lhu $t0,6($s0)
    addiu $s0,$s0,16
    andi $t1,$t0,1022
    sll $t1,$t1,2
    addu $t1,$t1,$s3
    lhu $t1,338($t1)
    srl $t0,$t0,10
    srl $t2,$t1,11
    bne $t0,$t2,next
    andi $a0,$t1,2047
    beqz $a0,next
    addiu $a0,$a0,-1
    addu $t2,$a0,$s4
    lbu $t2,0x300($t2)
    addiu $t0,$zero,255
    bne $t0,$t2,next
    lui $t1,0x1f80
    /* Leave 135 lines for a final decode and the GPU fence. */
    lhu $t1,0x1110($t1)
    lhu $t2,0x26($s4)
    nop
    subu $t0,$t1,$t2
    andi $t0,$t0,65535
    sltiu $t0,$t0,390
    beqz $t0,done
    nop
    jalr $s2
    addiu $a1,$zero,1
    beqz $v0,next
    lw $t0,0x15f8($s4)
    nop
    addiu $t0,$t0,1
    sw $t0,0x15f8($s4)
next:
    bne $s0,$s1,loop
    nop
done:
    lw $ra,36($sp)
    lw $s0,32($sp)
    lw $s1,28($sp)
    lw $s2,24($sp)
    lw $s3,20($sp)
    lw $s4,16($sp)
    addiu $sp,$sp,40
quit:
    jr $ra
    nop
    .globl full_ahead_end
full_ahead_end:
