    .set noreorder
    .set noat
    .text
    .globl boat_start
/* Mission 5 after the read. Predict several strips from one pose.
 * Check the time before every decode, then run the normal hints.
 * The queue holds up to 210 records at 0x80010844, as in MET. */
boat_start:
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
    addiu $sp,$sp,-48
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
/* Each bucket holds a slot offset and a list offset. Verify the full
 * slot before following the offset. Strip IDs are one-based. */
loop:
    lhu $t0,6($s0)
    addiu $s0,$s0,16
    lw $t3,28($s3)
    srl $t1,$t0,3
    xor $t1,$t0,$t1
    andi $t1,$t1,126
    sll $t1,$t1,1
    addu $t3,$t3,$s3
    addiu $t3,$t3,boat_end-boat_start
    addu $t1,$t1,$t3
    lhu $t2,0($t1)
    lhu $t1,2($t1)
    bne $t2,$t0,next
    nop
    beqz $t1,next
    addu $t1,$t1,$t3
step:
    lhu $a0,0($t1)
    addiu $t1,$t1,2
    beqz $a0,next
    addiu $a0,$a0,-1
    sw $t1,40($sp)
    addu $t2,$a0,$s4
    lbu $t2,0x300($t2)
    addiu $t0,$zero,255
    bne $t0,$t2,again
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
    beqz $v0,again
    lw $t0,0x15f8($s4)
    nop
    addiu $t0,$t0,1
    sw $t0,0x15f8($s4)
again:
    lw $t1,40($sp)
    b step
    nop
next:
    bne $s0,$s1,loop
    nop
done:
    move $a0,$s2
    move $a1,$s3
    lw $ra,36($sp)
    lw $s0,32($sp)
    lw $s1,28($sp)
    lw $s2,24($sp)
    lw $s3,20($sp)
    lw $s4,16($sp)
    addiu $sp,$sp,48
quit:
    lw $t9,28($a1)
    nop
    addu $t9,$a1,$t9
    addiu $t9,$t9,boat_end-boat_start
    lhu $t9,256($t9)
    nop
    addu $t9,$t9,$a1
    jr $t9
    nop
    .globl boat_end
boat_end:
