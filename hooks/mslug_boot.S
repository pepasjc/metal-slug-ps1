/* Boot utilities & fast 32-bit memory routines for Metal Slug PS1 Restored.
 *
 * Linked inside resident RAM (0x801F9D90..0x801FD9FF).
 * The tiny boot copier stub itself is assembled directly at 0x800FCA00 by build.py.
 */
#include "mslug_state.h"

        .set    noreorder
        .set    noat
        .section .text.util, "ax"
        .globl  psx_flush_cache, fast_memcpy32, fast_fill
        .globl  hook_vram_cache_flush, hook_vram_cache_flush_alt
        .globl  ms1_menu_open_ex, ms1_menu_main_draw, ms1_menu_ex_draw, ms1_menu_ex_close
        .globl  ms1_menu_ex_item0, ms1_menu_ex_item1, ms1_menu_ex_item2, ms1_menu_ex_item3, ms1_menu_ex_noop
        .globl  ms1_menu_load_game, ms1_menu_open_ach, ms1_menu_close_ach, ms1_menu_ach_draw
        .globl  ms1_pause_hook, ms1_arcade_exit_hook, ms1_mission1_hook, ms1_mission_clear_hook
        .globl  ex_bios_open, ex_bios_read, ex_bios_write, ex_bios_close

/* On 2 MB the loader flushes tags when Full replaces a bank. Optimal
 * and Off keep the same bank. Page changes still invalidate every tag. */
        .globl ms1_after_reload
ms1_after_reload:
        lui     $a0,0x8020
        lbu     $v0,-0x25e3($a0)   /* ram8_stage_active */
        lbu     $v1,-0x25e2($a0)   /* cur_stage */
        bnez    $v0,hook_vram_cache_flush
        nop
        beqz    $v1,hook_vram_cache_flush
        nop
        jr      $ra
        nop

/* void hook_vram_cache_flush(void) — hooked at 0x80073FC8.
 * Preserves ALL registers except $a0, $v0, $v1 (exact stock ABI for 68k callers!).
 */
hook_vram_cache_flush:
        lui     $a0, 0x8004
        sh      $zero, -8058($a0)       /* 0x8003E086 (VRAM_CURSOR) = 0 */
        /* fall through to hook_vram_cache_flush_alt */

/* void hook_vram_cache_flush_alt(void) — hooked at 0x80073AA0 (inside 0x80073A94).
 * Preserves ALL registers except $a0, $v0, $v1 (exact stock ABI for 68k callers!).
 * Fills VRAM_SLOT_STRIP (0x8005C698, 0x62 halfwords) with 0x7FFF (unused sentinel)
 * and fills the active strip tag array with 0xFF.
 */
hook_vram_cache_flush_alt:
        lui     $a0, 0x8006
        addiu   $a0, $a0, -14696        /* 0x8005C698 (VRAM_SLOT_STRIP) */
        ori     $v0, $zero, 0x62
        ori     $v1, $zero, 0x7fff
1:      sh      $v1, 0($a0)
        addiu   $v0, $v0, -1
        bgtz    $v0, 1b
        addiu   $a0, $a0, 2

        lui     $a0, ((STATE_LO + 0x8000) >> 16)
        lbu     $v0, (STATE_LO + 0x1d - 0x80200000)($a0)  /* ram8_stage_active */
        addiu   $a0, $a0, (STATE_LO + VRAM_TAG_OFF - 0x80200000)  /* local tag array */
        beqz    $v0, 3f
        ori     $v0, $zero, (VRAM_TAG_LOCAL / 4)
        lui     $a0, (RAM8_TAGS >> 16)
        ori     $a0, $a0, (RAM8_TAGS & 0xffff)
        ori     $v0, $zero, (VRAM_TAG_MAX / 4)
3:
        addiu   $v1, $zero, -1          /* 0xFFFFFFFF */
2:      sw      $v1, 0($a0)
        addiu   $v0, $v0, -1
        bgtz    $v0, 2b
        addiu   $a0, $a0, 4
        jr      $ra
        nop

/* Replace the sprite call at 0x8006EC4C. In a 2 MB mission, queue palettes
 * and backgrounds first. Sprite packets always use OT[5] or OT[10].
 * Terminate the prefix only when OT[4] is an empty link to OT[5].
 * ClearOTag rewrites the link on the next use of this buffer. */
        .globl ms1_draw_layers
ms1_draw_layers:
        lui     $v0,0x8020
        lbu     $v1,-0x25e3($v0)       # ram8_stage_active
        lbu     $v0,-0x25e2($v0)       # cur_stage
        bnez    $v1,1f
        nop
        beqz    $v0,1f
        nop
        jal     0x80079804             # palette uploads
        sb      $zero,0x6cda($s7)
        jal     0x800AD828             # build background primitives
        nop
        lui     $a0,0x8004
        lw      $v0,-0x1f74($a0)
        addiu   $a0,$a0,0x6940
        beqz    $v0,2f
        lui     $v1,0x8000
        addiu   $a0,$a0,0x118
2:      lw      $v0,16($a0)
        addu    $v1,$a0,$v1
        addiu   $v1,$v1,20
        bne     $v0,$v1,3f
        lui     $v1,0x00ff
        ori     $v1,$v1,0xffff
        sw      $v1,16($a0)
        jal     0x8006240C
        addiu   $sp,$sp,-16
        jal     fn_DrawOTag
        nop
        jal     0x800623C8
        addiu   $sp,$sp,16
3:      lui     $ra,0x8006
        ori     $ra,$ra,0xec68         # skip the two calls already made
1:      j       0x80073CE0             # build sprite primitives
        nop

/* void psx_flush_cache(void) — BIOS A(44h) FlushCache */
psx_flush_cache:
        addiu   $t2, $zero, 0xa0
        jr      $t2
        addiu   $t1, $zero, 0x44

/* void fast_memcpy32(void *dst, const void *src, uint32_t nbytes)
 * Fast 4x-unrolled word copy for 4-byte-aligned buffers (nbytes multiple of 16).
 * Falls back cleanly to word/byte tail.
 */
fast_memcpy32:
        srl     $t0, $a2, 4
        beqz    $t0, 2f
        andi    $a2, $a2, 15
1:      lw      $v0, 0($a1)
        lw      $v1, 4($a1)
        lw      $t1, 8($a1)
        lw      $t2, 12($a1)
        addiu   $a1, $a1, 16
        sw      $v0, 0($a0)
        sw      $v1, 4($a0)
        sw      $t1, 8($a0)
        sw      $t2, 12($a0)
        addiu   $t0, $t0, -1
        bnez    $t0, 1b
        addiu   $a0, $a0, 16
2:      beqz    $a2, 4f
        nop
3:      lbu     $v0, 0($a1)
        addiu   $a1, $a1, 1
        sb      $v0, 0($a0)
        addiu   $a2, $a2, -1
        bnez    $a2, 3b
        addiu   $a0, $a0, 1
4:      jr      $ra
        nop

/* void fast_fill(void *dst, uint32_t pattern, uint32_t nbytes)
 * The caller supplies all-zero or all-one words, including byte tails.
 */
fast_fill:
        andi    $v0, $a0, 3
        bnez    $v0, 2f
        nop
        srl     $t0, $a2, 4
        beqz    $t0, 2f
        andi    $a2, $a2, 15
1:      sw      $a1, 0($a0)
        sw      $a1, 4($a0)
        sw      $a1, 8($a0)
        sw      $a1, 12($a0)
        addiu   $t0, $t0, -1
        bnez    $t0, 1b
        addiu   $a0, $a0, 16
2:      beqz    $a2, 4f
        nop
3:      sb      $a1, 0($a0)
        addiu   $a2, $a2, -1
        bnez    $a2, 3b
        addiu   $a0, $a0, 1
4:      jr      $ra
        nop

/* =========================================================================
 * Native Main Menu EX OPTIONS bridges (68k translated menu ABI <-> MIPS C)
 * ========================================================================= */

/* Open native EX OPTIONS submenu from Main Menu (exact mirror of OPTION 0x80073598) */
ms1_menu_open_ex:
        addiu   $sp, $sp, -4
        sw      $ra, 0($sp)
        jal     0x800772A4              /* get parent col/row into $t0, $t1 */
        nop
        addiu   $t0, $t0, 8
        addiu   $t1, $t1, 1
        lui     $s1, %hi(ms1_ex_opt_desc)
        addiu   $s1, $s1, %lo(ms1_ex_opt_desc)
        move    $t2, $zero
        jal     0x800771E4              /* push native EX OPTIONS panel onto menu stack */
        nop
        jal     0x80077244              /* suspend parent Main Menu while EX OPTIONS open */
        nop
        lw      $ra, 0($sp)
        addiu   $sp, $sp, 4
        jr      $ra
        nop

/* Shared 68k->C trampoline: saves 68k context via 0x8006240C, calls $v0(task=$s6), restores via 0x800623C8.
 * Allocates full 24-byte MIPS o32 frame so callee arg-save slots 0($sp)..12($sp) NEVER touch $ra at 20($sp)! */
ms1_menu_call_c:
        addiu   $sp, $sp, -24
        sw      $ra, 20($sp)
        move    $a0, $s6
        jal     0x8006240C
        nop
        jalr    $v0
        nop
        jal     0x800623C8
        nop
        lw      $ra, 20($sp)
        addiu   $sp, $sp, 24
        jr      $ra
        nop

ms1_menu_main_draw:
        lui     $v0, %hi(ms1_main_draw_c)
        j       ms1_menu_call_c
        addiu   $v0, $v0, %lo(ms1_main_draw_c)

ms1_menu_ex_draw:
        lui     $v0, %hi(ms1_ex_draw_c)
        j       ms1_menu_call_c
        addiu   $v0, $v0, %lo(ms1_ex_draw_c)

/* Erase "EX" from the header, then run the stock close. */
ms1_menu_ex_close:
        addiu   $sp, $sp, -4
        sw      $ra, 0($sp)
        lui     $v0, %hi(ms1_ex_close_c)
        jal     ms1_menu_call_c
        addiu   $v0, $v0, %lo(ms1_ex_close_c)
        lw      $ra, 0($sp)
        j       0x80077258
        addiu   $sp, $sp, 4

ms1_menu_ex_item0:
        lui     $v0, %hi(ms1_ex_toggle_arcade_c)
        j       ms1_menu_call_c
        addiu   $v0, $v0, %lo(ms1_ex_toggle_arcade_c)

ms1_menu_ex_item1:
        lui     $v0, %hi(ms1_ex_toggle_blood_c)
        j       ms1_menu_call_c
        addiu   $v0, $v0, %lo(ms1_ex_toggle_blood_c)

ms1_menu_ex_item2:
        lui     $v0, %hi(ms1_ex_toggle_fps_c)
        j       ms1_menu_call_c
        addiu   $v0, $v0, %lo(ms1_ex_toggle_fps_c)

ms1_menu_ex_item3:
        lui     $v0, %hi(ms1_ex_toggle_option)
        j       ms1_menu_call_c
        addiu   $v0, $v0, %lo(ms1_ex_toggle_option)

ms1_menu_ex_noop:
        jr      $ra
        nop

/* Main Menu LOAD GAME callback: open 3-slot Load Game menu overlay (or empty-card notice) */
ms1_menu_load_game:
        addiu   $sp, $sp, -24
        sw      $ra, 20($sp)
        jal     0x8006240C
        nop
        jal     ms1_ex_open_load_menu
        nop
        j       .L_ms1_push_viewer
        nop

/* Main Menu ACHIEVEMENTS callback: push full-screen native viewer overlay & suspend Main Menu */
ms1_menu_open_ach:
        addiu   $sp, $sp, -24
        sw      $ra, 20($sp)
        jal     0x8006240C
        nop
        jal     ms1_ex_open_ach_viewer
        nop
.L_ms1_push_viewer:
        jal     0x800623C8
        nop
        jal     0x800772A4              /* get parent col/row into $t0, $t1 (exact mirror of open_ex) */
        nop
        lui     $s1, %hi(ms1_ach_viewer_desc)
        addiu   $s1, $s1, %lo(ms1_ach_viewer_desc)
        move    $t2, $zero
        jal     0x800771E4              /* push viewer menu task */
        nop
        jal     0x80077244              /* suspend parent Main Menu */
        nop
        lw      $ra, 20($sp)
        addiu   $sp, $sp, 24
        jr      $ra
        nop

ms1_menu_close_ach:
        addiu   $sp, $sp, -24
        sw      $ra, 20($sp)
        jal     0x8006240C
        nop
        jal     ms1_ex_close_ach_viewer
        nop
        jal     0x800623C8
        nop
        lw      $ra, 20($sp)
        addiu   $sp, $sp, 24
        j       0x80077258              /* stock MS1 close submenu & resume Main Menu! */
        nop

ms1_menu_ach_draw:
        addiu   $sp, $sp, -32
        sw      $ra, 28($sp)
        move    $a0, $s6
        jal     0x8006240C
        nop
        jal     ms1_ex_ach_draw_c
        nop
        sw      $v0, 24($sp)
        addiu   $v1, $zero, 2
        bne     $v0, $v1, 0f
        nop
        jal     ms1_ex_saved_players
        nop
        sw      $v0, 20($sp)
0:      jal     0x800623C8
        nop
        lw      $v0, 24($sp)
        beqz    $v0, 1f                 /* 0 = stay open */
        nop
        jal     0x80077258              /* 1 or 2 = close overlay & resume Main Menu */
        nop
        lw      $v0, 24($sp)
        addiu   $v1, $zero, 2
        bne     $v0, $v1, 1f
        nop
        lw      $v1, 20($sp)
        nop
        sb      $v1, -0x7F0A($s7)       /* 2 = launch Arcade Mission with selected save slot's 1P/2P! */
1:      lw      $ra, 28($sp)
        addiu   $sp, $sp, 32
        jr      $ra
        nop

/* Hook at 0x8008C488 (Arcade Pause active tick):
 * Calls ms1_ex_pause_tick() -> 0: stay paused, 1: resume, 2: exit to title! */
ms1_pause_hook:
        addiu   $sp, $sp, -32
        sw      $ra, 28($sp)
        jal     0x8006240C
        nop
        jal     ms1_ex_pause_tick
        nop
        sw      $v0, 24($sp)
        jal     0x800623C8
        nop
        lw      $v0, 24($sp)
        lw      $ra, 28($sp)
        addiu   $sp, $sp, 32
        beqz    $v0, 1f                 /* 0 = stay paused (skip stock PAUSE blink) */
        addiu   $v1, $zero, 1
        beq     $v0, $v1, 2f            /* 1 = RESUME */
        nop
        /* 2 = EXIT TO TITLE: set 0x80017DBF = 3 (MET.EXE 0x80071B70 Exit-to-Title!) and unpause cleanly */
        addiu   $v0, $zero, 3
        sb      $v0, -0x241($s7)        /* 0x80017DBF = 3 */
2:      j       0x8008C49C              /* stock unpause + clear FIX + SFX */
        nop
1:      j       0x8008C584              /* keep pause bit set & return 1 */
        nop

/* Hook at 0x80071A04 (Arcade Mode live stage loop):
 * When Arcade Pause EXIT TO TITLE sets 0x80017DBF = 3, tear down stage + XA audio
 * and jump straight to stock Arcade Return-to-Title (0x800715B8 -> 0x8006F4A4 Title/Main Menu)! */
ms1_arcade_exit_hook:
        lbu     $t0, -0x241($s7)        /* 0x80017DBF */
        addiu   $v0, $zero, 3
        beq     $t0, $v0, 1f
        nop
        j       0x80071A24              /* normal Arcade stage loop */
        nop
1:      sb      $zero, -0x241($s7)
        sb      $zero, -0x7f46($s7)     /* MS1_STG_ACTIVE = 0 */
        addiu   $sp, $sp, -4
        sw      $ra, ($sp)
        jal     0x80072B28              /* stop gameplay entities & clear sprites */
        nop
        jal     0x800272C0              /* stop XA BGM */
        nop
        jal     0x8007287C              /* kill all live stage tasks before Main Menu! */
        nop
        lw      $ra, ($sp)
        addiu   $sp, $sp, 4
        j       0x800715B8              /* stock Arcade Return-to-Main-Menu (0x8006F4A4)! */
        nop

/* Hook at 0x80070938 (Arcade Mission 1 start dispatcher):
 * If LOAD GAME is pending, updates Arcade script PC 112($s6) & jumps straight to Mission 1..6! */
ms1_mission1_hook:
        addiu   $sp, $sp, -32
        sw      $ra, 28($sp)
        move    $a0, $s6                /* pass script task pointer so C can advance 112($s6)! */
        jal     0x8006240C
        nop
        jal     ms1_ex_mission_dispatch
        nop
        sw      $v0, 24($sp)
        jal     0x800623C8
        nop
        lw      $v0, 24($sp)
        lw      $ra, 28($sp)
        addiu   $sp, $sp, 32
        beqz    $v0, 1f
        lui     $v1, 0x8007
        ori     $v1, $v1, 0x0938
        beq     $v0, $v1, 1f
        nop
        jr      $v0                     /* jump straight to Mission 2..6 dispatcher! */
        nop
1:      ori     $a0, $zero, 1
        sb      $zero, -0x7F4A($s7)
        j       0x80070940
        nop

/* Hook at 0x800EB924 (Arcade Mission Complete bonus tally start) */
ms1_mission_clear_hook:
        addiu   $sp, $sp, -24
        sw      $ra, 20($sp)
        jal     0x8006240C
        nop
        jal     ms1_ex_on_mission_complete
        nop
        jal     0x800623C8
        nop
        lw      $ra, 20($sp)
        addiu   $sp, $sp, 24
        lhu     $v0, -0x7F0E($s7)
        j       0x800EB92C
        nop

/* Direct PS1 BIOS B0 Memory Card syscalls (exact Sony libapi leaf stubs) */
ex_bios_open:
        addiu   $t2, $zero, 0xB0
        jr      $t2
        addiu   $t1, $zero, 0x32

ex_bios_read:
        addiu   $t2, $zero, 0xB0
        jr      $t2
        addiu   $t1, $zero, 0x34

ex_bios_write:
        addiu   $t2, $zero, 0xB0
        jr      $t2
        addiu   $t1, $zero, 0x35

ex_bios_close:
        addiu   $t2, $zero, 0xB0
        jr      $t2
        addiu   $t1, $zero, 0x36

/* Foreground soldier. Five pairs at two ticks per pose, then one
 * scream and a continuous two-pose loop. SEL IDs are byte offsets. */
        .section .fix, "ax"
        .balign 4
        .globl ms1_falling_script
ms1_falling_script:
        .align 0
        .byte 9, 0
        .word -1
1:
        .byte 0, 2, 2, 8
        .short 7315*2, -1
        .byte 0, 2, 2, 8
        .short 1253*2, -1
        .byte 3, 4
        .word 1b
        .byte 4, 0
        .short 0x1045
2:
        .byte 0, 2, 2, 8
        .short 7315*2, -1
        .byte 0, 2, 2, 8
        .short 1253*2, -1
        .byte 1, 0
        .word 2b

        # Replace lh s0,2(s1) in the draw interpreter. The original stack
        # adjustment executes in the jump delay slot. v0/v1 die here.
        .balign 4
        .globl ms1_anim_draw
ms1_anim_draw:
        lui     $at,0x8020
        lw      $v0,-0x25ec($at)    # anim_table
        lbu     $v1,-0x1023($at)    # sel_is_arcade
        beqz    $v0,9f
        srl     $s0,$s1,2
        beqz    $v1,9f
        andi    $s0,$s0,254
        addu    $s0,$v0,$s0
        lhu     $s0,0($s0)
        nop
1:      beqz    $s0,9f
        addu    $at,$v0,$s0
        lw      $v1,0($at)
        lhu     $s0,4($at)
        bne     $v1,$s1,1b
        nop
        lbu     $v1,0x46($s6)
        lhu     $s0,6($at)
        beqz    $v1,9f
        nop
        sltu    $s0,$s0,$v1
        bnez    $s0,9f
        sll     $v1,$v1,1
        addu    $at,$at,$v1
        lhu     $s0,6($at)
        j       0x800749ac
        nop
9:      lh      $s0,2($s1)
        j       0x800749ac
        nop

        # Only the three stage callers corresponding to P1 $4b136 enter
        # here. Keep their original s0 script in stock mode and on 2 MB.
        .section .helmet, "ax"
        .balign 4
        .globl ms1_helmet_death
ms1_helmet_death:
        lui     $at,0x8020
        lbu     $v0,-0x25e3($at)
        lbu     $at,-0x1023($at)
        nop
        and     $v0,$v0,$at
        beqz    $v0,1f
        lui     $at,0x8058
        ori     $s0,$at,0x0738
1:      j       0x80074564
        nop

        # The original shift by one executes in the jump delay slot.
        # Only the fixed expanded bank uses four-byte descriptor offsets.
        .section .fix, "ax"
        .balign 4
        .globl ms1_sel_offset
ms1_sel_offset:
        lui     $at,0x8014
        addiu   $at,$at,-0x5400
        bne     $v1,$at,1f
        nop
        sll     $v0,$v0,1
1:      j       0x80023678
        addu    $a0,$v0,$v1

        # The delay slot has stored the run length. A value above 32767
        # is an expanded tile ID. Draw one tile and resume the same loop.
        .globl ms1_tile_run
ms1_tile_run:
        srl     $at,$v0,15
        beqz    $at,1f
        nop
        sw      $v0,0x14($s0)
        sw      $at,0x1c($s0)
1:      j       0x80023868
        nop

        # Write the stock or arcade byte of each record: {address, stock,
        # arcade}, ending at a zero address. The 8 MB pack keeps its hold
        # table at anim_table + 0x774 (pack + 0x7D4) and two dispatch
        # tables for 80087924. The 2 MB pack keeps its records after the
        # 256-byte timing buckets.
        .globl sync_animation_scripts
sync_animation_scripts:
        lui     $v0,0x801f
        ori     $v0,$v0,0xda00
        lw      $a1,0x14($v0)       # anim_table, zero outside missions
        lbu     $t0,0x1d($v0)       # ram8_stage_active, fill the load delay
        beqz    $a1,9f
        sltu    $v1,$zero,$a0       # mode 0 restores outgoing script pointers
        beqz    $t0,1f
        addiu   $v0,$a1,0x100
        addiu   $v0,$a1,0x774
1:      lw      $a0,0($v0)
        addu    $a2,$v0,$v1
        lbu     $a2,4($a2)
        bgez    $a0,2f              # zero ends the list, KUSEG links to its tail
        addiu   $v0,$v0,8
        b       1b
        sb      $a2,0($a0)
2:      bnez    $a0,1b
        move    $v0,$a0
        beqz    $t0,9f
        lui     $a0,0x8008
        lui     $a1,0x8058
        addiu   $a1,$a1,0x160
        bnez    $v1,3f
        addiu   $a0,$a0,0x7924
        addiu   $a1,$a1,0xa0
3:      j       fast_memcpy32
        addiu   $a2,$zero,0xa0
9:      jr      $ra
        nop

        # Replace the original direction lookup in place. The two callers
        # supply the actor in s6. The stock renderer returns to the caller.
        .section .flash,"ax",@progbits
        .set noreorder
        lui     $v0,0x8020
        lbu     $v1,-0x25e3($v0)    # ram8_stage_active
        lbu     $v0,-0x1023($v0)    # sel_is_arcade
        lbu     $t1,0x35($s6)
        and     $v1,$v1,$v0
        lbu     $t0,0x3b($s6)
        addiu   $t1,$t1,4
        beqz    $v1,1f
        andi    $t1,$t1,0xf8
        lui     $s0,0x8058
        addiu   $s0,$s0,0x4C00
        addu    $t1,$t1,$t1
        b       2f
        sll     $v0,$t0,1
1:      lui     $s0,0x800b
        addiu   $s0,$s0,-0x6348
        sltiu   $t0,$t0,7          # only a fresh trigger draws the stock flash
        xori    $t0,$t0,1
        sll     $v0,$t0,2
2:      addu    $s0,$s0,$t1
        addu    $s0,$s0,$v0
        lhu     $v0,0($s0)
        beqz    $t0,3f
        sw      $v0,0x3c($s6)
        addiu   $t0,$t0,-1
3:      sb      $t0,0x3b($s6)
        j       0x80073dd8
        nop

/* Shoot button of one player. The game asks for a fresh press of entry
 * $t0/4 in its button table at 0x8007B51C. With AUTOFIRE on, every fourth
 * game frame asks for the held state instead, which is the next word. The
 * button layout and the frames without control stay with the game. */
        .section .auto,"ax",@progbits
        .globl ms1_autofire
ms1_autofire:
        lui     $v0, %hi(g_ms1_ex + 33)
        lbu     $v0, %lo(g_ms1_ex + 33)($v0)
        lui     $v1, %hi(FIRE_CNT)
        beqz    $v0, 1f
        lbu     $v0, %lo(FIRE_CNT)($v1)
        nop
        addiu   $a0, $v0, 1
        sb      $a0, %lo(FIRE_CNT)($v1)
        andi    $v0, $v0, 6             /* two players per frame */
        bnez    $v0, 1f
        nop
        addiu   $t0, $t0, 1
1:      j       0x8007BAA0
        nop

/* The same for the Slug's vulcan and the mounted gun. They look up the shoot
 * button's mask ($t1) and fire when (new presses & mask) == mask. An empty
 * mask always passes, so it stands for a press in the repeating frames.
 * $s2 = pad, held buttons at 4. The clock has stepped for this frame. */
        .section .turret,"ax",@progbits
        .set noreorder
        .globl ms1_autofire_gun
ms1_autofire_gun:
        move    $a3, $ra
        jal     0x8007BD08
        nop
        lui     $v0, %hi(g_ms1_ex + 33)
        lbu     $v0, %lo(g_ms1_ex + 33)($v0)
        lui     $v1, %hi(FIRE_CNT)
        beqz    $v0, 1f
        lbu     $v0, %lo(FIRE_CNT)($v1)
        lhu     $v1, 4($s2)
        andi    $v0, $v0, 6
        bnez    $v0, 1f
        and     $v1, $v1, $t1
        bne     $v1, $t1, 1f
        nop
        move    $t1, $zero
1:      jr      $a3
        nop

/* B21 contains 30 complete strips followed by 49 tiles stored once
 * per pair. Walk backwards so both copies are above the unread source.
 * The old VRAM flush routine behind the jump at 0x80073fc8 is unused. */
        .section .river,"ax",@progbits
        .globl ms1_expand_river
ms1_expand_river:
        lui     $t0,1
        addu    $t0,$t0,$a0
        addiu   $t1,$t0,(772 + 30*1792 - 65536)
        addiu   $t2,$t1,(49*128)
        addiu   $t3,$t2,(49*128)
1:      addiu   $t4,$t2,-128
2:      lw      $t5,-4($t2)
        addiu   $t2,$t2,-4
        sw      $t5,-4($t3)
        sw      $t5,-132($t3)
        bne     $t2,$t4,2b
        addiu   $t3,$t3,-4
        bne     $t2,$t1,1b
        addiu   $t3,$t3,-128
        jr      $ra
        nop

/* Script command 1C before every map change. The original printed "NOW DATA
 * LOADING", waited three frames and loaded. Only Full on 2 MB still reads the
 * disc, once per mission: at the second change in STG1 and STG4 and at the
 * first in the others. Command 1D erases the text on every path.
 * $s1 = command. The next file name starts at 10($s1), "\\STG1\\B12.TPV". */
        .section .loading,"ax",@progbits
        .set noreorder
        addiu   $s0,$s1,4
        sw      $s0,-0x7f7c($s7)
        lui     $v1,0x8020
        lbu     $v1,-0x1026($v1)    # opt_arcade_frames
        addiu   $v0,$zero,2         # FRAMES_FULL
        bne     $v1,$v0,1f
        lbu     $t1,14($s1)         # folder digit
        lbu     $t2,18($s1)         # area digit
        lui     $t0,0x12            # bits 17 and 20: digits 1 and 4
        srlv    $t0,$t0,$t1
        andi    $t0,$t0,1
        addiu   $t0,$t0,0x31
        bne     $t0,$t2,1f
        ori     $s1,$zero,0x7189    # column 12, row 9
        addiu   $v0,$zero,3
        sh      $v0,0x6e08($s7)     # frames before the read
        ori     $t0,$zero,0x5300
        lui     $s2,%hi(3f)
        j       0x800ac55c          # print and run the next command
        addiu   $s2,$s2,%lo(3f)
1:      addiu   $v0,$zero,1
        j       0x800ac17c
        sh      $v0,0x6e08($s7)
3:      .ascii  "NOW DATA LOADING!\376"
