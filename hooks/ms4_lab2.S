/* Independent MS4A or MS4S strip. a0 = destination, a1 = tables, a2 = stream.
 * 896 halfwords, four per row. No scratchpad or callee-saved registers. */
        .set noreorder
        .text
        .globl ms4_decode
ms4_decode:
        lhu     $a3, 0($a2)
        addiu   $t0, $a0, 1792
        addu    $a3, $a3, $a2
        addiu   $a2, $a2, 2
        move    $t1, $zero
next:
        lbu     $t2, 0($a2)
#ifdef MS4S
        addiu   $a2, $a2, 1
        sltiu   $t4, $t2, 192
        beqz    $t4, run
        sll     $t5, $t2, 1
        addu    $t3, $t5, $a1
#else
        srl     $t3, $t1, 12
        sll     $t4, $t3, 1
        addu    $t3, $t3, $t4
        sltiu   $t4, $t2, 192
        addiu   $a2, $a2, 1
        beqz    $t4, run
        sll     $t5, $t2, 1
        sll     $t3, $t3, 7
        addu    $t3, $t3, $t5
        addu    $t3, $t3, $a1
#endif
        lhu     $t1, 0($t3)
        addiu   $a0, $a0, 2
        bne     $a0, $t0, next
        sh      $t1, -2($a0)
        jr      $ra
        nop
run:
        addu    $t5, $t5, $a0
        sltiu   $t4, $t2, 224
        bnez    $t4, zero_run
        sltiu   $t4, $t2, 240
        bnez    $t4, copy_run
        addiu   $t6, $a0, -8
        addiu   $t5, $t5, -478
        move    $t6, $a3
        subu    $t3, $t5, $a0
        b       copy
        addu    $a3, $a3, $t3
copy_run:
        addiu   $t5, $t5, -446
copy:
        lhu     $t1, 0($t6)
        addiu   $t6, $t6, 2
        addiu   $a0, $a0, 2
        bne     $a0, $t5, copy
        sh      $t1, -2($a0)
        bne     $a0, $t0, next
        nop
        jr      $ra
        nop
zero_run:
        addiu   $t5, $t5, -382
zero_loop:
        addiu   $a0, $a0, 2
        bne     $a0, $t5, zero_loop
        sh      $zero, -2($a0)
        bne     $a0, $t0, next
        move    $t1, $zero
        jr      $ra
        nop

        .globl ms4_end
ms4_end:
