.text
.set noreorder
.set noat
.globl full_hud
full_hud:
    /* MET 80022e80. The caller checked that the previous FIX list
     * has 1..766 tiles. The original compares signed halfwords
     * with unsigned x and y, so neither may have bit 15 set. */
    lui     $t0,0x8004
    lw      $t1,-0x1f74($t0)
    or      $t2,$s1,$s2
    andi    $t2,$t2,0x8000
    bnez    $t2,done
    xori    $t1,$t1,1
    sll     $t2,$t1,1
    addu    $t1,$t1,$t2
    sll     $t1,$t1,12
    lui     $t2,0x8005
    addu    $t1,$t1,$t2
    addiu   $t0,$t0,-0x1ef0
    addu    $t3,$t0,$a1
    sll     $t4,$s2,16
    andi    $t5,$s1,0xffff
    or      $t4,$t4,$t5
    li      $t5,1
loop:
    /* Each aligned word holds x and y. The second read for an
     * odd count stays inside the 768 records. Only mark live slots. */
    lw      $v0,0x6088($t1)
    lw      $v1,0x6098($t1)
    bne     $v0,$t4,second
    addiu   $t0,$t0,1
    sb      $t5,-1($t0)
second:
    beq     $t0,$t3,done
    addiu   $t1,$t1,32
    bne     $v1,$t4,next
    addiu   $t0,$t0,1
    sb      $t5,-1($t0)
next:
    bne     $t0,$t3,loop
    nop
done:
    /* Leave a3 zero. The normal tail emits the tile once into the
     * other page, independently of how many matches we flagged. */
    j       0x80022f24
    nop
.globl full_hud_end
full_hud_end:
