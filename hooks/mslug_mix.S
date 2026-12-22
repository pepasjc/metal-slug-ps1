/* The first word after DSM3's magic is its byte length. Later offsets
 * point into MS4A or MS4S. The row decoder starts at ms4_end. */
        .set noreorder
        .text
        .globl mixed_decode
mixed_decode:
        lw      $t0, 4($a3)
        subu    $t1, $a0, $a3
        sltu    $t1, $t1, $t0
        bnez    $t1, ms4_end
        nop
        move    $a2, $a0
        move    $a0, $a1
        addu    $a1, $a3, $t0
#include "ms4_lab2.S"
