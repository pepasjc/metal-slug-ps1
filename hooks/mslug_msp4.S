/* Hot MS3D bank. Offsets into the MSP4 prefix select a prediction
 * record. All other offsets go straight to the embedded decoder. */
    .set noreorder
    .set noat
    .text
    .globl msp4_decode
msp4_decode:
    lw      $t0,4($a3)
    subu    $t1,$a0,$a3
    sltu    $t1,$t1,$t0
    beqz    $t1,msp4_end
    addu    $a3,$a3,$t0
    lw      $t2,0($a0)
    addiu   $sp,$sp,-16
    sw      $ra,0($sp)
    sw      $a1,4($sp)
    addiu   $t0,$a0,4
    sw      $t0,8($sp)
    srl     $t1,$t2,24
    sll     $t1,$t1,1
    addu    $t1,$t1,$t0
    sw      $t1,12($sp)
    sll     $t2,$t2,8
    srl     $t2,$t2,8
    bal     msp4_end
    addu    $a0,$a3,$t2
    lw      $ra,0($sp)
    lw      $a0,4($sp)
    lw      $t0,8($sp)
    lw      $t1,12($sp)
    addiu   $sp,$sp,16
#include "mslug_predict.inc"
    jr      $ra
    nop
    .globl msp4_end
msp4_end:
