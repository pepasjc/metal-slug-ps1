/* Metal Slug 1 (SLPS_009.50) EX Save/Load, Arcade Pause Menu, RetroAchievements (34, 535 pts),
 * Achievements Viewer and unlock notifications.
 *
 * Linked cleanly into verified-dead libspu code space inside MET.EXE:
 *   - .ex1_text (0x8002E3A8..0x8002F2BC, 3,860 B): runtime code
 *   - .ex2_data (0x8002B1F0..0x8002BD54, 2,916 B): compressed ach tables + viewer + MC icon
 *   - .ex_bss   (0x8002D9A8..0x8002DDB0, 1,032 B): struct ex_ach_rt + 512 B MC sector buffer
 */
#include <stdint.h>
#include "mslug_state.h"
#include "ex_ach_dict.h"
#include "ms1_ach_data.h"
#define EX_POPUP_FRAMES 60u  /* two seconds at 30 Hz */
#include "ex_mc_common.h"
#include "ach_popup.h"

typedef uint8_t  u8;
typedef uint16_t u16;
typedef uint32_t u32;
typedef int32_t  s32;

/* All code/rodata/bss of mslug_ex.c is linked into contiguous EX region (0x801F6800..0x801F95FF) */
#define SEC_EX1
#define SEC_EX2
#define SEC_EX3
#define SEC_EX4
#define SEC_EXD
#define SEC_EXB

/* Stock MET.EXE symbols */
extern void fn_fix_put(int x, int y, int tile);
extern u32  fn_PadRead(int id);
extern void sync_arcade_frames_mode(void);
extern void ms1_apply_frame_mode(void);
extern void enforce_uncensored(void);

/* O(1) direct FIX sprite emitter (MET.EXE 0x80023020) and FIX active counts (0x8003E0B4 / 0x8003E0D4) */
#define MS1_FIX_CNT_CUR   (*(volatile u32 *)0x8003E0B4u)
#define MS1_FIX_CNT_PREV  (*(volatile u32 *)0x8003E0D4u)
static inline void ex1_fix_emit(int x, int y, int tile) {
    ((void (*)(int, int, int))0x80023020u)(x, y - 5, tile);
}
static inline void ex1_fix_clear_all(void) {
    MS1_FIX_CNT_CUR = 0u;
    MS1_FIX_CNT_PREV = 0u;
}

/* MS1 live game RAM addresses (verified via disassembly & live Mednafen probe) */
#define MS1_PAUSE_BIT     (*(volatile u8  *)0x80010040u) /* bit 0 = paused */
#define MS1_CUR_MISSION   (*(volatile u8  *)0x800100B6u) /* 0..5 -> Mission 1..6 */
#define MS1_STG_ACTIVE    (*(volatile u8  *)0x800100BAu) /* 0xFF when in stage */
#define MS1_GAME_MODE     (*(volatile u8  *)0x800100BFu) /* 0=Arcade, 1=CombatSchool, 2=AnotherStory */
#define MS1_CONT_P1       (*(volatile u8  *)0x800100EDu) /* P1 continues remaining */
#define MS1_CONT_P2       (*(volatile u8  *)0x800100EEu) /* P2 continues remaining */
#define MS1_POW_P1        (*(volatile u16 *)0x800100F2u) /* P1 POWs rescued this mission */
#define MS1_POW_P2        (*(volatile u16 *)0x800100F4u) /* P2 POWs rescued this mission */
#define MS1_BOMBS_P1      (*(volatile u8  *)0x800100FEu) /* P1 grenades remaining */
#define MS1_LIVES_P1      (*(volatile u8  *)0x800106A0u) /* P1 lives (default = 2) */
#define MS1_LIVES_P2      (*(volatile u8  *)0x800106A1u) /* P2 lives */
#define MS1_P1_STATUS     (*(volatile u8  *)0x800106A8u) /* 1=active */
#define MS1_P2_STATUS     (*(volatile u8  *)0x800106A9u) /* 1=active */
#define MS1_PAUSE_ARCADE  (*(volatile u8  *)0x80017DBCu) /* 0xFF when Arcade paused */
#define MS1_PAUSE_EXIT    (*(volatile u8  *)0x80017DBFu) /* write 0xFF to exit stage to title */
#define MS1_OPT_LIVES     (*(volatile u8  *)0x8001F213u) /* default lives setting (2) */
#define MS1_OPT_DIFF      (*(volatile u8  *)0x8001F214u) /* difficulty (4=Normal, 6+=Hard) */
#define MS1_STOCK_SAVE    ((const volatile u8 *)0x8001F800u) /* stock 2KB progress block */

/* Standard PsyQ PadRead(0) button masks */
#define PAD_L1      0x0004u
#define PAD_R1      0x0008u
#define PAD_TRI     0x0010u
#define PAD_CIR     0x0020u
#define PAD_CRO     0x0040u
#define PAD_SQU     0x0080u
#define PAD_START   0x0800u
#define PAD_UP      0x1000u
#define PAD_RIGHT   0x2000u
#define PAD_DOWN    0x4000u
#define PAD_LEFT    0x8000u

/* Dedicated RW state + double-buffered GPU TILE backdrop (MC sector buffer reuses idle g_st->stage_buf!) */
SEC_EXB struct ex_ach_rt g_ms1_ex;
#define g_ms1_mcbuf      (g_st->stage_buf)
SEC_EXB static u16       g_ms1_ach_pad_prev;
SEC_EXB static u16       g_ms1_pause_pad_prev;
SEC_EXB static u8        g_ms1_in_slug;
SEC_EXB static u8        g_ms1_pause_drawn; /* pause entry latch */
SEC_EXB static u8        g_ms1_pause_sub;   /* 0=Pause Menu, 1=Save Slot Picker (1..3) */
SEC_EXB static u8        g_ms1_load_launch; /* 1 when Load Menu confirmed a save slot */
SEC_EXB static u8        g_ms1_load_msg_t;  /* timer for "SLOT IS EMPTY" in Load Menu */
SEC_EXB static u8       *g_ms1_ach_task;    /* active MS1 menu task pointer for Achievements/Load Viewer */
SEC_EXB static u8        g_ms1_ach_dirty;   /* 2=first open, 1=sel changed, 0=clean (0 FIX calls!) */
SEC_EXB static u8        g_ms1_pause_dirty; /* 1=pause FIX needs redraw (0 FIX calls when idle!) */
SEC_EXB static u32       g_ms1_tile[2][4];  /* double-buffered opaque dark TILE primitive */
SEC_EXB static int16_t   g_ms1_saved_y[256];
SEC_EXB static u32       g_ms1_saved_fix_cnt;
SEC_EXB static u8        g_ms1_fix_hidden;

/* Hide / restore Main Menu FIX tiles in O(N) (~190 tiles = 0.01 ms) so Main Menu returns 100% intact! */
static void ex1_hide_menu_fix(void) {
    if (g_ms1_fix_hidden) return;
    u32 cnt = MS1_FIX_CNT_CUR;
    if (MS1_FIX_CNT_PREV > cnt) cnt = MS1_FIX_CNT_PREV;
    if (cnt > 256u) cnt = 256u;
    g_ms1_saved_fix_cnt = cnt;
    u32 cur_buf = (*(const volatile u32 *)0x8003E08Cu) & 1u;
    volatile int16_t *p0 = (volatile int16_t *)(0x80056080u + cur_buf * 0x3000u);
    volatile int16_t *p1 = (volatile int16_t *)(0x80056080u + (cur_buf ^ 1u) * 0x3000u);
    for (u32 i = 0; i < cnt; i++) {
        g_ms1_saved_y[i] = p0[i * 8u + 5u];
        p0[i * 8u + 5u] = -32;
        p1[i * 8u + 5u] = -32;
    }
    g_ms1_fix_hidden = 1u;
}

static void ex1_restore_menu_fix(void) {
    if (!g_ms1_fix_hidden) return;
    u32 cnt = g_ms1_saved_fix_cnt;
    volatile int16_t *p0 = (volatile int16_t *)0x80056080u;
    volatile int16_t *p1 = (volatile int16_t *)0x80059080u;
    for (u32 i = 0; i < cnt; i++) {
        p0[i * 8u + 5u] = g_ms1_saved_y[i];
        p1[i * 8u + 5u] = g_ms1_saved_y[i];
    }
    MS1_FIX_CNT_CUR = cnt;
    MS1_FIX_CNT_PREV = cnt;
    g_ms1_fix_hidden = 0u;
}

/* Read live P1 PsyQ pad halfword directly from MET.EXE's pad buffer (zero extra BIOS calls!) */
static inline u16 ms1_pad_raw(void) {
    return (u16)(~(*(const volatile u32 *)0x80040838u));
}

/* Link a crisp dark-charcoal GPU TILE into ot[0x44] (strictly behind FIX text at ot[0x45]!) */
static void ms1_draw_ot_backdrop(int x, int y, int w, int h, u32 bgr) {
    u32 buf = (*(const volatile u32 *)0x8003E08Cu) & 1u;
    volatile u32 *ot_slot = (volatile u32 *)(0x80046940u + buf * 0x118u + 0x44u * 4u);
    u32 *pkt = g_ms1_tile[buf];
    pkt[0] = (*ot_slot & 0x00FFFFFFu) | (3u << 24);
    pkt[1] = 0x60000000u | (bgr & 0x00FFFFFFu); /* opaque TILE */
    pkt[2] = ((u32)(y & 0xFFFF) << 16) | (u32)(x & 0xFFFF);
    pkt[3] = ((u32)(h & 0xFFFF) << 16) | (u32)(w & 0xFFFF);
    *ot_slot = ((u32)pkt) & 0x00FFFFFFu;
}

/* Display mission number (1..6) and 0-based achievement/POW index (0..5) for MS1_CUR_MISSION (0..5).
 * In MET.EXE, slot 2 (0x800709A4) plays "MISSION 4" (Ruined Village, 23 POWs) and slot 3 (0x800709DC) plays "MISSION 3" (Snowy Mountain, 12 POWs)! */
SEC_EXD static const u8 ms1_slot_to_mission[6] = { 0, 1, 3, 2, 4, 5 };

/* Required POW counts per displayed mission (Mission 1..6) for RetroAchievements POW Rescuer */
SEC_EXD static const u8 ms1_pow_targets[6] = { 10, 12, 12, 23, 15, 25 };

/* Gold/Yellow FIX palette in MS1 = 4 (verified from GREAT! at 0x800ECF18); White = 2; Grey = 5 */
#define PAL_GOLD  4u
#define PAL_WHITE 2u
#define PAL_GREY  5u

SEC_EXD static const char ms1_mc_fname[] = "BISLPS-00950EX";
SEC_EXD static const char ms1_mc_title[] = "METAL SLUG EX";

/* Fast O(1) direct FIX emitter (skips spaces, zero linear scan!) — 100x faster than fn_fix_put */
SEC_EX1 static void ex1_emit_str(int col, int row, const char *s, u32 pal) {
    int x = col << 3;
    int y = row << 3;
    u32 base = ((pal & 0xFu) << 12) | 0x300u;
    while (*s) {
        u8 c = (u8)*s++;
        if (c != (u8)' ' && x >= 0 && x < 320 && y >= 0 && y < 224) {
            ex1_fix_emit(x, y, (int)(base | c));
        }
        x += 8;
    }
}

SEC_EX1 static void ex1_emit_center(int row, const char *s, u32 pal) {
    int len = 0;
    while (s[len]) len++;
    int col = (40 - len) >> 1;
    if (col < 0) col = 0;
    ex1_emit_str(col, row, s, pal);
}

/* Fast native FIX-layer text helper (Main Menu badges only; pal: 4=gold, 2=white, 5=grey) */
SEC_EX1 static void ex1_puts(int col, int row, const char *s, u32 pal) {
    int x = col << 3;
    int y = row << 3;
    u32 base = ((pal & 0xFu) << 12) | 0x300u;
    while (*s) {
        u8 c = (u8)*s++;
        if (x >= 0 && x < 320 && y >= 0 && y < 224) {
            fn_fix_put(x, y, (int)(base | c));
        }
        x += 8;
    }
}

/* Format unsigned int into buf, returns pointer to end ('\0') */
SEC_EX1 static char *ex1_u32_str(char *p, u32 v) {
    char tmp[12];
    int n = 0;
    if (v == 0u) { *p++ = '0'; *p = '\0'; return p; }
    while (v > 0u && n < 10) {
        u32 q = 0u;
        while (v >= 10u) { v -= 10u; q++; }
        tmp[n++] = (char)('0' + v);
        v = q;
    }
    while (n > 0) *p++ = tmp[--n];
    *p = '\0';
    return p;
}

/* Sync EX options from MC payload -> g_st */
SEC_EX1 static void ms1_apply_loaded_opts(void) {
    g_st->opt_arcade_frames = g_ms1_ex.mc.opt_arcade_frames;
    g_st->opt_red_blood     = g_ms1_ex.mc.opt_red_blood ? 1u : 0u;
    g_st->opt_fps           = g_ms1_ex.mc.opt_fps ? 1u : 0u;
    ms1_apply_frame_mode();
}

/* Sync EX options from g_st -> MC payload */
SEC_EX1 static void ms1_capture_opts(void) {
    g_ms1_ex.mc.opt_arcade_frames = g_st->opt_arcade_frames;
    g_ms1_ex.mc.opt_red_blood     = g_st->opt_red_blood;
    g_ms1_ex.mc.opt_fps           = g_st->opt_fps;
}

/* Probe Memory Card once at Main Menu startup */
SEC_EX1 void ms1_ex_boot_probe(void) {
    if (g_ms1_ex.mc_loaded) return;
    g_ms1_ex.mc_loaded = 1u;
    ex_mc_init_defaults(&g_ms1_ex, EX_MC_MAGIC_MS1);
    if (ex_mc_load_file(&g_ms1_ex, ms1_mc_fname, EX_MC_MAGIC_MS1, g_ms1_mcbuf)) {
        ms1_apply_loaded_opts();
    }
}

/* Save EX payload (save slot + achievements + EX options) to Memory Card */
SEC_EX1 int ms1_ex_mc_flush(void) {
    ms1_capture_opts();
    return ex_mc_save_file(&g_ms1_ex, ms1_mc_fname, ms1_mc_title, EX_MC_MAGIC_MS1, g_ms1_mcbuf);
}

/* =========================================================================
 * Main Menu Callbacks: LOAD GAME, ACHIEVEMENTS Viewer, EX POPUPS toggle
 * ========================================================================= */

/* Called from Main Menu draw_cb every frame */
void ms1_ex_main_menu_draw(u8 *task) {
    (void)task;
    MS1_PAUSE_EXIT = 0u;
    ms1_ex_boot_probe();
    if (g_ms1_ex.mc_dirty) {
        ms1_ex_mc_flush();
    }
    /* Show 2MB/8MB mode + Achievements count + Save badge cleanly on left/bottom (never overlapping METAL SLUG logo!) */
    ex1_puts(2, 25, g_st->has_8mb ? "8MB MODE" : "2MB MODE", 2u);

    /* Count unlocked achievements */
    u32 unlocked = 0u;
    for (u32 i = 0; i < MS1_ACH_COUNT; i++) {
        if (ex_ach_has(&g_ms1_ex, i)) unlocked++;
    }
    char abuf[20];
    char *p = abuf;
    *p++ = 'A'; *p++ = 'C'; *p++ = 'H'; *p++ = ' ';
    p = ex1_u32_str(p, unlocked);
    *p++ = '/';
    p = ex1_u32_str(p, MS1_ACH_COUNT);
    ex1_puts(12, 25, abuf, 2u);

    /* Show saved slots count on row 23 if 1..3 saves exist */
    u32 scnt = ex_mc_slot_count(&g_ms1_ex.mc);
    if (scnt > 0u) {
        char sbuf[16];
        char *q = sbuf;
        const char *pre = "SAVES:";
        while (*pre) *q++ = *pre++;
        *q++ = (char)('0' + scnt);
        *q++ = '/';
        *q++ = '3';
        *q = '\0';
        ex1_puts(2, 23, sbuf, PAL_GOLD);
    }
}

/* Format "> SLOT N: MISSION M  C:X" or "  SLOT N: EMPTY" */
SEC_EX1 static void ms1_fmt_slot_line(char *dst, u8 idx, int is_sel) {
    char *p = dst;
    *p++ = is_sel ? '>' : ' ';
    *p++ = ' ';
    const char *s = "SLOT ";
    while (*s) *p++ = *s++;
    *p++ = (char)('1' + idx);
    *p++ = ':'; *p++ = ' ';
    if (g_ms1_ex.mc.flags & EX_MC_FLAG_SLOT(idx)) {
        const struct ex_mc_slot *sl = ex_mc_slot_ptr(&g_ms1_ex.mc, idx);
        const char *m = "MISSION ";
        while (*m) *p++ = *m++;
        *p++ = (char)('1' + ms1_slot_to_mission[sl->mission % 6u]);
        *p++ = ' '; *p++ = ' '; *p++ = 'C'; *p++ = ':';
        p = ex1_u32_str(p, (u32)sl->continues);
    } else {
        const char *e = "EMPTY";
        while (*e) *p++ = *e++;
    }
    *p = '\0';
}

/* Native Achievements / Load Game overlay draw_cb (runs inside pushed ms1_ach_viewer_desc!).
 * Returns: 0=stay open, 1=close & return to Main Menu, 2=close & launch Arcade Mission with selected save! */
SEC_EX2 static void ms1_draw_ach_viewer(u16 trig);
SEC_EX2 static void ms1_draw_load_menu(u16 trig);
SEC_EX2 int ms1_ex_ach_draw_c(u8 *task) {
    g_ms1_ach_task = task;
    if (g_ms1_ex.ach_open) return 0;
    if (g_ms1_load_launch) {
        g_ms1_load_launch = 0u;
        return 2;
    }
    return 1;
}

/* Open 3-Slot LOAD GAME Menu from Main Menu (always opens; shows empty notice if no saves exist!) */
SEC_EX1 void ms1_ex_open_load_menu(void) {
    ms1_ex_boot_probe();
    g_ms1_load_launch = 0u;
    g_ms1_load_msg_t = 0u;
    g_ms1_ex.active_slot = ex_mc_first_slot(&g_ms1_ex.mc);
    g_ms1_ex.ach_open = 2u;
    g_ms1_ach_task = (u8 *)0;
    g_ms1_ach_pad_prev = (u16)(ms1_pad_raw() | PAD_CIR | PAD_START);
}

/* Return saved player count (1 or 2) of active save slot for asm launcher */
SEC_EX1 int ms1_ex_saved_players(void) {
    const struct ex_mc_slot *sl = ex_mc_slot_ptr(&g_ms1_ex.mc, g_ms1_ex.active_slot);
    return (sl->players == 2u) ? 2 : 1;
}

/* Called by ms1_mission1_hook at 0x80070938:
 * Updates Arcade script PC at task_s6+112 (stride 0x34 in 0x8006F5F0, 0x48 in 0x8006F948)
 * and returns target dispatcher address (0x80070938..0x80070A4C) if load_pending, else 0. */
SEC_EX1 u32 ms1_ex_mission_dispatch(u8 *task_s6) {
    static const u32 targets[6] = {
        0x80070938u, /* Mission 1 */
        0x8007096Cu, /* Mission 2 */
        0x800709A4u, /* Mission 3 */
        0x800709DCu, /* Mission 4 */
        0x80070A14u, /* Mission 5 */
        0x80070A4Cu, /* Mission 6 */
    };
    MS1_PAUSE_EXIT = 0u;
    if (!g_ms1_ex.load_pending) return 0u;
    g_ms1_ex.load_pending = 0u;
    const struct ex_mc_slot *sl = ex_mc_slot_ptr(&g_ms1_ex.mc, g_ms1_ex.active_slot);
    u32 m = sl->mission;
    if (m >= 6u) m = 0u;
    *(volatile u8 *)0x800100B8u = ms1_slot_to_mission[m]; /* sync MET.EXE 0x8006F574 mission progress index (0,1,3,2,4,5)! */
    if (task_s6) {
        u32 cur_pc = *(volatile u32 *)(task_s6 + 112u);
        if (cur_pc == 0x8006F5F0u) {
            *(volatile u32 *)(task_s6 + 112u) = 0x8006F5F0u + m * 0x34u;
        } else if (cur_pc == 0x8006F948u) {
            *(volatile u32 *)(task_s6 + 112u) = 0x8006F948u + m * 0x48u;
        }
    }
    /* Restore saved difficulty and saved continues; default lives remain stock (0x02)! */
    if (sl->difficulty >= 1u && sl->difficulty <= 8u) {
        MS1_OPT_DIFF = sl->difficulty;
    }
    MS1_CONT_P1 = sl->continues;
    if (sl->players == 2u) {
        MS1_CONT_P2 = sl->continues;
    }
    /* Restore default lives (per user spec: default lives, same continues!) */
    u8 def_lives = MS1_OPT_LIVES;
    if (def_lives == 0u || def_lives > 9u) def_lives = 2u;
    MS1_LIVES_P1 = def_lives;
    if (sl->players == 2u) {
        MS1_LIVES_P2 = def_lives;
    }
    return targets[m];
}

/* Open Achievements Viewer from Main Menu */
SEC_EX1 void ms1_ex_open_ach_viewer(void) {
    ms1_ex_boot_probe();
    g_ms1_ex.ach_open = 1u;
    g_ms1_ex.ach_sel = 0u;
    g_ms1_ex.ach_top = 0u;
    g_ms1_ach_dirty = 2u;
    g_ms1_ach_task = (u8 *)0;
    g_ms1_ach_pad_prev = ms1_pad_raw();
}

/* Close Achievements Viewer cleanly (called by ms1_menu_close_ach cancel_cb on CROSS!) */
SEC_EX1 void ms1_ex_close_ach_viewer(void) {
    g_ms1_ex.ach_open = 0u;
    ex1_restore_menu_fix();
}

_Static_assert(__builtin_offsetof(struct ex_ach_rt, mc.opt_autofire) == 33, "ms1_autofire option");
/* Rows 3 to 5 are neighbours in the save: popups, continues, autofire. */
#define MS1_EX_OPTION(i) ((&g_ms1_ex.mc.opt_popups)[i])


SEC_EX1 void ms1_ex_toggle_option(u8 *task) {
    ms1_ex_boot_probe();
    MS1_EX_OPTION(task[0x75] - 3u) ^= 1u;
    g_ms1_ex.mc_dirty = 1u;
}

SEC_EX1 int ms1_ex_get_option(int i) {
    ms1_ex_boot_probe();
    return MS1_EX_OPTION(i);
}

SEC_EX1 void ms1_ex_mark_dirty(void) {
    ms1_ex_boot_probe();
    g_ms1_ex.mc_dirty = 1u;
}

/* =========================================================================
 * Achievements Viewer (Full-Screen Native FIX-Font Scrollable List)
 * Uses O(1) ex1_fix_clear_all() + ex1_emit_str() -> < 0.4 ms/frame (locked 30 FPS!)
 * ========================================================================= */
SEC_EX2 static void ms1_draw_ach_viewer(u16 trig) {
    if (trig & PAD_UP) {
        if (g_ms1_ex.ach_sel > 0u) g_ms1_ex.ach_sel--;
        else g_ms1_ex.ach_sel = (u8)(MS1_ACH_COUNT - 1u);
    } else if (trig & PAD_DOWN) {
        g_ms1_ex.ach_sel++;
        if (g_ms1_ex.ach_sel >= MS1_ACH_COUNT) g_ms1_ex.ach_sel = 0u;
    } else if (trig & PAD_L1) {
        g_ms1_ex.ach_sel = (g_ms1_ex.ach_sel >= 10u) ? (u8)(g_ms1_ex.ach_sel - 10u) : 0u;
    } else if (trig & PAD_R1) {
        g_ms1_ex.ach_sel = (u8)(g_ms1_ex.ach_sel + 10u);
        if (g_ms1_ex.ach_sel >= MS1_ACH_COUNT) g_ms1_ex.ach_sel = (u8)(MS1_ACH_COUNT - 1u);
    } else if (trig & (PAD_START | PAD_TRI)) {
        g_ms1_ex.ach_open = 0u;
        return;
    }

    /* Keep selected row inside 12-row viewport */
    if (g_ms1_ex.ach_sel < g_ms1_ex.ach_top) g_ms1_ex.ach_top = g_ms1_ex.ach_sel;
    if (g_ms1_ex.ach_sel >= (u8)(g_ms1_ex.ach_top + 12u)) {
        g_ms1_ex.ach_top = (u8)(g_ms1_ex.ach_sel - 11u);
    }

    /* Hide Main Menu FIX tiles once (0.01 ms), then truncate FIX count to saved_cnt and emit viewer tiles! */
    ex1_hide_menu_fix();
    MS1_FIX_CNT_CUR = g_ms1_saved_fix_cnt;
    MS1_FIX_CNT_PREV = g_ms1_saved_fix_cnt;

    /* Tally unlocked & points */
    u32 unlocked = 0u, pts = 0u;
    for (u32 i = 0; i < MS1_ACH_COUNT; i++) {
        if (ex_ach_has(&g_ms1_ex, i)) {
            unlocked++;
            pts += ex_ach_pts(ms1_ach_pts5, i);
        }
    }

    /* Header (row 3 clears top overscan!) */
    ex1_emit_center(3, "METAL SLUG ACHIEVEMENTS", PAL_GOLD);
    char hdr[40];
    char *p = hdr;
    p = ex1_u32_str(p, unlocked);
    *p++ = '/';
    p = ex1_u32_str(p, MS1_ACH_COUNT);
    *p++ = ' '; *p++ = ' ';
    p = ex1_u32_str(p, pts);
    *p++ = '/';
    p = ex1_u32_str(p, MS1_ACH_TOTAL_PTS);
    *p++ = ' '; *p++ = 'P'; *p++ = 'T'; *p++ = 'S'; *p = '\0';
    ex1_emit_center(5, hdr, PAL_WHITE);

    /* Visible 12 rows (rows 7..18) — ex1_emit_str skips spaces so total tiles ~240! */
    char line[44];
    for (u32 r = 0; r < 12u; r++) {
        u32 idx = (u32)g_ms1_ex.ach_top + r;
        if (idx >= MS1_ACH_COUNT) break;
        int has = ex_ach_has(&g_ms1_ex, idx);
        int is_sel = (idx == g_ms1_ex.ach_sel);
        char title[30];
        ex_ach_decode(ms1_ach_str_pool, ms1_ach_title_off[idx], title, (int)sizeof(title));

        char *q = line;
        *q++ = is_sel ? '>' : ' ';
        *q++ = '[';
        *q++ = has ? 'X' : ' ';
        *q++ = ']';
        *q++ = ' ';
        int ti = 0;
        while (title[ti] && ti < 24) { *q++ = title[ti++]; }
        while (ti < 25) { *q++ = ' '; ti++; }
        u32 ap = ex_ach_pts(ms1_ach_pts5, idx);
        if (ap < 10u) *q++ = ' ';
        q = ex1_u32_str(q, ap);
        *q++ = 'P'; *q = '\0';

        u32 pal = is_sel ? PAL_GOLD : (has ? PAL_WHITE : PAL_GREY);
        ex1_emit_str(2, 7 + (int)r, line, pal);
    }

    /* Description of selected achievement at bottom */
    char desc[40];
    ex_ach_decode(ms1_ach_str_pool, ms1_ach_desc_off[g_ms1_ex.ach_sel], desc, (int)sizeof(desc));
    ex1_emit_center(20, desc, PAL_WHITE);

    /* Footer: Memory Card status & exit hint */
    ex1_emit_str(2, 23, g_ms1_ex.mc_present ? "MC:OK" : "MC:READY", g_ms1_ex.mc_present ? PAL_GOLD : PAL_GREY);
    ex1_emit_str(14, 23, "UP/DN:BROWSE  X:BACK", PAL_GREY);
}

/* =========================================================================
 * 3-Slot LOAD GAME Menu (Full-Screen Native FIX-Font Menu from Main Menu)
 * ========================================================================= */
SEC_EX2 static void ms1_draw_load_menu(u16 trig) {
    ex1_hide_menu_fix();
    MS1_FIX_CNT_CUR = g_ms1_saved_fix_cnt;
    MS1_FIX_CNT_PREV = g_ms1_saved_fix_cnt;

    ex1_emit_center(5, "- LOAD GAME -", PAL_GOLD);

    if ((g_ms1_ex.mc.flags & EX_MC_FLAG_ANY) == 0u) {
        ex1_emit_center(11, "NO SAVED FILES", PAL_WHITE);
        ex1_emit_center(13, "ON MEMORY CARD", PAL_WHITE);
        ex1_emit_center(19, "O/X/START: BACK", PAL_GREY);
        if (trig & (PAD_CIR | PAD_CRO | PAD_TRI | PAD_START)) {
            g_ms1_ex.ach_open = 0u;
        }
        return;
    }

    if (g_ms1_load_msg_t > 0u) g_ms1_load_msg_t--;

    if (trig & PAD_UP) {
        g_ms1_ex.active_slot = (g_ms1_ex.active_slot == 0u) ? 2u : (u8)(g_ms1_ex.active_slot - 1u);
        g_ms1_load_msg_t = 0u;
    } else if (trig & PAD_DOWN) {
        g_ms1_ex.active_slot = (g_ms1_ex.active_slot >= 2u) ? 0u : (u8)(g_ms1_ex.active_slot + 1u);
        g_ms1_load_msg_t = 0u;
    } else if (trig & (PAD_CRO | PAD_TRI)) {
        g_ms1_ex.ach_open = 0u;
        return;
    } else if (trig & (PAD_CIR | PAD_START)) {
        if (g_ms1_ex.mc.flags & EX_MC_FLAG_SLOT(g_ms1_ex.active_slot)) {
            g_ms1_ex.load_pending = 1u;
            g_ms1_ex.save_just_loaded = 1u;
            g_ms1_load_launch = 1u;
            g_ms1_ex.ach_open = 0u;
            return;
        } else {
            g_ms1_load_msg_t = 60u;
        }
    }

    ex1_emit_center(8, "SELECT SAVE SLOT", PAL_WHITE);
    char line[32];
    for (u8 i = 0; i < EX_MC_SLOTS; i++) {
        int is_sel = (i == g_ms1_ex.active_slot);
        int has = (g_ms1_ex.mc.flags & EX_MC_FLAG_SLOT(i)) != 0u;
        ms1_fmt_slot_line(line, i, is_sel);
        ex1_emit_str(7, 11 + (int)i * 2, line, is_sel ? PAL_GOLD : (has ? PAL_WHITE : PAL_GREY));
    }
    if (g_ms1_load_msg_t > 0u) {
        ex1_emit_center(18, "SLOT IS EMPTY", PAL_GOLD);
    }
    ex1_emit_center(21, "UP/DN:SELECT  O:LOAD  X:BACK", PAL_GREY);
}

/* =========================================================================
 * Arcade Pause Menu (RESUME / SAVE GAME -> 3 Slots / EXIT TO TITLE)
 * ========================================================================= */
/* Called every frame while MS1 Arcade Pause is active (mode == 0 && MS1_PAUSE_ARCADE != 0).
 * Returns: 0 = stay paused, 1 = resume game, 2 = exit to title. */
