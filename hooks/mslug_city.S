    .set noreorder
    .set noat
    .text
    .globl city_start
/* Mission 5 opening. Run after DrawOTag, then continue to the normal
 * prefetcher with a0 and a1 intact. The tag's high bit still identifies
 * strips used by this display list. Change only the eviction scores.
 * DC slots 32..73 are unused in this area. dcache_flush sets all 84
 * history bytes to 255 before the first frame. */
city_start:
    lw    $t9,28($a1)
    lui   $t0,0x8006
    addu  $t9,$t9,$a1
    addiu $t6,$t9,city_end-city_start
    lui   $t1,0x8020
    lw    $t2,-0x1014($t1)       /* vblank_cnt */
    addiu $t5,$t1,-0x18e4       /* vram_used */
    addiu $t1,$t1,-0x256c       /* dc_strip + 64 bytes */
    lhu   $t7,0($t6)
    lh    $t8,2($t6)
    addu  $t7,$t7,$t0
    addu  $t8,$t8,$a1           /* class nibbles in SEL padding */
loop:
    lhu   $t3,-0x3968($t0)
    lbu   $t4,0($t1)
    andi  $t9,$t3,32768
    bnez  $t9,fresh
    andi  $t3,$t3,32767
    sltiu $t9,$t4,31
    beqz  $t9,next
    addiu $t4,$t4,1
    b     rank
    nop
fresh:
    move  $t4,$zero
rank:
    sb    $t4,0($t1)
    sltiu $t9,$t3,1024
    beqz  $t9,score
    move  $v0,$zero
    srl   $v1,$t3,1
    addu  $v0,$t8,$v1
    lbu   $v0,0($v0)
    andi  $t3,$t3,1
    sll   $t3,$t3,2
    srlv  $v0,$v0,$t3
    andi  $v0,$v0,15
    sll   $v0,$v0,5
score:
    addu  $v0,$v0,$t4
    addu  $v0,$v0,$t6
    lbu   $t9,4($v0)
    nop
    subu  $t9,$t2,$t9
    sb    $t9,0($t5)
next:
    addiu $t0,$t0,2
    addiu $t5,$t5,1
    bne   $t0,$t7,loop
    addiu $t1,$t1,1
    addiu $t6,$t6,516
    jr    $t6
    nop
    .globl city_end
city_end:
