#include "mslug_state.h"

/* The original TPV loader and XA callback each start with a jump
 * to resident code. Use their unreachable tails for the 2 MB draw loop.
 * The split, projection, lookup and draw calls at 0x80023868..88 all
 * pass the same context in s0. The caller advances it at 0x80023890.
 */
        .set    noreorder
        .set    noat
        .section .quad,"ax",@progbits
        .globl  ms1_quad
ms1_quad:
        /* Menus, 8 MB stages, blanks and exhausted runs go to the original split. */
        lui     $t8,0x8020
        lbu     $t0,-0x25e3($t8)
        lw      $t1,0x14($a0)
        bnez    $t0,.Lsplit
        lbu     $t0,-0x25e2($t8)
        sltiu   $t2,$t1,0x7fff
        beqz    $t0,.Lsplit
        lw      $t0,0x1c($a0)
        beqz    $t2,.Lsplit
        srl     $t2,$t1,1
        blez    $t0,.Lsplit
        ori     $t3,$zero,37450
        /* Divide the 15-bit tile ID by 14 once. Keep strip in t2 and row in t3. */
        multu   $t2,$t3
        lw      $a1,0x50($a0)
        lw      $a2,0x34($a0)
        lw      $a3,0x38($a0)
        lw      $t7,0x4c($a0)
        mflo    $t2
        srl     $t2,$t2,18
        sll     $t3,$t2,3
        subu    $t3,$t3,$t2
        sll     $t3,$t3,1
        subu    $t3,$t1,$t3
        li      $t4,14
        subu    $t4,$t4,$t3
        sltu    $t5,$t0,$t4
        beqz    $t5,1f
        addu    $t7,$t7,$a2
        move    $t4,$t0
1:
        /* Limit the run to this strip and build all four 12.4 fixed-point corners. */
        mult    $a1,$t4
        subu    $t0,$t0,$t4
        sw      $t4,0x64($a0)
        sw      $t0,0x1c($a0)
        srl     $a2,$a2,4
        andi    $a2,$a2,0xffff
        srl     $t7,$t7,4
        andi    $t7,$t7,0xffff
        sll     $t0,$a3,12
        lui     $t1,0xffff
        and     $t0,$t0,$t1
        mflo    $a1
        addu    $a1,$a1,$a3
        sll     $a1,$a1,12
        and     $a1,$a1,$t1
        or      $t4,$t0,$a2
        or      $t5,$t0,$t7
        or      $t6,$a1,$a2
        or      $t7,$a1,$t7
        sw      $t4,0x80($a0)
        sw      $t5,0x88($a0)
        sw      $t6,0x90($a0)
        sw      $t7,0x98($a0)
        sh      $zero,0x84($a0)
        sh      $zero,0x8c($a0)
        sh      $zero,0x94($a0)
        sh      $zero,0x9c($a0)
        /* Project three corners together. Preserve V1 and V2 across the extra GTE loads. */
        mfc2    $v0,$2
        mfc2    $v1,$3
        mfc2    $a1,$4
        mfc2    $a2,$5
        mtc2    $t4,$0
        mtc2    $zero,$1
        mtc2    $t5,$2
        mtc2    $zero,$3
        mtc2    $t6,$4
        mtc2    $zero,$5
        addu    $t0,$t8,$t2
        /* Both a direct hit and a return from the miss handler continue at ms1_packet. */
        addiu   $ra,$ra,(0x80026bd8 - 0x80023870)
        /* RTPT. While it runs, look up the slot and compute slot / 14 for slots 0..97. */
        .word   0x4a280030
        lbu     $t0,(STATE_LO + VRAM_TAG_OFF - 0x80200000)($t0)
        li      $t4,293
        multu   $t0,$t4
        lui     $t1,0x8004
        lb      $t1,-0x1f48($t1)
        sltiu   $t4,$t0,98
        addu    $t5,$t8,$t0
        lui     $t6,0x8006
        sll     $a3,$t0,1
        addu    $t6,$t6,$a3
        swc2    $12,0x68($a0)
        swc2    $13,0x6c($a0)
        swc2    $14,0x70($a0)
        mtc2    $t7,$0
        mtc2    $v0,$2
        mtc2    $v1,$3
        mtc2    $a1,$4
        mtc2    $a2,$5
        mflo    $v0
        srl     $v0,$v0,12
        /* RTPS leaves the last corner, depth cue and flags in the same registers as stock. */
        .word   0x4a180001
        ori     $t2,$t2,0x8000
        addiu   $t1,$t1,18
        addu    $t1,$t1,$v0
        sll     $v1,$v0,3
        subu    $v1,$v1,$v0
        sll     $v1,$v1,1
        subu    $t0,$t0,$v1
        addiu   $t0,$t0,1
        lbu     $t8,-0x1014($t8)  /* vblank_cnt */
        swc2    $14,0x74($a0)
        swc2    $8,0xa0($a0)
        cfc2    $v0,$31
        /* A miss still needs the complete eviction and DMA path. */
        beqz    $t4,fn_ms1_lookup
        sw      $v0,0xa4($a0)
        sh      $t2,-0x3968($t6)
        sb      $t8,(STATE_LO + VRAM_TAG_OFF + VRAM_TAG_LOCAL - 0x80200000)($t5)
        sw      $t1,0x58($a0)
        sw      $t0,0x5c($a0)
        jr      $ra
        sw      $t3,0x60($a0)
.Lsplit:
        j       0x8002393c
        nop

        .section .packet,"ax",@progbits
        .globl  ms1_packet
ms1_packet:
        /* Address the 40-byte packet once. Keep the native 768 packet limit. */
        lui     $t8,0x8004
        lw      $t0,-0x1f58($t8)
        lw      $t1,-0x1f74($t8)
        slti    $t2,$t0,768
        beqz    $t2,.Lfull
        li      $t2,40
        multu   $t0,$t2
        lui     $t2,0x8001
        lbu     $t2,0x5db9($t2)
        lw      $t3,0x20($s0)
        sll     $t4,$t1,4
        subu    $t4,$t4,$t1
        sll     $t4,$t4,11
        addu    $t4,$t4,$t8
        mflo    $a1
        addu    $a1,$a1,$t4
        addiu   $a1,$a1,0x6e78
        /* Flashing sprites use palette 256. */
        bnez    $t2,1f
        li      $t4,512
        sll     $t4,$t3,1
1:
        addu    $t4,$t4,$t8
        lhu     $t4,0x6b78($t4)
        lw      $t3,0x58($s0)
        sh      $t4,14($a1)
        sll     $t3,$t3,1
        lui     $t2,0x8006
        addu    $t2,$t2,$t3
        lhu     $t2,-0x3f58($t2)
        lhu     $t3,8($gp)
        sh      $t2,22($a1)
        andi    $t3,$t3,2047
        lw      $t4,0x5c($s0)
        lw      $t5,0x60($s0)
        lw      $t7,0x64($s0)
        sll     $t4,$t4,4
        addiu   $t5,$t5,1
        sll     $t5,$t5,4
        sll     $t7,$t7,4
        lw      $v0,0x68($s0)
        lw      $v1,0x74($s0)
        lw      $a0,0x6c($s0)
        lw      $a2,0x70($s0)
        sw      $v0,8($a1)
        sw      $v1,32($a1)
        sw      $a0,16($a1)
        bnez    $t3,.Lrotated
        sw      $a2,24($a1)
        /* Compare the signed x and y coordinates separately for mirrored sprites. */
        sll     $a0,$v0,16
        sll     $a2,$v1,16
        slt     $a0,$a2,$a0
        sra     $v0,$v0,16
        sra     $v1,$v1,16
        slt     $a2,$v1,$v0
        subu    $t4,$t4,$a0
        subu    $t5,$t5,$a2
        addiu   $t6,$t4,16
        b       .Lcoords
        addu    $t7,$t5,$t7
        /* With rotation, shorten only the far edges by one texel. */
.Lrotated:
        addiu   $t6,$t4,15
        addu    $t7,$t5,$t7
        addiu   $t7,$t7,-1
.Lcoords:
        sh      $t4,0x78($s0)
        sh      $t5,0x7a($s0)
        sh      $t6,0x7c($s0)
        sh      $t7,0x7e($s0)
        sll     $t5,$t5,8
        sll     $t7,$t7,8
        or      $v0,$t4,$t5
        or      $v1,$t6,$t5
        sh      $v0,12($a1)
        sh      $v1,20($a1)
        or      $v0,$t4,$t7
        or      $v1,$t6,$t7
        sh      $v0,28($a1)
        sh      $v1,36($a1)
        /* Link to this buffer's ordering table, preserving both high bytes. */
        lw      $t2,0x54($s0)
        li      $t3,280
        multu   $t1,$t3
        sll     $t2,$t2,2
        addu    $t2,$t2,$t8
        addiu   $t2,$t2,0x6940
        addiu   $t0,$t0,1
        lui     $t3,0xff00
        lw      $t4,0($a1)
        mflo    $t1
        addu    $t2,$t2,$t1
        lw      $t5,0($t2)
        and     $t4,$t4,$t3
        and     $t6,$t5,$t3
        xor     $t5,$t5,$t6
        or      $t5,$t5,$t4
        sw      $t5,0($a1)
        sll     $a1,$a1,8
        srl     $a1,$a1,8
        or      $t6,$t6,$a1
        sw      $t6,0($t2)
        sw      $t0,-0x1f58($t8)
.Lfull:
        j       0x80023890
        nop