SEC_EX4 int ms1_ex_pause_tick(void) {
    u16 pad = ms1_pad_raw();
    u16 trig = (u16)(pad & (u16)(~g_ms1_pause_pad_prev));
    g_ms1_pause_pad_prev = pad;

    if (g_ms1_ex.pause_msg_t > 0u) {
        g_ms1_ex.pause_msg_t--;
        if (g_ms1_ex.pause_msg_t == 0u) g_ms1_pause_dirty = 1u;
    }

    if (g_ms1_pause_sub == 1u) {
        /* 3-Slot Save Picker submenu */
        if (trig & PAD_UP) {
            g_ms1_ex.active_slot = (g_ms1_ex.active_slot == 0u) ? 2u : (u8)(g_ms1_ex.active_slot - 1u);
            g_ms1_ex.pause_msg_t = 0u;
        } else if (trig & PAD_DOWN) {
            g_ms1_ex.active_slot = (g_ms1_ex.active_slot >= 2u) ? 0u : (u8)(g_ms1_ex.active_slot + 1u);
            g_ms1_ex.pause_msg_t = 0u;
        } else if (trig & (PAD_CRO | PAD_TRI)) {
            g_ms1_pause_sub = 0u;
            g_ms1_ex.pause_msg_t = 0u;
        } else if (trig & (PAD_CIR | PAD_START)) {
            u8 slot = g_ms1_ex.active_slot;
            if (slot >= EX_MC_SLOTS) slot = 0u;
            u8 m = MS1_CUR_MISSION;
            if (m > 5u) m = 0u;
            struct ex_mc_slot *sl = ex_mc_slot_ptr(&g_ms1_ex.mc, slot);
            g_ms1_ex.mc.flags |= (u16)EX_MC_FLAG_SLOT(slot);
            sl->mission    = m;
            sl->continues  = MS1_CONT_P1;
            sl->difficulty = MS1_OPT_DIFF;
            sl->players    = (MS1_P2_STATUS == 1u) ? 2u : 1u;
            if (ms1_ex_mc_flush()) {
                g_ms1_ex.pause_msg = 1u; /* SAVED TO SLOT X! */
            } else {
                g_ms1_ex.pause_msg = 2u; /* NO MEMORY CARD */
            }
            g_ms1_ex.pause_msg_t = 90u;
        }
        return 0;
    }

    if (trig & PAD_UP) {
        g_ms1_ex.pause_sel = (g_ms1_ex.pause_sel == 0u) ? 2u : (u8)(g_ms1_ex.pause_sel - 1u);
        g_ms1_pause_dirty = 1u;
    } else if (trig & PAD_DOWN) {
        g_ms1_ex.pause_sel = (g_ms1_ex.pause_sel >= 2u) ? 0u : (u8)(g_ms1_ex.pause_sel + 1u);
        g_ms1_pause_dirty = 1u;
    } else if (trig & PAD_CRO) {
        g_ms1_ex.pause_sel = 0u;
        return 1;
    } else if (trig & (PAD_CIR | PAD_START)) {
        if (g_ms1_ex.pause_sel == 0u) {
            return 1; /* RESUME */
        } else if (g_ms1_ex.pause_sel == 1u) {
            /* Open 3-Slot Save Menu! */
            g_ms1_pause_sub = 1u;
            g_ms1_ex.pause_msg_t = 0u;
            if (g_ms1_ex.active_slot >= EX_MC_SLOTS) g_ms1_ex.active_slot = 0u;
        } else {
            /* EXIT TO TITLE: flush any pending achievements & clear popup before exiting! */
            if (g_ms1_ex.mc_dirty) ms1_ex_mc_flush();
            g_ms1_ex.pop_timer = 0u;
            g_ms1_ex.pop_cur = 0xFFu;
            g_ms1_ex.pause_sel = 0u;
            g_ms1_pause_sub = 0u;
            return 2;
        }
    }
    return 0;
}

/* The native FIX builder (0x800232E8) carries unmarked tiles forward.
 * Mark the bonus panel in one scan instead of searching both buffers for
 * each of 792 spaces. Current-frame tiles are already queued separately. */
__attribute__((section(".fix"))) void ms1_clear_bonus_panel(void) {
    u32 buf = (*(volatile u32 *)0x8003E08Cu ^ 1u) & 1u;
    const int16_t *xy = (const int16_t *)(0x80056088u + buf * 0x3000u);
    volatile u8 *removed = (volatile u8 *)0x8003E110u;
    u32 count = MS1_FIX_CNT_PREV;
    for (u32 i = 0; i < count; i++, xy += 8) {
        if ((u32)(xy[0] - 16) < 288u && (u32)(xy[1] - 43) < 176u)
            removed[i] = 1;
    }
}

/* At the VSync hook the native HUD is already linked, CUR is zero and
 * PREV counts its packets. Append the menu after them for this draw only.
 * Leave PREV alone so the game carries just the HUD into the next frame. */
__attribute__((section(".fix"), noinline)) static void ms1_link_pause(void) {
    u32 buf = *(volatile u32 *)0x8003E08Cu & 1u;
    u32 *ot = (u32 *)(0x80046940u + buf * 0x118u + 0x45u * 4u);
    u32 end = MS1_FIX_CNT_CUR;
    for (u32 i = MS1_FIX_CNT_PREV; i < end; i++) {
        void (*add)(u32 *, u32 *) = (void *)0x8002C0B8u;
        add(ot, (u32 *)(0x80056080u + buf * 0x3000u + i * 16u));
        add(ot, (u32 *)(0x8005E368u + buf * 0x1800u + i * 8u));
    }
    MS1_FIX_CNT_CUR = 0;
}

SEC_EX4 static void ms1_draw_pause_menu(void) {
    MS1_FIX_CNT_CUR = MS1_FIX_CNT_PREV;

    if (g_ms1_pause_sub == 1u) {
        ms1_draw_ot_backdrop(40, 48, 240, 114, 0x241410u);
        ex1_emit_center(7, "- SAVE GAME -", PAL_GOLD);
        char line[32];
        for (u8 i = 0; i < EX_MC_SLOTS; i++) {
            int is_sel = (i == g_ms1_ex.active_slot);
            int has = (g_ms1_ex.mc.flags & EX_MC_FLAG_SLOT(i)) != 0u;
            ms1_fmt_slot_line(line, i, is_sel);
            ex1_emit_str(7, 10 + (int)i * 2, line, is_sel ? PAL_GOLD : (has ? PAL_WHITE : PAL_GREY));
        }
        if (g_ms1_ex.pause_msg_t > 0u) {
            if (g_ms1_ex.pause_msg == 1u) {
                char msg[20];
                const char *s = "SAVED TO SLOT ";
                char *p = msg;
                while (*s) *p++ = *s++;
                *p++ = (char)('1' + (g_ms1_ex.active_slot % EX_MC_SLOTS));
                *p++ = '!'; *p = '\0';
                ex1_emit_center(17, msg, PAL_GOLD);
            } else {
                ex1_emit_center(17, "NO MEMORY CARD", PAL_GOLD);
            }
        } else {
            ex1_emit_center(17, "O:SAVE   X:BACK", PAL_GREY);
        }
        return;
    }

    ms1_draw_ot_backdrop(72, 56, 176, 98, 0x241410u); /* crisp dark navy panel */
    ex1_emit_center(8,  "- PAUSED -", PAL_GOLD);
    ex1_emit_str(12, 11, g_ms1_ex.pause_sel == 0u ? "> RESUME"        : "  RESUME",        g_ms1_ex.pause_sel == 0u ? PAL_GOLD : PAL_WHITE);
    ex1_emit_str(12, 13, g_ms1_ex.pause_sel == 1u ? "> SAVE GAME"     : "  SAVE GAME",     g_ms1_ex.pause_sel == 1u ? PAL_GOLD : PAL_WHITE);
    ex1_emit_str(12, 15, g_ms1_ex.pause_sel == 2u ? "> EXIT TO TITLE" : "  EXIT TO TITLE", g_ms1_ex.pause_sel == 2u ? PAL_GOLD : PAL_WHITE);
}

/* ach_popup.h emits only opaque rectangles at positive coordinates.
 * Use the PS1 command-ready flag, including when DMA is disabled. */
void osd_rect(int x, int y, int w, int h, u32 color, int semi) {
    volatile u32 *gpu = (volatile u32 *)0x1F801810u;
    (void)semi;
    while (!(gpu[1] & 0x04000000u)) {}
    gpu[0] = 0x60000000u | color;
    gpu[0] = (y << 16) | x;
    gpu[0] = (h << 16) | w;
}

/* Draw into the same back buffer as the HUD, after its DMA completes.
 * Keep the strip below the player and clear of both score counters. */
void ms1_draw_popup(void) {
    u32 id = g_ms1_ex.pop_cur;
    if (!g_ms1_ex.pop_timer || id >= MS1_ACH_COUNT || g_ms1_ex.ach_open) return;

    char title[32], body[40];
    ex_ach_decode(ms1_ach_str_pool, ms1_ach_title_off[id], title, sizeof(title));
    /* The shared alphabet has no punctuation. Preserve the viewer title. */
    int len = popup_format(body, id == 6 ? "YOU ARE GREAT" : title,
                           ex_ach_pts(ms1_ach_pts5, id));
    popup_draw(body, len, 320, 240, 204);
}

/* =========================================================================
 * RetroAchievements Live Evaluation Engine (34 achievements, 535 pts)
 * ========================================================================= */
SEC_EX1 static void ms1_award_mission_clear(u8 cleared_slot, int allow_flush) {
    if (cleared_slot > 5u) return;
    u8 cleared_m = ms1_slot_to_mission[cleared_slot];

    /* 0..5: Mission 1..5 Clear & Morden Defeated (Mission 6) */
    ex_ach_unlock(&g_ms1_ex, (u32)cleared_m, MS1_ACH_COUNT);

    /* 6: You're Great! (10+ POWs) & 7..12: Mission 1..6 POW Rescuer */
    u32 pows = (u32)MS1_POW_P1;
    if (pows < g_ms1_ex.prev_pows) pows = g_ms1_ex.prev_pows;
    if (pows >= 10u) {
        ex_ach_unlock(&g_ms1_ex, 6u, MS1_ACH_COUNT);
    }
    if (pows >= (u32)ms1_pow_targets[cleared_m]) {
        ex_ach_unlock(&g_ms1_ex, 7u + (u32)cleared_m, MS1_ACH_COUNT);
    }

    /* 13..18: Metal Slug Driver I..VI (clear inside Metal Slug) */
    if (g_ms1_in_slug) {
        ex_ach_unlock(&g_ms1_ex, 13u + (u32)cleared_m, MS1_ACH_COUNT);
    }

    /* 19..24: Minimalist Soldier I..VI (no grenades & no deaths in mission) */
    if (g_ms1_ex.stg_no_death && g_ms1_ex.stg_no_gren) {
        ex_ach_unlock(&g_ms1_ex, 19u + (u32)cleared_m, MS1_ACH_COUNT);
    }

    /* 25: Hero 3 (Beat Mission 6 on Normal+ without continues!) */
    if (cleared_m == 5u && g_ms1_ex.run_active && g_ms1_ex.run_no_cont && MS1_OPT_DIFF >= 4u) {
        ex_ach_unlock(&g_ms1_ex, 25u, MS1_ACH_COUNT);
    }

    /* 26: Speed Demon (Beat Mission 6 on Hard in under 18 minutes = 32400 frames @ 30fps) */
    if (cleared_m == 5u && g_ms1_ex.run_active && MS1_OPT_DIFF >= 6u && g_ms1_ex.run_frames < 32400u) {
        ex_ach_unlock(&g_ms1_ex, 26u, MS1_ACH_COUNT);
    }

    /* Flush newly unlocked achievements ONLY at safe non-gameplay boundaries (zero live-combat stutter!) */
    if (allow_flush && g_ms1_ex.mc_dirty) {
        ms1_ex_mc_flush();
    }
}

/* Flush pending unlocks once the tally has faded out. */
__attribute__((section(".fix"))) void ms1_flush_pending(void) {
    if (g_ms1_ex.mc_dirty) ms1_ex_mc_flush();
}

/* Hook called by MET.EXE right when Mission Complete bonus tally begins (0x800EB924)! */
SEC_EX1 void ms1_ex_on_mission_complete(void) {
    if (MS1_GAME_MODE == 0u && !g_ms1_ex.clear_latched) {
        u8 m = MS1_CUR_MISSION;
        if (m <= 5u) {
            g_ms1_ex.clear_latched = 1u;
            ms1_award_mission_clear(m, 0);
        }
    }
}

