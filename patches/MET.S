/* Release 1.0, SLPS-00950, MET.EXE. Each section names its destination in RAM. */
.set noreorder
.set noat

.section .p80021DBC,"ax"
/* Main loop. Draw and pace the frame */
    jal 0x801FC9B0    /* hook_vsync_frame */

.section .p80021E34,"ax"
/* Remove the draw call after the buffer swap */
    nop

.section .p800222BC,"ax"
/* Read a file */
    j 0x801FBEEC    /* hook_cd_load_file */
    nop

.section .p8002366C,"ax"
/* Read a sprite offset */
    j 0x80023BF0    /* ms1_sel_offset */

.section .p80023850,"ax"
/* Draw a run of tiles */
    j 0x80023C0C    /* ms1_tile_run */

.section .p80023868,"ax"
/* Draw one tile */
    jal 0x80025990    /* ms1_quad */

.section .p80023B38,"ax"
/* Look up a strip in VRAM */
    j 0x801FBBF0    /* hook_vram_cache_lookup */
    nop

.section .p80025988,"ax"
/* Load a background change */
    j 0x801FC538    /* hook_tpv_load */
    nop

.section .p80026874,"ax"
/* COMMON.VB read buffer */
    lui $a1, 0x8015

.section .p800268AC,"ax"
/* COMMON.VB transfer source */
    lui $a0, 0x8015

.section .p80026960,"ax"
/* Stage sound bank read buffer */
    lui $a1, 0x8016

.section .p800269AC,"ax"
/* Stage sound bank transfer source */
    lui $a0, 0x8016

.section .p80026B34,"ax"
/* XA drive mode 48h */
    addiu $v0, $zero, 0x48

.section .p80026BD0,"ax"
/* VBlank callback, music loops */
    j 0x801FCF40    /* hook_xa_loop_tick */
    nop

.section .p80063398,"ax"
/* Mission title. Queue the announcer after the last letter */
    bne $8, $2, .+12
    addiu $t0, $zero, 0xe
    addiu $t0, $zero, 0x12
    lbu $v0, 0x21($s6)
    nop
    bne $2, $8, .+32
    nop
    lui $s1, 0x8006
    addiu $s1, $s1, 0x3498
    sw $s1, ($s6)
    lbu $a0, -0x7f4a($s7)
    j 0x80026E64
    addiu $a0, $a0, 0x131

.section .p8006345C,"ax"
/* Completion title. One voice for all missions */
    bne $2, $8, .+12
    addiu $t0, $zero, 0x11
    addiu $t0, $zero, 0x15
    lbu $v0, 0x21($s6)
    nop
    bne $2, $8, .+32
    nop
    lui $s1, 0x8006
    addiu $s1, $s1, 0x3498
    sw $s1, ($s6)
    nop
    j 0x80026E64
    addiu $a0, $zero, 0x137

.section .p8006EC4C,"ax"
/* Draw the background layers */
    jal 0x801F9E18    /* ms1_draw_layers */

.section .p80070938,"ax"
/* Start Arcade Mission */
    j 0x801FA218    /* ms1_mission1_hook */
    nop

.section .p80071A04,"ax"
/* Return to the title */
    j 0x801FA1C8    /* ms1_arcade_exit_hook */
    nop

.section .p800732CC,"ax"
/* Main menu text, unlocked version */
    lui $s1, 0x8020
    addiu $s1, $s1, -0x2ad8

.section .p800732E8,"ax"
/* Main menu text */
    lui $s1, 0x8020
    addiu $s1, $s1, -0x2a28

.section .p80073AA0,"ax"
/* Clear the strip cache, second entry */
    j 0x801F9DBC    /* hook_vram_cache_flush_alt */
    nop

.section .p80073FC8,"ax"
/* Clear the strip cache */
    j 0x801F9DB4    /* hook_vram_cache_flush */
    nop

.section .p800749A4,"ax"
/* Animation interpreter draw */
    j 0x80023B78    /* ms1_anim_draw */

.section .p800778A8,"ax"
/* Main menu text after returning */
    lui $v0, 0x8020
    addiu $v0, $v0, -0x2ad8
    beq $2, $16, .+32
    lui $v0, 0x8020
    addiu $v0, $v0, -0x2a28

.section .p8007B6F0,"ax"
/* Shoot button of each player. The delay slot is the original nop */
    jal 0x80073AA8

.section .p8008C488,"ax"
/* Pause menu */
    j 0x801FA170    /* ms1_pause_hook */
    nop

.section .p800A1FE0,"ax"
/* Shoot button of the mounted gun */
    jal 0x8007BD68    /* ms1_autofire_gun */

.section .p800AA0DC,"ax"
/* Length of the vehicle muzzle flash */
    ori $v0, $zero, 7

.section .p800AA270,"ax"
/* Shoot button of the Slug's vulcan */
    jal 0x8007BD68    /* ms1_autofire_gun */

.section .p800AA35C,"ax"
/* The same with the other vulcan setting */
    jal 0x8007BD68    /* ms1_autofire_gun */

.section .p800AC384,"ax"
/* After a map change */
    jal 0x801F9D90    /* ms1_after_reload */

.section .p800C6504,"ax"
/* Falling soldier script */
    lui $s0, 0x8002
    addiu $s0, $s0, 0x3b40

.section .p800C6564,"ax"
/* Scale of the carried soldier */
    addiu $t1, $zero, -1

.section .p800EB214,"ax"
/* Clear the bonus panel */
    jal 0x80023D94    /* ms1_clear_bonus_panel */

.section .p800EB924,"ax"
/* Mission clear */
    j 0x801FA278    /* ms1_mission_clear_hook */
    nop

.section .p800F5C1C,"ax"
/* Camera trigger, 8 MB Full only */
    lbu $t0, 0x99($s6)
    lhu $v0, 0x72($s6)
    lhu $v1, -0x7f92($s7)
    beq $8, $0, .+48
    lui $t0, 0x8020
    sltu $v0, $v1, $v0
    lbu $v1, -0x25e7($t0)
    lbu $t0, -0x1026($t0)
    nop
    and $v1, $v1, $t0
    andi $v1, $v1, 1
    xor $v0, $v0, $v1
    sll $t0, $v0, 4
    jr $ra
    or $v0, $v0, $t0
    jr $ra
    addu $v0, $zero, $zero

/* Sound table at 0x800FC3CC. Each halfword holds the program and note of one command. */
.section .p800FC414,"a"
    .half 0x1246

.section .p800FC422,"a"
    .half 0x123F

.section .p800FC428,"a"
    .half 0x123C

.section .p800FC43A,"a"
    .half 0x124A, 0x124B, 0x114A

.section .p800FC456,"a"
    .half 0x1246

.section .p800FC45C,"a"
    .half 0x0642

.section .p800FC494,"a"
    .half 0x0643

.section .p800FC4A0,"a"
    .half 0x114B

.section .p800FC508,"a"
    .half 0x1240

.section .p800FC518,"a"
    .half 0x123D

.section .p800FC536,"a"
    .half 0x1247

.section .p800FC53E,"a"
    .half 0x123E

.section .p800FC542,"a"
    .half 0x1248

.section .p800FC552,"a"
    .half 0x1249

.section .p800FC62E,"a"
    .half 0x124C, 0x124C, 0x124C, 0x124C, 0x124C, 0x124C
