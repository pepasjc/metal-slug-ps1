/* Apply a sorted command list [t0,t1) to the strip at a0. */
command:
    lhu     $t2,0($t0)
    addiu   $t0,$t0,2
    srl     $v0,$t2,8
    sll     $v0,$v0,7
    addu    $a1,$a0,$v0
    andi    $v1,$t2,255
    addiu   $at,$v1,-255
    beqz    $at,reverse
    sll     $v1,$v1,3
    /* XOR with 16 rows of previously reconstructed output. */
    addu    $a2,$a0,$v1
    addiu   $a3,$a1,128
patch:
    lw      $t2,0($a2)
    lw      $t3,4($a2)
    lw      $t4,0($a1)
    lw      $t5,4($a1)
    xor     $t2,$t2,$t4
    xor     $t3,$t3,$t5
    sw      $t2,0($a1)
    sw      $t3,4($a1)
    addiu   $a1,$a1,8
    bne     $a1,$a3,patch
    addiu   $a2,$a2,8
    b       check
    nop
reverse:
    addiu   $a2,$a1,120
    addiu   $a3,$a1,64
swap:
    lw      $t2,0($a2)
    lw      $t3,4($a2)
    lw      $t4,0($a1)
    lw      $t5,4($a1)
    sw      $t2,0($a1)
    sw      $t3,4($a1)
    sw      $t4,0($a2)
    sw      $t5,4($a2)
    addiu   $a1,$a1,8
    bne     $a1,$a3,swap
    addiu   $a2,$a2,-8
check:
    bne     $t0,$t1,command
    nop