/* Per-frame tick called from hook_vsync_frame() right BEFORE DrawOTag(ot[cur_buf])! */
SEC_EX1 void ms1_ex_frame_tick(void) {
    /* 0. Achievements Viewer (1) or 3-Slot Load Game Menu (2) runs at full 30 Hz from Main Menu! */
    if (g_ms1_ex.ach_open) {
        u16 pad = ms1_pad_raw();
        u16 trig = (u16)(pad & (u16)(~g_ms1_ach_pad_prev));
        g_ms1_ach_pad_prev = pad;
        if (g_ms1_ex.ach_open == 1u) {
            ms1_draw_ot_backdrop(8, 12, 304, 212, 0x22120Eu);
            ms1_draw_ach_viewer(trig);
        } else {
            ms1_draw_ot_backdrop(24, 28, 272, 164, 0x22120Eu);
            ms1_draw_load_menu(trig);
        }
        if (!g_ms1_ex.ach_open) {
            /* Restore Main Menu FIX tiles; ms1_menu_ach_draw closes overlay (and launches if load_launch!) */
            ex1_restore_menu_fix();
            if (!g_ms1_load_launch && g_ms1_ach_task) {
                *(volatile u32 *)g_ms1_ach_task = 0x80077D04u;
                g_ms1_ach_task = (u8 *)0;
            }
        }
        return;
    }

    /* 1. Arcade Pause Menu draw (input handled inside ms1_pause_hook -> ms1_ex_pause_tick) */
    if (MS1_GAME_MODE == 0u && MS1_PAUSE_ARCADE != 0u && MS1_STG_ACTIVE != 0u) {
        if (!g_ms1_pause_drawn) {
            /* Mask START on first pause frame & flush any unlocked achievements to BISLPS-00950EX! */
            g_ms1_pause_pad_prev = (u16)(ms1_pad_raw() | PAD_START);
            if (g_ms1_ex.mc_dirty) ms1_ex_mc_flush();
        }
        g_ms1_pause_drawn = 1u;
        ms1_draw_pause_menu();
        ms1_link_pause();
        return;
    }

    g_ms1_pause_drawn = 0u;

    /* Keep pause_pad_prev fresh during gameplay so pause entry never double-triggers START */
    g_ms1_pause_pad_prev = ms1_pad_raw();
    g_ms1_ex.pause_sel = 0u;
    g_ms1_pause_sub = 0u;
    g_ms1_ex.pause_msg_t = 0u;

    /* 3. Live Arcade Mission tracking */
    u8 mode = MS1_GAME_MODE;
    u8 active = MS1_STG_ACTIVE;
    u8 cur_m = MS1_CUR_MISSION;

    if (mode == 0u && active != 0u && cur_m <= 5u) {
        /* Guarantee exact saved continues & default lives right on first live frame after LOAD GAME */
        if (g_ms1_ex.save_just_loaded) {
            const struct ex_mc_slot *sl = ex_mc_slot_ptr(&g_ms1_ex.mc, g_ms1_ex.active_slot);
            g_ms1_ex.save_just_loaded = 0u;
            MS1_CONT_P1 = sl->continues;
            u8 def_l = MS1_OPT_LIVES;
            if (def_l == 0u || def_l > 9u) def_l = 2u;
            MS1_LIVES_P1 = def_l;
            g_ms1_ex.run_active = 0u; /* loaded saves don't count as fresh 1CC/Speedrun from M1 */
            g_ms1_ex.prev_cont = MS1_CONT_P1;
            g_ms1_ex.prev_lives = def_l;
            g_ms1_ex.prev_gren = MS1_BOMBS_P1;
            g_ms1_ex.prev_stage = cur_m;
            g_ms1_ex.stg_no_death = 1u;
            g_ms1_ex.stg_no_gren = 1u;
            g_ms1_ex.clear_latched = 0u;
            g_ms1_ex.prev_pows = 0u;
        } else if (cur_m != g_ms1_ex.prev_stage) {
            /* New mission started! */
            if (g_ms1_ex.prev_stage <= 4u && cur_m == (u8)(g_ms1_ex.prev_stage + 1u) && !g_ms1_ex.clear_latched) {
                ms1_award_mission_clear(g_ms1_ex.prev_stage, 0);
            }
            if (cur_m == 0u && g_ms1_ex.prev_stage == 0xFFu) {
                g_ms1_ex.run_active = 1u;
                g_ms1_ex.run_no_cont = 1u;
                g_ms1_ex.run_frames = 0u;
            }
            g_ms1_ex.prev_stage = cur_m;
            g_ms1_ex.stg_no_death = 1u;
            g_ms1_ex.stg_no_gren = 1u;
            g_ms1_ex.clear_latched = 0u;
            g_ms1_ex.prev_lives = MS1_LIVES_P1;
            g_ms1_ex.prev_gren = MS1_BOMBS_P1;
            g_ms1_ex.prev_cont = MS1_CONT_P1;
            g_ms1_ex.prev_pows = 0u;
            g_ms1_in_slug = 0u;
        }

        /* Track elapsed run time, deaths, grenades, continues, and peak POWs */
        if (g_ms1_ex.run_active) g_ms1_ex.run_frames++;

        u8 lives = MS1_LIVES_P1;
        if (lives < g_ms1_ex.prev_lives) {
            g_ms1_ex.stg_no_death = 0u;
        }
        g_ms1_ex.prev_lives = lives;

        u8 gren = MS1_BOMBS_P1;
        if (gren < g_ms1_ex.prev_gren) {
            g_ms1_ex.stg_no_gren = 0u;
        }
        g_ms1_ex.prev_gren = gren;

        u8 cont = MS1_CONT_P1;
        if (cont < g_ms1_ex.prev_cont) {
            g_ms1_ex.run_no_cont = 0u;
            g_ms1_ex.stg_no_death = 0u;
        }
        /* Count a spent credit before replenishing the two Arcade pools. */
        if (g_ms1_ex.mc.opt_infinite_continues) {
            MS1_CONT_P1 = MS1_CONT_P2 = cont = 5u;
        }
        g_ms1_ex.prev_cont = cont;

        u32 pows = (u32)MS1_POW_P1;
        if (pows > g_ms1_ex.prev_pows) {
            g_ms1_ex.prev_pows = pows;
            if (pows >= 10u) ex_ach_unlock(&g_ms1_ex, 6u, MS1_ACH_COUNT);
        }

        /* 0x800181BE is 2 while P1 rides the Metal Slug and 0 on foot. */
        g_ms1_in_slug = *(const volatile u8 *)0x800181BEu != 0u;
    } else if (active == 0u) {
        /* Back on menu / ending: if we just exited Mission 6 to ending, award M6 clear */
        if (g_ms1_ex.prev_stage == 5u && !g_ms1_ex.clear_latched && mode == 0u) {
            g_ms1_ex.clear_latched = 1u;
            ms1_award_mission_clear(5u, 1);
        }
        g_ms1_ex.prev_stage = 0xFFu;
        g_ms1_ex.run_active = 0u;
    }

    /* 4. Combat School & Another Story milestones (checked via stock save block 0x8001F800) */
    if (MS1_STOCK_SAVE[0] == 'm' && MS1_STOCK_SAVE[1] == 'e') {
        /* Combat School total points (stored as u16 at 0x8001F824 / rank byte) */
        u16 cs_pts = *(const volatile u16 *)0x8001F824u;
        if (cs_pts >= 220u && cs_pts <= 2000u)  ex_ach_unlock(&g_ms1_ex, 27u, MS1_ACH_COUNT);
        if (cs_pts >= 660u && cs_pts <= 2000u)  ex_ach_unlock(&g_ms1_ex, 28u, MS1_ACH_COUNT);
        if (cs_pts >= 1000u && cs_pts <= 2000u) ex_ach_unlock(&g_ms1_ex, 29u, MS1_ACH_COUNT);
        /* Survival Attack & Another Story clear flags */
        if (MS1_STOCK_SAVE[0x28] != 0u) ex_ach_unlock(&g_ms1_ex, 30u, MS1_ACH_COUNT);
        if (MS1_STOCK_SAVE[0x29] != 0u) ex_ach_unlock(&g_ms1_ex, 31u, MS1_ACH_COUNT);
        if (MS1_STOCK_SAVE[0x30] != 0u) ex_ach_unlock(&g_ms1_ex, 32u, MS1_ACH_COUNT);
        if (MS1_STOCK_SAVE[0x31] != 0u) ex_ach_unlock(&g_ms1_ex, 33u, MS1_ACH_COUNT);
    }

    /* The display hook draws the current unlock after DrawSync. */
    ex_popup_tick(&g_ms1_ex);
}
