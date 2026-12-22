/* Resident C hooks for Metal Slug: Super Vehicle-001 (PS1, SLPS_009.50) Restored.
 *
 * Restores:
 *  - Zero mid-stage loading screens & zero mid-stage SFX kills
 *  - Zero music interruptions + beat-exact seamless XA looping
 *  - 100% Full Arcade MVS animation sprites in 8 MB RAM mode (auto-detected)
 *  - Unified S*0+1+2 + DSM1 compression + zero-copy dcache + HBlank decode-ahead on 2 MB & 8 MB
 *  - Queue sprite uploads without a per-miss DrawSync(0)
 *  - Uncensored blood & violence unconditionally locked ON
 */
#include <stdint.h>
#include "psx_ram8.h"
#include "mslug_state.h"
#include "xa_loops_table.h"

typedef uint8_t  u8;
typedef uint16_t u16;
typedef uint32_t u32;
typedef int8_t   s8;
typedef int16_t  s16;
typedef int32_t  s32;

/* Assembly helpers */
extern void psx_flush_cache(void);
extern void fast_memcpy32(void *dst, const void *src, u32 nbytes);
extern void fast_fill(void *dst, u32 pattern, u32 nbytes);
extern void hook_vram_cache_flush(void);
extern void hook_vram_cache_flush_alt(void);
extern void mslug_dsm_decode_1792(u8 *dst, const u8 *model, const u8 *src);

/* Stock MET.EXE PsyQ & game functions (linked via build.py symbols) */
extern int   fn_CdControlB(u8 com, u8 *param, u8 *result);
extern int   fn_CdControlF(u8 com, u8 *param);
extern int   fn_CdControl(u8 com, u8 *param, u8 *result);
extern int   fn_CdMix(void *vol);
extern void *fn_CdSearchFile(void *fp, const char *name);
extern int   fn_CdRead(int sectors, u32 *buf, int mode);
extern int   fn_CdReadSync(int mode, u8 *result);
extern int   fn_VSync(int mode);
extern int   fn_DrawSync(int mode);
extern void  fn_DrawOTag(void *ot);
extern int   fn_LoadImage(void *rect, const void *buf);
extern int   fn_StoreImage(void *rect, void *buf);
extern void  fn_fix_put(int x_px, int y_px, int tile_code);
extern void  fn_SsSetSerialVol(u8 s_num, s16 voll, s16 volr);
extern void  fn_tpc_decomp_orig(void *dst, int w, int n_nibbles, const void *src);

/* Native Main Menu EX OPTIONS / Save / Achievements assembly bridges (hooks/mslug_boot.S) */
extern void  ms1_menu_open_ex(void);
extern void  ms1_menu_main_draw(void);
extern void  ms1_menu_ex_draw(void);
extern void  ms1_menu_ex_close(void);
extern void  ms1_menu_ex_item0(void);
extern void  ms1_menu_ex_item1(void);
extern void  ms1_menu_ex_item2(void);
extern void  ms1_menu_ex_item3(void);
extern void  ms1_menu_ex_noop(void);
extern void  ms1_menu_load_game(void);
extern void  ms1_menu_open_ach(void);
extern void  ms1_menu_close_ach(void);
extern void  ms1_menu_ach_draw(void);

/* EX Save / Pause / RetroAchievements module (hooks/mslug_ex.c in MET.EXE dead libspu space) */
extern void  ms1_ex_main_menu_draw(u8 *task);
extern void  ms1_ex_frame_tick(void);
extern void  ms1_draw_popup(void);
extern void  ms1_flush_pending(void);
extern int   ms1_ex_get_option(int i);
extern void  ms1_ex_mark_dirty(void);

/* Stock MET.EXE globals & hardware registers */
#define SEL_PTR         (*(volatile u32 *)0x8001EDF8u)
#define JYO_PTR         (*(volatile u32 *)0x8001EDFCu)
#define STPC_PTR        (*(volatile u32 *)0x8001EE00u)

#define SOFTDIP_VIOL    (*(volatile u8 *)0x8001F216u)
#define SOFTDIP_BLOOD   (*(volatile u8 *)0x8001F217u)

/* VRAM sprite cache globals */
#define VRAM_CURSOR     (*(volatile u16 *)0x8003E086u)  /* -0x1f7a(0x8004) */
#define VRAM_MISS_CNT   (*(volatile u16 *)0x8003E082u)  /* -0x1f7e(0x8004) */
#define VRAM_BG_OFF     (*(volatile s8  *)0x8003E0B8u)  /* -0x1f48(0x8004) */
#define VRAM_SLOT_RED   (*(volatile s8  *)0x8003E0C4u)  /* -0x1f3c(0x8004) */
#define VRAM_SLOT_STRIP ((volatile u16 *)0x8005C698u)   /* -0x3968(0x8006) */
#define TPV_MAP_TBL     ((volatile u8  *)0x8005C498u)   /* -0x3b68(0x8006) */
#define TPV_LOADED_FLG  (*(volatile u8  *)0x8003E0F8u)  /* -0x1f08(0x8004) */

/* XA globals ($gp = 0x8003E024) */
#define XA_CUR_CMD      (*(volatile u16 *)0x8003E0D8u)  /* 0xb4($gp) */
#define XA_REM_VSYNC    (*(volatile u16 *)0x8003E102u)  /* 0xde($gp) */
#define XA_DUR_VSYNC    (*(volatile u16 *)0x8003E10Au)  /* 0xe6($gp) */
#define XA_CUR_FILE     (*(volatile u16 *)0x8003E100u)  /* 0xdc($gp) */
#define XA_CUR_CH       (*(volatile u16 *)0x8003E0FAu)  /* 0xd6($gp) */
#define XA_CUR_TRACK_ID (*(volatile u16 *)0x8003E092u)  /* 0x6e($gp) */
#define XA_PLAY_FLAGS   (*(volatile u8  *)0x8003E090u)  /* 0x6c($gp) */
#define XA_VOL_FLAG     (*(volatile u8  *)0x8003E08Au)  /* 0x66($gp) */
#define XA_FADE_CNT     (*(volatile u8  *)0x8003E0D1u)  /* 0xad($gp) */
#define XA_MIX_VOL      ((volatile u8  *)0x8003E104u)   /* -0x1efc(0x8004) */
#define XA_LBA_TABLE    ((const u8     *)0x800FC370u)   /* 24 * 4B CdlLOC */
#define XA_TRACK_TABLE  ((const u16    *)0x80037B10u)   /* 48 * 4B (fc, dur) */

/* Hardware Timer 1 (HBlank line counter) */
#define HW_HBLANK_CNT   (*(volatile u16 *)0x1F801110u)

/* CD-ROM commands */
#define CDL_SETLOC      0x02u
#define CDL_PLAY        0x03u
#define CDL_READN       0x06u
#define CDL_PAUSE       0x09u
#define CDL_GETLOCL     0x10u
#define CDL_SETFILTER   0x0Du
#define CDL_SETMODE     0x0Eu
#define CDL_READS       0x1Bu

struct cdl_loc {
    u8 minute;
    u8 second;
    u8 sector;
    u8 track;
};

struct cdl_file {
    struct cdl_loc pos;
    u32 size;
    char name[16];
};

struct psx_rect {
    s16 x, y, w, h;
};

/* One record per STG bank between the native scratch buffer and the
 * resident hooks. The driver can read all six once the campaign ends. */
struct frame_stats {
    u32 previous, intervals, late, extra, longest, command;
};
#define FRAME_STATS ((struct frame_stats *)0x801F9D00u)
_Static_assert(0x801F9D00u + 6 * sizeof(struct frame_stats) <= RESIDENT_LO, "timing records");

/* Compile-time layout guards */
_Static_assert(__builtin_offsetof(struct mslug_state, ram8_stage_active) == 0x1d, "ms1_helmet_death mode");
_Static_assert(__builtin_offsetof(struct mslug_state, anim_table) == 0x14, "ms1_anim_draw table");
_Static_assert(__builtin_offsetof(struct mslug_state, sel_is_arcade) == 0x15DD, "ms1_anim_draw mode");
_Static_assert(__builtin_offsetof(struct mslug_state, opt_arcade_frames) == 0x15DA, "sync_animation_scripts mode");
_Static_assert(__builtin_offsetof(struct mslug_state, fire_cnt) + STATE_LO == FIRE_CNT, "ms1_autofire clock");
_Static_assert(__builtin_offsetof(struct mslug_state, mid_skips) == 0x4c, "playthrough skips");
_Static_assert(__builtin_offsetof(struct mslug_state, tpv_ram_hits) == 0x50, "playthrough TPV hits");
_Static_assert(__builtin_offsetof(struct mslug_state, da_decoded) == 0x15F8, "playthrough decode count");
_Static_assert(__builtin_offsetof(struct mslug_state, blank_start) == 0x15E8, "VBlank scanline");
typedef char chk_spad_off[(__builtin_offsetof(struct mslug_state, spad_save) == DSM_SP_BAK_OFF) ? 1 : -1];
typedef char chk_vram_tag_off[(__builtin_offsetof(struct mslug_state, vram_tag) == VRAM_TAG_OFF) ? 1 : -1];
/* The in-place quad routine marks VRAM hits without calling the miss handler. */
_Static_assert(__builtin_offsetof(struct mslug_state, vram_used) == VRAM_TAG_OFF + VRAM_TAG_LOCAL, "slot ages");
_Static_assert(__builtin_offsetof(struct mslug_state, dc_pending) == 0xd80, "Full wreck DMA reservations");
_Static_assert(__builtin_offsetof(struct mslug_state, vblank_cnt) == 0x15ec, "slot timestamp");
_Static_assert(VRAM_TAG_LOCAL >= 32767 / 14 + 1, "15-bit tile IDs must fit the local tag array");
typedef char chk_state_sz[(sizeof(struct mslug_state) <= (STATE_HI - STATE_LO)) ? 1 : -1];

/* --- Small helpers --- */
static u8 to_bcd(u32 v) {
    u32 tens = 0;
    while (v >= 10u) { v -= 10u; tens++; }
    return (u8)((tens << 4) | v);
}

static u32 from_bcd(u8 b) {
    return (u32)(b >> 4) * 10u + (u32)(b & 0x0Fu);
}

static u32 loc_to_lba(const u8 *loc) {
    u32 m = from_bcd(loc[0]);
    u32 s = from_bcd(loc[1]);
    u32 f = from_bcd(loc[2]);
    return (m * 60u + s) * 75u + f - 150u;
}

/* Tile IDs are halfwords. 14 * 18725 = 2^18 + 6, so the rounding
 * error after dropping bit zero is below 1/7 for all 32768 inputs. */
static inline u32 div14(u32 x) {
    return ((x >> 1) * 37450u) >> 18;
}

/* All callers supply nonzero divisors. The R3000 divides unsigned
 * words directly. Keep the instruction and its checks in one place. */
static __attribute__((noinline, section(".hint"))) u32 div_small(u32 x, u32 d) {
    return x / d;
}

static void lba_to_loc(u32 lba, struct cdl_loc *out) {
    u32 abs_f = lba + 150u;
    u32 secs = div_small(abs_f, 75u);
    u32 f = abs_f - secs * 75u;
    u32 m = div_small(secs, 60u);
    u32 s = secs - m * 60u;
    out->minute = to_bcd(m);
    out->second = to_bcd(s);
    out->sector = to_bcd(f);
    out->track = 0;
}

static void str_upper_copy(char *dst, const char *src, u32 maxlen) {
    u32 i = 0;
    while (i + 1u < maxlen && src[i] != '\0') {
        char c = src[i];
        if (c >= 'a' && c <= 'z') c = (char)(c - 32);
        dst[i++] = c;
    }
    dst[i] = '\0';
}

static int str_eq(const char *a, const char *b) {
    while (*a && *a == *b) { a++; b++; }
    return (*a == *b);
}

static int str_ends_with(const char *s, const char *suf) {
    u32 sl = 0, fl = 0;
    while (s[sl]) sl++;
    while (suf[fl]) fl++;
    if (fl > sl) return 0;
    return str_eq(s + (sl - fl), suf);
}

void enforce_uncensored(void) {
    u8 v = g_st->opt_red_blood ? 0x12u : 0x00u;
    SOFTDIP_VIOL = v;
    SOFTDIP_BLOOD = v;
}

/* The active stage supplies stock and arcade bytes for holds and pointers
 * (8 MB pack + 0x7D4, 2 MB pack timing table + 0x100). hooks/mslug_boot.S */
extern void sync_animation_scripts(u32 mode);

void sync_arcade_frames_mode(void) {
    sync_animation_scripts(g_st->opt_arcade_frames);
    if (g_st->anim_table && !g_st->ram8_stage_active) {
        /* The loader replaces the decoder and script code. The EX option
         * also changes resident instructions. Mask IRQs for BIOS FlushCache. */
        u32 sr;
        __asm__ volatile("mfc0 %0, $12" : "=r"(sr));
        __asm__ volatile("mtc0 %0, $12\n\tnop\n\tnop" : : "r"(sr & ~1u));
        psx_flush_cache();
        __asm__ volatile("mtc0 %0, $12\n\tnop" : : "r"(sr));
    }
    if (g_st->cur_stage == 0u || SEL_PTR == 0u) return;
    if (!!g_st->opt_arcade_frames == g_st->sel_is_arcade) return;

    struct sel_toggle_ent *tbl = 0;
    u32 cnt = 0u;
    if (g_st->ram8_stage_active && g_st->pak8_ptr != 0u) {
        const struct mss8_hdr *h8 = (const struct mss8_hdr *)g_st->pak8_ptr;
        if (h8->magic == MAGIC_MSS8 && h8->toggle_off != 0u && h8->toggle_cnt != 0u) {
            tbl = (struct sel_toggle_ent *)(g_st->pak8_ptr + h8->toggle_off);
            cnt = h8->toggle_cnt;
        }
    } else {
        const u8 *stpc = (const u8 *)STPC_PTR;
        if (stpc && *(const u32 *)stpc == MAGIC_MS2P) {
            const struct ms2p_hdr *m2 = (const struct ms2p_hdr *)stpc;
            if (m2->toggle_off != 0u) {
                tbl = (struct sel_toggle_ent *)(STPC_PTR + m2->toggle_off);
                cnt = m2->toggle_cnt;
            }
        }
    }
    if (tbl) {
        u16 *sel = (u16 *)SEL_PTR;
        for (u32 i = 0u; i < cnt; i++) {
            u16 s = tbl[i].slot;
            if (s < 7316u) {
                u16 tmp = sel[s];
                sel[s] = tbl[i].alt_wo;
                tbl[i].alt_wo = tmp;
            }
        }
    }
    g_st->sel_is_arcade = !!g_st->opt_arcade_frames;
}

static void mslug_init_once(void) {
    if (g_st->inited) return;
    g_st->inited = 1;
    g_st->has_8mb = (u8)psx_probe_8mb((volatile u32 *)g_st->stage_buf, 0x80021CF8u);
    g_st->jyo_n_strips = 600u;
    g_st->xa_cur_track = 0xFFFFu;
    g_st->opt_arcade_frames = 1u;
    g_st->opt_red_blood = 1u;
    g_st->opt_fps = 0u;
    g_st->sel_is_arcade = 1u;
    fast_fill(g_st->vram_tag, ~0u, VRAM_TAG_LOCAL);
    enforce_uncensored();
}

/* --- Decoded-Sprite RAM Cache (lower-2MB DMA2-safe ring) --- */
static void dcache_flush(void) {
    g_st->pending_bg = 0u;
    g_st->dc_base = 0u;
    g_st->dc_cap = 0u;
    g_st->dc_wp = 0u;
    g_st->stg_ring_wp = 0u;
    /* The 0xFFFF tag reset also marks every filter bit unseen in 2 MB. */
    fast_fill(g_st->dc_strip, ~0u, sizeof(g_st->dc_strip));
}

static void dcache_init(u32 lo, u32 hi, u32 limit) {
    lo = (lo + 15u) & ~15u;
    hi = hi & ~15u;
    dcache_flush();
    if (hi <= lo) return;
    u32 cap = div_small(hi - lo, STRIP_BYTES);
    if (cap > limit) cap = limit;
    if (cap >= 4u) {
        g_st->dc_base = lo;
        g_st->dc_cap = (u16)cap;
    }
}

/* Decode one MS1D or MS3D strip from `bank` into `dst` (1,792 bytes). */
static void decode_ms_strip(u8 *dst, const u8 *bank, u32 idx) {
    u32 magic     = *(const u32 *)bank;
    u32 n_strips  = *(const u32 *)(bank + 4u);
    u32 model_off = *(const u32 *)(bank + 8u);
    u32 data_off  = *(const u32 *)(bank + 12u);
    if (idx >= n_strips) {
        fast_fill(dst, 0u, STRIP_BYTES);
        return;
    }
    u32 so = *(const u32 *)(bank + 16u + (idx << 2));
    if (magic == MAGIC_MS3D) {
        /* 2 MB hot bank: DSM3 section at +8, its own decoder at +12 (tools/mslug_dsm3.py).
         * The routine uses scratchpad 0x1F800300..0x1F800307 as its row ring. */
        volatile u32 *ring = (volatile u32 *)0x1F800300u;
        u32 r0 = ring[0], r1 = ring[1];
        ((void (*)(const u8 *, u8 *, u32, const u8 *))(bank + data_off))(
            bank + model_off + so, dst, STRIP_BYTES, bank + model_off);
        ring[0] = r0;
        ring[1] = r1;
    } else {
        mslug_dsm_decode_1792(dst, bank + model_off, bank + data_off + so);
    }
}

/* Decode strip `strip_idx` (global index: < jyo_n_strips = JYO, >= jyo_n_strips = STG) into `dst`. */
static void decode_global_strip_to(u8 *dst, u32 strip_idx) {
    u32 jyo_lim = g_st->jyo_n_strips;
    if (g_st->ram8_stage_active) {
        if (strip_idx < jyo_lim) {
            const u8 *src = (const u8 *)(RAM8_JYO_RAW + strip_idx * STRIP_BYTES);
            fast_memcpy32(dst, src, STRIP_BYTES);
        } else {
            u32 s = strip_idx - jyo_lim;
            if (s < g_st->stg_n_strips) {
                const u8 *src = (const u8 *)(RAM8_TAGS - (g_st->stg_n_strips - s) * STRIP_BYTES);
                fast_memcpy32(dst, src, STRIP_BYTES);
            } else {
                fast_fill(dst, 0u, STRIP_BYTES);
            }
        }
        return;
    }

    const u8 *bank;
    u32 idx;
    if (strip_idx < jyo_lim) {
        bank = (const u8 *)JYO_PTR;
        idx = strip_idx;
    } else {
        bank = (const u8 *)STPC_PTR;
        idx = strip_idx - jyo_lim;
        if (*(const u32 *)bank == MAGIC_MS2P) {
            const struct ms2p_hdr *m2 = (const struct ms2p_hdr *)bank;
            if (m2->cold_off != 0u && idx >= m2->fast_n_strips) {
                bank = bank + m2->cold_off;
                idx -= m2->fast_n_strips;
            } else {
                bank = bank + m2->stpc_off;
            }
        }
    }

    u32 magic = *(const u32 *)bank;
    if (magic == MAGIC_MS1D || magic == MAGIC_MS3D) {
        decode_ms_strip(dst, bank, idx);
    } else {
        /* Stock nibble-RLE fallback (STG0, END1, END2, MANU, ART) */
        u32 base_off = *(const u32 *)bank;
        u32 strip_off = *(const u32 *)(bank + 4u + (idx << 2));
        fn_tpc_decomp_orig(dst, 16, 0x0E00, bank + base_off + strip_off);
    }
}

/* On demand, return pixels for DMA. During decode-ahead return NULL for
 * an existing entry and leave both demand counters alone. */
static u8 *dcache_get_strip(u32 strip_idx, int ahead) {
    u32 cap = g_st->dc_cap;
    if (cap == 0u) {
        if (ahead) return 0;
        fn_DrawSync(0);
        decode_global_strip_to(g_st->stage_buf, strip_idx);
        return g_st->stage_buf;
    }
    u16 target = (u16)strip_idx;
    u16 *tags = g_st->dc_strip;
    u32 l2_start = (!g_st->ram8_stage_active && cap >= 12u) ? 4u : 0u;

    /* Fast scan: check ALL slots (both staging ring & L2 victim cache) */
    for (u32 i = 0; i < cap; i++) {
        if (tags[i] == target) {
            if (ahead) return 0;
            g_st->dc_hits++;
            g_st->dc_pending[i] = 1;
            return (u8 *)(g_st->dc_base + i * STRIP_BYTES);
        }
    }
    if (!ahead) g_st->dc_misses++;

    /* Mission 6 bursts reuse expensive strips from the tail of the pack.
     * Give those strips the larger ring on the first miss. Elsewhere,
     * promote a strip only after it has missed twice. */
    u32 slot;
    u8 *seen = g_st->strip_unseen;
    u8 mask = (u8)(1u << (strip_idx & 7u));
    int stage6 = g_st->cur_stage == 6u;
    if (l2_start && !ahead && (stage6 ? strip_idx < 700u :
            strip_idx < FILTER_STRIPS && (seen[strip_idx >> 3] & mask))) {
        if (!stage6) seen[strip_idx >> 3] ^= mask;
        slot = g_st->stg_ring_wp;
        g_st->stg_ring_wp = (u16)((slot + 1u) & 3u);
    } else {
        slot = g_st->dc_wp;
        if (slot < l2_start || slot >= cap) slot = l2_start;
        g_st->dc_wp = (u16)(slot + 1u >= cap ? l2_start : slot + 1u);
    }
    /* A hit can queue the very slot that the next miss would replace.
     * Search the rest of RAM first. When every slot is queued, one
     * fence releases the whole batch. Never stall for a prediction. */
    u32 first = slot;
    while (g_st->dc_pending[slot]) {
        if (++slot == cap) slot = 0;
        if (slot == first) {
            if (ahead) return 0;
            fn_DrawSync(0);
            fast_fill(g_st->dc_pending, 0, cap);
            break;
        }
    }
    g_st->dc_pending[slot] = !ahead;
    tags[slot] = target;
    u8 *dst = (u8 *)(g_st->dc_base + slot * STRIP_BYTES);
    decode_global_strip_to(dst, strip_idx);
    return dst;
}

/* Sprite VRAM Cache Flush hooks (0x80073FC8 & 0x80073AA0) live in hooks/mslug_boot.S
 * so they preserve every register except $a0/$v0/$v1 for translated 68k callers. */

/* --- Hook: Sprite VRAM Cache Lookup (0x80023B38) ---
 * Exact ABI match with stock 0x80023B38(u32 *ctx):
 *   ctx[5]  (0x14): tile_id
 *   ctx[22] (0x58): out tpage
 *   ctx[23] (0x5c): out col (1..14)
 *   ctx[24] (0x60): out row_in_strip (0..13)
 */
void hook_vram_cache_lookup(u32 *ctx) {
    u32 tile_id = ctx[5];
    u32 strip = div14(tile_id);
    u32 row = tile_id - strip * 14u;
    u8 *tags = g_st->ram8_stage_active ? (u8 *)RAM8_TAGS : g_st->vram_tag;
    u32 limit = g_st->ram8_stage_active ? VRAM_TAG_MAX : VRAM_TAG_LOCAL;
    if (strip >= limit) strip = 0u;

    /* Protect frequently used strips in each 2 MB mission. Keep the
     * original cursor outside gameplay and for the expanded packs. */
    int recent = !g_st->ram8_stage_active && g_st->cur_stage;
    u8 vslot = tags[strip];
    u32 cur = vslot;
    if (vslot == 0xFFu) {
        /* VRAM cache MISS: find unmarked victim slot via clock hand */
        u32 max_slots = (u32)(42 - (s32)VRAM_SLOT_RED);
        if (max_slots - 14u > 98u - 14u) max_slots = 14u;
        cur = VRAM_CURSOR;
        if (cur >= max_slots) cur = 0u;
        u32 start = cur;
        /* The game protects slots referenced by the current display list.
         * Among the rest, take an empty or idle slot first. If every candidate
         * was used recently, choose the oldest. Stop after one revolution. */
        u32 victim = max_slots;
        u32 oldest = 0;
        u8 now = (u8)g_st->vblank_cnt;
        do {
            u16 tag = VRAM_SLOT_STRIP[cur];
            if (!(tag & 0x8000u)) {
                u32 age = (u8)(now - g_st->vram_used[cur]);
                if (!recent || tag == 0x7FFFu || age >= 20u) {
                    victim = cur;
                    break;
                }
                if (victim == max_slots || age > oldest) {
                    oldest = age;
                    victim = cur;
                }
            }
            if (++cur == max_slots) cur = 0;
        } while (cur != start);
        if (victim == max_slots) return;
        cur = victim;
        VRAM_CURSOR = (u16)(cur + recent);

        /* Evict old strip tag */
        u32 old_strip = (u32)(VRAM_SLOT_STRIP[cur] & 0x7FFFu);
        if (old_strip < limit) {
            tags[old_strip] = 0xFFu;
        }
        tags[strip] = (u8)cur;
    }
    VRAM_SLOT_STRIP[cur] = (u16)(strip | 0x8000u);

    if (recent) g_st->vram_used[cur] = (u8)g_st->vblank_cnt;
    u32 tp = div14(cur);
    u32 col = cur - tp * 14u;
    u32 tpage = (u32)((s32)(tp + 18u) + (s32)VRAM_BG_OFF);
    ctx[22] = tpage;
    ctx[23] = col + 1u;
    ctx[24] = row;
    if (vslot != 0xFFu) return;

    struct psx_rect rc;
    rc.x = (s16)(0x140u + ((tpage >> 1) << 6) + ((col + 1u) << 2));
    rc.y = (s16)(((tpage & 1u) << 8) + 0x10u);
    rc.w = 4;
    rc.h = 0xE0;

    /* Queue the DMA directly from the decoded strip. */
    g_st->last_miss_strip = (u16)strip;
    u8 *pix = dcache_get_strip(strip, 0);
    fn_LoadImage(&rc, pix);
    VRAM_MISS_CNT = (u16)(VRAM_MISS_CNT + 1u);
}

/* --- Low-level CD-ROM helpers (guarded by cd_busy against VSyncCallback IRQ!) --- */
static void cd_read_lba_to_ram8(u32 start_lba, u32 nsec, u8 *dst) {
    /* DMA3 CANNOT write directly to >= 0x80200000! Stage via 512 KB bursts in idle lower-2MB RAM */
    u32 stage_lo = 0x8015C000u;
    u32 chunk_secs = 256u; /* ends at 0x801DC000, below EX_LO */
    u32 cur_lba = start_lba;
    u32 rem = nsec;
    u8 *wp = dst;
    while (rem > 0u) {
        u32 take = (rem > chunk_secs) ? chunk_secs : rem;
        struct cdl_loc loc;
        lba_to_loc(cur_lba, &loc);
        for (;;) {
            fn_CdControlB(CDL_SETLOC, (u8 *)&loc, 0);
            fn_CdRead((int)take, (u32 *)stage_lo, 0x80);
            if (fn_CdReadSync(0, 0) != -1) break;
        }
        fast_memcpy32(wp, (const void *)stage_lo, take << 11);
        wp += (take << 11);
        cur_lba += take;
        rem -= take;
    }
}

static int cd_read_file_raw(const char *iso_path, u8 *dst, u32 *out_size) {
    char full[48];
    u32 n = 0;
    while (iso_path[n] && n < 40u) { full[n] = iso_path[n]; n++; }
    full[n++] = ';';
    full[n++] = '1';
    full[n] = '\0';

    struct cdl_file cf;
    if (!fn_CdSearchFile(&cf, full)) {
        if (out_size) *out_size = 0u;
        return 0;
    }
    if (out_size) *out_size = cf.size;
    /* Full reads the entire area into SEL or the last map into the cache. */
    if (g_st->opt_arcade_frames == FRAMES_FULL &&
        ((u32)dst == g_st->dc_base || (u32)dst == SEL_PTR) &&
        cf.size > ((DYN_RAM_TOP - (u32)dst) & ~2047u)) return 0;
    u32 nsec = (cf.size + 2047u) >> 11;
    if (nsec == 0u) return 1;

    if ((u32)dst >= 0x80200000u) {
        cd_read_lba_to_ram8(loc_to_lba((const u8 *)&cf.pos), nsec, dst);
        return 1;
    }

    for (;;) {
        fn_CdControlB(CDL_SETLOC, (u8 *)&cf.pos, 0);
        fn_CdRead((int)nsec, (u32 *)dst, 0x80);
        if (fn_CdReadSync(0, 0) != -1) break;
    }
    return 1;
}

/* Save the XA position across the single Full read. */
struct xa_resume_ctx {
    /* GetlocL returns eight bytes. ReadS and ReadN use the first three. */
    _Alignas(4) u8 loc[8];
    u8  active;
    u8  ch;
};

static void xa_pause_save(struct xa_resume_ctx *ctx) {
    ctx->active = 0;
    u16 rem = XA_REM_VSYNC;
    u16 dur = XA_DUR_VSYNC;
    if ((rem | dur) == 0u || rem == 0xFFFFu || XA_CUR_CMD == 0xFFFFu) return;
    /* During a loop seek the drive has no sector header yet. A failed
     * GetlocL used to leave the music off until the next track change. */
    for (int tries = 32; tries; --tries) {
        if (fn_CdControlB(CDL_GETLOCL, 0, ctx->loc)) {
            ctx->ch = (u8)(XA_CUR_CH & 0x0Fu);
            ctx->active = 1;
            return;
        }
        fn_VSync(0);
    }
}

static void xa_resume_fast(const struct xa_resume_ctx *ctx) {
    if (!ctx->active) return;
    u8 filt[4];
    filt[0] = 1;
    filt[1] = ctx->ch;
    fn_CdControlB(CDL_SETFILTER, filt, 0);
    /* Pure 1x XA-ADPCM filtered mode (CdlModeRT | CdlModeSF = 0x48; NO CdlModeDA so PSIO never outputs CD-DA noise!) */
    u8 mode = 0x48u;
    fn_CdControlB(CDL_SETMODE, &mode, 0);
    if (XA_PLAY_FLAGS & 0x04u) {
        fn_CdControl(CDL_READN, (u8 *)ctx->loc, 0);
    } else {
        fn_CdControlB(CDL_READS, (u8 *)ctx->loc, 0);
    }
}

/* --- 8 MB Full-Arcade Pack Loaders (via single \DUMMY.DAT;1 MS8P container!) --- */
_Static_assert(sizeof(struct ms8p_hdr) <= 0x80800000u - RAM8_DIRECTORY, "expansion directory");
static const struct ms8p_hdr *const ms8p = (const struct ms8p_hdr *)RAM8_DIRECTORY;

static int init_ms8p_dir(void) {
    if (g_st->ms8p_lba != 0u) return 1;
    struct cdl_file cf;
    if (!fn_CdSearchFile(&cf, "\\DUMMY.DAT;1")) return 0;
    u32 lba = loc_to_lba((const u8 *)&cf.pos);
    u32 stage_lo = 0x8015C000u;
    for (;;) {
        fn_CdControlB(CDL_SETLOC, (u8 *)&cf.pos, 0);
        fn_CdRead(1, (u32 *)stage_lo, 0x80);
        if (fn_CdReadSync(0, 0) != -1) break;
    }
    const struct ms8p_hdr *h = (const struct ms8p_hdr *)stage_lo;
    if (h->magic != MAGIC_MS8P) return 0;
    fast_memcpy32((void *)RAM8_DIRECTORY, h, sizeof(struct ms8p_hdr));
    g_st->ms8p_lba = lba;
    return 1;
}

static void load_jyo8_once(void) {
    if (g_st->jyo8_loaded) return;
    if (!init_ms8p_dir()) return;
    u32 nsec = (ms8p->jyo_sz + 2047u) >> 11;
    if (nsec == 0u) return;
    cd_read_lba_to_ram8(g_st->ms8p_lba + ms8p->jyo_sec, nsec, (u8 *)RAM8_PAK_BUF);
    const u8 *bank = (const u8 *)RAM8_PAK_BUF;
    if (*(const u32 *)bank != MAGIC_MS1D) return;
    u32 n_strips = *(const u32 *)(bank + 4u);
    u8 *dst = (u8 *)RAM8_JYO_RAW;
    for (u32 i = 0; i < n_strips; i++) {
        decode_ms_strip(dst + i * STRIP_BYTES, bank, i);
    }
    g_st->jyo_n_strips = (u16)n_strips;
    g_st->jyo8_loaded = 1;
}

static int load_stage8_pak(u32 stg_num) {
    load_jyo8_once();
    if (!g_st->jyo8_loaded || stg_num < 1u || stg_num > 6u) return 0;

    u32 psec = ms8p->stg_sec[stg_num - 1u];
    u32 psz  = ms8p->stg_sz[stg_num - 1u];
    u32 nsec = (psz + 2047u) >> 11;
    if (nsec == 0u) return 0;
    cd_read_lba_to_ram8(g_st->ms8p_lba + psec, nsec, (u8 *)RAM8_PAK_BUF);
    const struct mss8_hdr *hdr = (const struct mss8_hdr *)RAM8_PAK_BUF;
    if (hdr->magic != MAGIC_MSS8) return 0;

    /* Copy Full-Arcade unified .SEL into lower-2MB SEL_8MB_ADDR (CPU access fast, DMA-safe) */
    fast_memcpy32((void *)SEL_8MB_ADDR, (const u8 *)RAM8_PAK_BUF + hdr->sel_off, (hdr->sel_size + 3u) & ~3u);
    SEL_PTR = SEL_8MB_ADDR;

    /* The final compressed streams may occupy the bottom of the raw
     * buffer. Unpack from the end so those streams are read first. */
    const u8 *stpc = (const u8 *)RAM8_PAK_BUF + hdr->stpc_off;
    u32 n_st = *(const u32 *)(stpc + 4u);
    /* End each stage at the tags so smaller banks leave more room for compressed data. */
    u8 *dst = (u8 *)(RAM8_TAGS - n_st * STRIP_BYTES);
    for (u32 i = n_st; i-- > 0;) {
        decode_ms_strip(dst + i * STRIP_BYTES, stpc, i);
    }
    g_st->jyo_n_strips = (u16)hdr->jyo_strip_base;
    g_st->stg_n_strips = (u16)n_st;
    g_st->pak8_ptr = RAM8_PAK_BUF;
    g_st->anim_table = RAM8_PAK_BUF + sizeof(struct mss8_hdr);
    g_st->ram8_stage_active = 1;

    /* The decoded strip cache occupies the space from the end of SEL to DYN_RAM_TOP. */
    u32 dc_lo = (SEL_8MB_ADDR + hdr->sel_size + 15u) & ~15u;
    dcache_init(dc_lo, DYN_RAM_TOP, DCACHE_MAX_SLOTS);
    hook_vram_cache_flush();
    g_st->sel_is_arcade = 1u;
    return 1;
}

/* Extract stage number 1..6 if path begins with "\STG1\".."\STG6\", else 0. */
static u32 parse_stg_num(const char *upath) {
    if (upath[0] == '\\' && upath[1] == 'S' && upath[2] == 'T' && upath[3] == 'G' &&
        upath[4] >= '1' && upath[4] <= '6' && upath[5] == '\\') {
        return (u32)(upath[4] - '0');
    }
    return 0u;
}

/* --- Hook: Unified CD File Loader (0x800222BC) --- */
void hook_cd_load_file(const char *path, u8 *dst) {
    mslug_init_once();
    enforce_uncensored();

    char upath[48];
    str_upper_copy(upath, path, sizeof(upath));
    u32 stg = parse_stg_num(upath);

    /* Case 1: STG1..6 mission assets */
    if (stg) {
        const char *fname = upath + 6; /* after "\STGk\" */

        int full = !g_st->has_8mb && g_st->opt_arcade_frames == FRAMES_FULL;
        /* The only S files besides STk.BIN and STk.TIM are Sia.SEL
         * and Sia.TPC, with a = 0, 1 or 2. */
        int sprite = fname[0] == 'S' && fname[1] != 'T';
        int reload = sprite && fname[2] != '0';
        /* Opcode 19 requests SEL and TPC in sequence. Full reads them
         * together once. Mission 3 (bank 4) needs the last change for
         * its large rotating sprites. Other missions use the first. */
        if (reload && (!full || fname[2] != '1' + (stg == 4u) || fname[4] == 'S')) {
            g_st->mid_skips++;
            return;
        }

        /* 1b. Mid-stage JYO.TPC reload (or stage-to-stage JYO.TPC when already resident!) */
        if (str_eq(fname, "JYO.TPC")) {
            if (g_st->has_8mb) {
                if (!g_st->jyo8_loaded) {
                    g_st->cd_busy = 1;
                    load_jyo8_once();
                    g_st->cd_busy = 0;
                } else {
                    g_st->mid_skips++;
                }
                return;
            }
            /* Both 2 MB layouts already include the common sprites. */
            g_st->jyo_n_strips = 0u;
            g_st->mid_skips++;
            return;
        }

        /* 1c. Mid-stage S10.TPC reload in ST1 (already loaded at stage start!) */
        if (sprite && !reload && fname[4] == 'T' &&
            g_st->cur_stage == (u8)stg) {
            g_st->mid_skips++;
            return;
        }

        /* 1d. Stage start: STk.BIN -> marks transition into new stage `stg` */
        if (fname[0] == 'S' && fname[1] == 'T' && str_ends_with(fname, ".BIN")) {
            /* Restore resident pointers while the outgoing table is live. */
            if (g_st->anim_table) sync_animation_scripts(0);
            g_st->anim_table = 0;
            g_st->cur_stage = 0; /* cleared until Sk0.TPC finishes */
            g_st->ram8_stage_active = 0;
            dcache_flush();
            g_st->cd_busy = 1;
            /* Kill XA on stage-start load (stock behavior; new stage BGM starts right after) */
            XA_CUR_CMD = 0xFFFFu;
            XA_DUR_VSYNC = 0xFFFFu;
            XA_REM_VSYNC = 0xFFFFu;
            *(volatile u8 *)0x8003E108u = 0x7Fu;
            u32 sz = 0;
            cd_read_file_raw(upath, dst, &sz);
            /* Wait for CdReadSync and all retries before BIOS card I/O.
             * Keep the XA callback gated until the write has returned. */
            ms1_flush_pending();
            g_st->cd_busy = 0;
            return;
        }

        /* 1e. Stage start: Sk0.SEL */
        if (sprite && fname[4] == 'S') {
            if (g_st->ram8_stage_active && g_st->cur_stage == (u8)stg) {
                /* Already loaded & decoded RAW from STGk8.PAK (e.g. STG5/STG6 B*0.TPV came first) */
                return;
            }
            if (g_st->has_8mb) {
                /* Load the entire Full-Arcade STGk8.PAK right here! */
                g_st->cd_busy = 1;
                if (load_stage8_pak(stg)) {
                    g_st->cur_stage = (u8)stg;
                    sync_arcade_frames_mode();
                    g_st->cd_busy = 0;
                    return;
                }
                g_st->cd_busy = 0;
            }
            if (full) {
                /* B30 uses STPC_PTR as scratch before the combined read. */
                STPC_PTR = (u32)dst;
                SEL_PTR = (u32)dst;
                return;
            }
            /* Optimal and Off share the regular SEL and MS2P. */
            g_st->cd_busy = 1;
            u32 sz = 0;
            cd_read_file_raw(upath, dst, &sz);
            SEL_PTR = (u32)dst;
            /* Place unified Sk0.TPC right after Sk0.SEL (16-byte aligned)! */
            u32 stpc_addr = ((u32)dst + sz + 15u) & ~15u;
            STPC_PTR = stpc_addr;
            g_st->cd_busy = 0;
            return;
        }

        if (sprite) {
            struct xa_resume_ctx xa;
            g_st->cd_busy = 1;
            u32 sz = 0;
            u8 *stpc_dst = (u8 *)STPC_PTR;
            if (full) {
                if (reload) {
                    fn_DrawSync(0);
                    xa_pause_save(&xa);
                } else {
                    /* JYO.TPC is unused on the unified 2 MB path. */
                    str_upper_copy(upath + 6, "JYO.TPC", 8u);
                }
                u8 *sel = (u8 *)SEL_PTR;
                int ok = cd_read_file_raw(upath, sel, &sz);
                if (reload) xa_resume_fast(&xa);
                if (!ok || sz < 80u) {
                    g_st->cd_busy = 0;
                    return;
                }
                u32 off = *(const u32 *)(sel + sz - 4u);
                stpc_dst = sel + off;
                STPC_PTR = (u32)stpc_dst;
                sz -= off;
            } else {
                cd_read_file_raw(upath, stpc_dst, &sz);
            }
            g_st->jyo_n_strips = 0u;
            const u8 *st_bank = stpc_dst;
            if (*(const u32 *)st_bank == MAGIC_MS2P) {
                const struct ms2p_hdr *m2 = (const struct ms2p_hdr *)st_bank;
                g_st->anim_table = (u32)stpc_dst + sizeof(*m2);
                /* Later area reads stop before the resident fast bank. */
                if (reload) sz = m2->stpc_off + m2->stpc_size + 4u;
                u32 total_st = *(const u32 *)(stpc_dst + m2->stpc_off + 4u);
                if (m2->cold_off != 0u) {
                    total_st += *(const u32 *)(stpc_dst + m2->cold_off + 4u);
                }
                g_st->stg_n_strips = (u16)total_st;
            } else {
                g_st->stg_n_strips = (u16)(*(const u32 *)(st_bank + 4u));
            }
            g_st->cur_stage = (u8)stg;
            g_st->sel_is_arcade = 1u;
            sync_arcade_frames_mode();
            if (!reload) fast_fill(&FRAME_STATS[stg - 1u], 0, sizeof(struct frame_stats));
            dcache_init((u32)stpc_dst + sz, DYN_RAM_TOP, DCACHE_2MB_MAX);
            hook_vram_cache_flush();
            g_st->cd_busy = 0;
            return;
        }
    }

    /* Case 2: Non-STG1..6 files (STG0, END1, END2, MANU, ART, VAB, TIM, FIX, COL) */
    if (!str_ends_with(upath, ".VH") && !str_ends_with(upath, ".VB") &&
        !str_ends_with(upath, ".TIM") && !str_ends_with(upath, ".COL") &&
        !str_ends_with(upath, ".FIX")) {
        if (g_st->cur_stage) ms1_flush_pending();
        /* Entering STG0 / END1 / END2 / MANU / ART -> disable 8MB & 2MB STG1..6 caches cleanly */
        if (g_st->anim_table) sync_animation_scripts(0);
        g_st->ram8_stage_active = 0;
        g_st->anim_table = 0;
        g_st->cur_stage = 0;
        g_st->jyo_n_strips = 600u;
        dcache_flush();
    }

    g_st->cd_busy = 1;
    XA_CUR_CMD = 0xFFFFu;
    XA_DUR_VSYNC = 0xFFFFu;
    XA_REM_VSYNC = 0xFFFFu;
    *(volatile u8 *)0x8003E108u = 0x7Fu;
    u32 sz = 0;
    cd_read_file_raw(upath, dst, &sz);
    g_st->cd_busy = 0;
}

/* Upload one strip to background strip slot `vslot` (14 slots per texture page). */
static void transfer_bg_strip(u32 vslot, const void *pixels, int save) {
    u32 tp = div14(vslot);
    u32 col = vslot - tp * 14u;
    struct psx_rect rc;
    rc.x = (s16)(0x140u + ((tp >> 1) << 6) + ((col + 1u) << 2));
    rc.y = (s16)(((tp & 1u) << 8) + 0x10u);
    rc.w = 4;
    rc.h = 0xE0;
    if (save)
        fn_StoreImage(&rc, (void *)pixels);
    else
        fn_LoadImage(&rc, pixels);
}

/* Mission 1 moves forward from B11 to B12. The packer checks that each
 * output is beyond the last byte the reverse decoder still needs. */
#define BG_WORK 0x3900u
#define BG_LATE 92u
static void prepare_bg(u8 *data) {
    u32 i = --((u32 *)data)[1];
    u8 *pixels = i >= BG_LATE ? g_st->stage_buf : data + BG_WORK + i * STRIP_BYTES;
    decode_ms_strip(pixels, data + 772u, i);
    if (i >= BG_LATE) transfer_bg_strip(data[520u + i], pixels, 0);
    if (!i) g_st->pending_bg = 0u;
}

extern void ms1_expand_river(const u8 *data);

/* TPVM fills sequential slots. TPVR is raw. TPVA expands in place. */
static void upload_tpvm_to_vram(const u8 *data) {
    u32 magic = *(const u32 *)data;
    u32 count = *(const u32 *)(data + 4u);
    const u8 *slots = data + 520u;
    const u8 *bank = slots + (magic == MAGIC_TPVM ? 0u : 252u);
    if (magic == MAGIC_TPV2) {
        /* B21 is last in MS2P. Retire the old DMA sources before the
         * last 49 tiles expand into the first 6,272 bytes of that ring. */
        fn_DrawSync(0);
        ms1_expand_river(data);
        magic = MAGIC_TPVR;
    }
    if (magic == MAGIC_TPVA) {
        /* A script skip can request B12 before the idle work is complete. */
        while (*(volatile u32 *)(data + 4u)) {
            fn_DrawSync(0);
            prepare_bg((u8 *)data);
        }
        bank = data + BG_WORK;
        count = BG_LATE;
        magic = MAGIC_TPVR;
    }
    fast_memcpy32((void *)0x8005C498u, data + 8u, 512u);
    for (u32 i = 0; i < count; i++) {
        const u8 *pixels = g_st->stage_buf;
        if (magic != MAGIC_TPVR || !(i & 15u)) fn_DrawSync(0);
        if (magic == MAGIC_TPVR)
            pixels = bank + i * STRIP_BYTES;
        else
            decode_ms_strip(g_st->stage_buf, bank, i);
        /* The first 66 uploads leave pages 16..20 intact. Read back the
         * old cache before B12 claims pages 16 and 17 and opcode 18 clears
         * the tags. Slots 4..73 fit entirely below the next DMA source. */
        if (i == 66u && bank == data + BG_WORK) {
            fn_DrawSync(0);
            dcache_init((u32)data, DYN_RAM_TOP, DCACHE_2MB_MAX);
            for (u32 j = 0; j < 70u; j++) {
                fn_DrawSync(0);
                g_st->dc_strip[j+4] = VRAM_SLOT_STRIP[j] & 0x7fffu;
                transfer_bg_strip(224u + j, (void *)(g_st->dc_base + (4u+j)*STRIP_BYTES), 1);
            }
            g_st->dc_wp = 74u;
            fn_DrawSync(0);
        }
        transfer_bg_strip(magic == MAGIC_TPVM ? i : slots[i], pixels, 0);
    }
    fn_DrawSync(0);
}

/* Upload a stock uncompressed-header .TPV (512B map + stock nibble-RLE TPC) */
static void upload_stock_tpv_to_vram(const u8 *tpv) {
    fast_memcpy32((void *)0x8005C498u, tpv, 512u);
    u32 count = 0;
    for (u32 i = 0; i < 512u; i++) {
        if (tpv[i] != 0xFFu) count++;
    }
    const u8 *tpc_base = tpv + 512u;
    u32 data_off = *(const u32 *)tpc_base;
    for (u32 i = 0; i < count; i++) {
        u32 so = *(const u32 *)(tpc_base + 4u + (i << 2));
        fn_DrawSync(0);
        fn_tpc_decomp_orig(g_st->stage_buf, 16, 0x0E00, tpc_base + data_off + so);
        transfer_bg_strip(i, g_st->stage_buf, 0);
    }
    fn_DrawSync(0);
}

/* --- Hook: Background .TPV Loader (0x80025988) ---
 * NEVER clobbers JYO.TPC or S*.TPC!
 * In 8 MB mode: serves ALL B*0/1/2.TPV straight from preloaded RAM8_PAK_BUF (0 CD reads, 0 audio drop!).
 * In 2 MB mode: reads TPVM safely without touching JYO/S*.TPC, pausing & resuming XA cleanly! */
void hook_tpv_load(const char *path, u8 *dst) {
    mslug_init_once();
    TPV_LOADED_FLG = 0u;
    int disc_map = 0;

    char upath[48];
    str_upper_copy(upath, path, sizeof(upath));
    u32 stg = parse_stg_num(upath);

    /* Both formats share the background directory layout. Some stages
     * ask for their first map before SEL, so load the expanded pack here. */
    _Static_assert(__builtin_offsetof(struct mss8_hdr, tpv) ==
                   __builtin_offsetof(struct ms2p_hdr, tpv), "TPV directory");
    if (stg && g_st->has_8mb && !g_st->ram8_stage_active) {
        g_st->cd_busy = 1;
        if (load_stage8_pak(stg)) {
            g_st->cur_stage = (u8)stg;
            sync_arcade_frames_mode();
        }
        g_st->cd_busy = 0;
    }
    if (stg && g_st->cur_stage == stg) {
        u32 expanded = g_st->ram8_stage_active;
        const u8 *base = (const u8 *)(expanded ? g_st->pak8_ptr : STPC_PTR);
        const struct mss8_hdr *hdr = (const struct mss8_hdr *)base;
        if (!base || hdr->magic != (expanded ? MAGIC_MSS8 : MAGIC_MS2P)) return;
        for (u32 i = 0; i < hdr->n_tpv && i < 2u + expanded; i++) {
            if (!str_eq(upath + 6, hdr->tpv[i].name)) continue;
            g_st->tpv_ram_hits++;
            const u8 *delta = base + hdr->tpv[i].off;
            upload_tpvm_to_vram(delta);
            if (expanded || i) return;
            if ((stg == 2u && g_st->opt_arcade_frames != FRAMES_FULL) ||
                (stg == 1u && hdr->n_tpv == 1u)) {
                /* Last resident transition. Its final DMA has completed
                 * and the live option table precedes the image. */
                dcache_init((u32)delta, DYN_RAM_TOP, DCACHE_2MB_MAX);
            } else if (stg == 1u) {
                u32 end = (u32)base + hdr->tpv[1].off;
                dcache_init(end + BG_WORK + BG_LATE * STRIP_BYTES,
                            DYN_RAM_TOP, DCACHE_2MB_MAX);
                g_st->pending_bg = end;
            }
            return;
        }
        /* Only Full on 2 MB retires B11 for a B12 CD read.
         * Finish sprite DMA before overwriting the cache it reads from. */
        if (expanded || stg != 1u || hdr->n_tpv != 1u ||
            !str_eq(upath + 6, "B12.TPV")) return;
        u32 retired = ((u32)base + hdr->tpv[0].off + 15u) & ~15u;
        if (retired != g_st->dc_base || retired >= DYN_RAM_TOP) return;
        dst = (u8 *)retired;
        fn_DrawSync(0);
        disc_map = 1;
    }

    g_st->cd_busy = 1;
    struct xa_resume_ctx xactx;
    xa_pause_save(&xactx);

    u32 size;
    if ((!stg || !g_st->cur_stage || disc_map) && cd_read_file_raw(upath, dst, &size)) {
        if (disc_map) {
            if (size >= 772u && *(const u32 *)dst == MAGIC_TPVD)
                upload_tpvm_to_vram(dst);
            dcache_init((u32)dst, DYN_RAM_TOP, DCACHE_2MB_MAX);
        } else if (*(const u32 *)dst == MAGIC_TPVM)
            upload_tpvm_to_vram(dst);
        else
            upload_stock_tpv_to_vram(dst);
    }

    xa_resume_fast(&xactx);
    g_st->cd_busy = 0;
}

/* Each command precedes an effect that needs several strips at once.
 * Index ranges follow the final 2 MB pack order. Once the first strip
 * appears, let normal eviction resume even if the script is waiting. */
struct burst {
    u32 command;
    u16 first, stop;
};
static const struct burst groups[] __attribute__((section(".groups"))) = {
    {0x8011F7B8, 418, 421},
    {0x801319AC, 213, 221},
    {0x80130490, 319, 333},
    {0x80138ECC, 373, 387},
    {0x80139E8C, 406, 419},
    {0x80139EF4, 407, 419},
    {0x801319E4, 189, 192},
    {0},
};

static __attribute__((noinline, section(".hint"))) const struct burst *find_burst(void) {
    u32 pc = *(volatile u32 *)0x80010084u;
    for (const struct burst *g = groups; g->command; ++g) {
        if (pc == g->command) {
            /* The river fight repeats after the first upload. Keep
             * preparing any of these three strips that get evicted. */
            if (g->first == 189u) return g;
            if (g_st->vram_tag[g->first] != 0xff) g_st->burst_done = (u8)pc;
            if (g_st->burst_done == (u8)pc) return 0;
            return g;
        }
    }
    g_st->burst_done = 0;
    return 0;
}

/* --- Hook: VSync(mode) in main() (0x80021DBC) — Uncensored lock, Native FPS & HBlank Decode-Ahead --- */
static void ms1_fix_puts(int col, int row, const char *s, u32 pal) {
    int x = col << 3;
    int y = row << 3;
    u32 base = ((pal & 0xFu) << 12) | 0x300u;
    while (*s) {
        fn_fix_put(x, y, (int)(base | (u8)*s++));
        x += 8;
    }
}

int hook_vsync_frame(int mode) {
    mslug_init_once();
    enforce_uncensored();

    /* Update the FPS window from the 60 Hz VSyncCallback counter. */
    g_st->fps_frames++;
    u32 vb = g_st->vblank_cnt;
    u32 dt = vb - g_st->fps_last_vb;
    if (dt >= 60u) {
        u32 fps = div_small(g_st->fps_frames * 60u, dt);
        if (fps > 60u) fps = 60u;
        g_st->fps_val = (u8)fps;
        g_st->fps_frames = 0u;
        g_st->fps_last_vb = vb;
    }
    if (g_st->opt_fps && g_st->cur_stage != 0u) {
        char fbuf[8];
        u32 v = g_st->fps_val;
        u32 tens = 0u;
        while (v >= 10u) { v -= 10u; tens++; }
        fbuf[0] = (tens > 0u) ? (char)('0' + tens) : ' ';
        fbuf[1] = (char)('0' + v);
        fbuf[2] = 'F';
        fbuf[3] = 'P';
        fbuf[4] = 'S';
        fbuf[5] = '\0';
        ms1_fix_puts(33, 27, fbuf, 2u);
    }

    /* Evaluate achievements and queue unlocks before DrawOTag. */
    ms1_ex_frame_tick();

    /* The 2 MB layer hook terminates an empty OT[4] after the background
     * list. Finish the same back buffer with sprites and the HUD before
     * VBlank. Other frames still need the complete list. */
    u32 cur_buf = *(const volatile u32 *)0x8003E08Cu;
    u32 *ot = (u32 *)(0x80046940u + (cur_buf & 1u) * 0x118u);
    fn_DrawOTag(ot[4] == 0x00FFFFFFu ? ot + 5 : ot);

    /* Take one strip while the GPU draws. On a known approach, start
     * early enough to leave 168 scanlines for a decode and the final fence. */
    if (!g_st->ram8_stage_active && g_st->cur_stage && g_st->dc_cap >= 12u) {
        const struct ms2p_hdr *p = (const struct ms2p_hdr *)STPC_PTR;
        if (p && p->magic == MAGIC_MS2P) {
            /* Full has no live SEL toggles. Its strip numbers are local
             * to this area, including the hints in the undo records. */
            if (!p->toggle_cnt && p->toggle_off) {
                typedef void (*ahead_fn)(u8 *(*)(u32, int), const struct ms2p_hdr *);
                ((ahead_fn)((u32)p + p->toggle_off))(dcache_get_strip, p);
                goto after_ahead;
            }
            const struct burst *group = find_burst();
            u32 first = group ? group->first : g_st->last_miss_strip + 1u;
            u32 end = group ? group->stop : first + 4u;
            u32 threshold = group ? 356u : 170u;
            /* After the gunboat's first burst (80138ECC), slots 4410
             * and 4412 can miss on eight cold strips in a single frame.
             * Stage the first four at the normal idle threshold. Only
             * Mission 5 Optimal/Off uses the 463-strip fast bank. */
            u32 limit = p->fast_n_strips;
            if (g_st->burst_done == 0xccu && limit == 463u && g_st->vram_tag[961] == 0xff) {
                first = 961u;
                end = limit = 965u;
            }
            /* Full strips past the admission filter still have local VRAM tags. */
            _Static_assert(FILTER_STRIPS <= VRAM_TAG_LOCAL, "MS2P tags");
            for (u32 i = first; i < end && i < limit; ++i) {
                if ((u16)(HW_HBLANK_CNT - g_st->vsync_hblank) >= threshold) break;
                if (g_st->vram_tag[i] == 0xff && dcache_get_strip(i, 1)) {
                    ++g_st->da_decoded;
                    break;
                }
            }
        }
    }

after_ahead:
    if (g_st->pending_bg && (u16)(HW_HBLANK_CNT - g_st->vsync_hblank) < 320u)
        prepare_bg((u8 *)g_st->pending_bg);

    /* No more strip requests until DrawSync returns. Reset the current
     * cache's reservations while the GPU finishes the display list. */
    fast_fill(g_st->dc_pending, 0, g_st->dc_cap);
    fn_DrawSync(0);
    ms1_draw_popup();

    /* When drawing crosses the target interrupt by a few scanlines, the
     * display is still blank. VSync(1) reads the timer without waiting a
     * whole extra refresh. Keep the stock wait outside that short window. */
    int ret = 0;
    if (mode >= 2) {
        u32 now = g_st->vblank_cnt;
        u32 tgt = g_st->pace_target_vb;
        if (tgt == 0u || (s32)(now - tgt) > 4 || (s32)(tgt - now) > 4) {
            tgt = now + (u32)mode;
        }
        if ((s32)(g_st->vblank_cnt - tgt) >= 0) {
            int early = !g_st->ram8_stage_active && g_st->cur_stage &&
                        (u16)(HW_HBLANK_CNT - g_st->blank_start) < 8u;
            ret = fn_VSync(early);
        } else {
            while ((s32)(g_st->vblank_cnt - tgt) < 0) {
                ret = fn_VSync(0);
            }
        }
        g_st->pace_target_vb = g_st->vblank_cnt + (u32)mode;
    } else {
        ret = fn_VSync(mode);
        g_st->pace_target_vb = g_st->vblank_cnt + 2u;
    }
    /* Measure complete intervals between consecutive active P1 frames.
     * The next deadline is two VBlanks after this swap, including when
     * a long decode forced the scheduler to rebase its target. */
    u32 index = g_st->cur_stage - 1u;
    if (!g_st->ram8_stage_active && index < 6u) {
        struct frame_stats *s = &FRAME_STATS[index];
        u32 previous = s->previous;
        if (mode == 2 && *(volatile u8 *)0x800100BAu &&
                *(volatile u8 *)0x800106A8u == 1 && !*(volatile u8 *)0x80017DBCu) {
            u32 current = g_st->pace_target_vb;
            s->previous = current;
            if (previous) {
                u32 gap = current - previous;
                s->intervals++;
                if (gap > 2u) {
                    s->late++;
                    s->extra += gap - 2u;
                    if (gap > s->longest) {
                        s->longest = gap;
                        s->command = *(volatile u32 *)0x80010084u;
                    }
                }
            }
        } else {
            s->previous = 0;
        }
    }
    g_st->vsync_hblank = HW_HBLANK_CNT;
    return ret;
}

/* --- Hook: XA Loop Checker in VSyncCallback (0x80026BD0) ---
 * Guards CD hardware with `cd_busy` AND applies beat-exact seamless XA loops! */
void hook_xa_loop_tick(void) {
    g_st->blank_start = HW_HBLANK_CNT;
    g_st->vblank_cnt++;
    if (g_st->cd_busy) return;

    u16 rem = XA_REM_VSYNC;
    u16 dur = XA_DUR_VSYNC;
    if ((rem | dur) == 0u || rem == 0xFFFFu) return;

    u16 tid = XA_CUR_TRACK_ID;
    u8 flags = XA_PLAY_FLAGS;

    /* Check if this track has a beat-exact seamless loop entry (and is a looping track!) */
    if (tid < XA_LOOP_COUNT && (flags & 0x09u) == 0u && g_xa_loops[tid].end_sec != 0u) {
        /* 1x CD-ROM (75 disc sectors/sec) = 60 VSyncs/sec -> 1 VSync = 1.25 disc sectors -> vsync = sec * 4 / 5 */
        u16 end_vsync = (u16)div_small((u32)g_xa_loops[tid].end_sec * 4u, 5u);
        u16 start_vsync = (u16)div_small((u32)g_xa_loops[tid].start_sec * 4u, 5u);
        u16 elapsed = (dur >= rem) ? (u16)(dur - rem) : 0u;
        if (elapsed >= end_vsync) {
            /* Seamless beat-exact jump to lba + loop_start_sec WITHOUT zeroing volume! */
            u32 fidx = XA_CUR_FILE;
            u32 base_lba = loc_to_lba(XA_LBA_TABLE + (fidx << 2));
            struct cdl_loc target;
            lba_to_loc(base_lba + g_xa_loops[tid].start_sec, &target);
            u8 rcmd = (flags & 0x04u) ? CDL_READN : CDL_READS;
            fn_CdControlF(rcmd, (u8 *)&target);
            /* Reset countdown so elapsed == start_vsync! */
            XA_REM_VSYNC = (u16)(dur - start_vsync);
            return;
        }
        XA_REM_VSYNC = (u16)(rem - 1u);
        return;
    }

    /* Stock non-seamless fallback (jingles & non-looping tracks) */
    if (rem != 0u) {
        XA_REM_VSYNC = (u16)(rem - 1u);
        return;
    }
    if (flags & 0x09u) {
        XA_REM_VSYNC = 0xFFFFu;
    } else {
        XA_REM_VSYNC = dur;
    }
    if (flags & 0x01u) {
        fn_SsSetSerialVol(0, 0, 0);
        XA_MIX_VOL[0] = 0; XA_MIX_VOL[1] = 0; XA_MIX_VOL[2] = 0; XA_MIX_VOL[3] = 0;
        fn_CdMix((void *)XA_MIX_VOL);
        fn_CdControlF(0x07u, 0); /* CdlMute / stop */
    } else {
        u32 fidx = XA_CUR_FILE;
        u8 rcmd = (flags & 0x04u) ? CDL_READN : CDL_READS;
        fn_CdControlF(rcmd, (u8 *)(XA_LBA_TABLE + (fidx << 2)));
    }
}

/* =========================================================================
 * Native Main Menu EX OPTIONS & 2MB/8MB Operating-Mode Indicator
 *
 * Adds "EX OPTIONS" directly to the Main Menu (below OPTION), opens a native
 * MS1 orange-header panel (spr=0x00002028, 13x5 tiles) using MS1's own menu
 * stack & FIX font, and prints clean "2MB MODE" / "8MB MODE" on Main Menu.
 * Zero floating OSD dialogs, zero hotkeys, zero DrawSync(0) stalls!
 * ========================================================================= */

struct ms1_menu_item {
    u32 str_ptr;
    u32 cb_ptr;
    u32 pad0;
    u32 pad1;
};

struct ms1_menu_hdr {
    u32 wh;          /* low byte = width tiles, byte 1 = height tiles */
    u32 spr_id;      /* 0xFFFFFFFF = no box, 0x00002028 = OPTION orange-header box */
    u32 cancel_cb;   /* 0x80077258 = close submenu */
    u32 draw_cb;     /* per-frame extra draw callback */
    u32 init_cb;
    u32 resume_cb;
    u32 flags;
};

static const char str_load_game[]  = "LOAD GAME\xFE";
static const char str_ach_menu[]   = "ACHIEVEMENTS\xFE";
static const char str_ex_options[] = "EX OPTIONS\xFE";
static const char str_ex_arcade[] __attribute__((section(".helmet"))) = "ARCADE FRAMES\xFE";
static const char str_ex_blood[]   = "BLOOD\xFE";
static const char str_ex_fps[]     = "FPS METER\xFE";
static const char str_ex_popups[]  = "ACH POPUPS\xFE";
static const char str_ex_cont[]     = "INF CONTINUES\xFE";
static const char str_ex_auto[]     = "AUTOFIRE\xFE";
static const char str_ex_exit[]    = "EXIT\xFE";
static const char str_ach_blank[]  = " \xFE";

/* Normal Main Menu (8 items: ARCADE MISSION + LOAD GAME + stock 4 + ACHIEVEMENTS + EX OPTIONS) */
struct {
    struct ms1_menu_hdr  hdr;
    struct ms1_menu_item items[8];
    u32                  term;
} const ms1_main_norm_desc = {
    { 0x0000080Eu, 0xFFFFFFFFu, 0u, (u32)ms1_menu_main_draw, 0u, 0u, 0u },
    {
        { 0x80072DA8u, 0x80073490u, 0u, 0u },               /* ARCADE MISSION */
        { (u32)str_load_game, (u32)ms1_menu_load_game, 0u, 0u }, /* LOAD GAME */
        { 0x80072DB8u, 0x80073508u, 0u, 0u },               /* HOW TO PLAY    */
        { 0x80072DD0u, 0x80073568u, 0u, 0u },               /* COMBAT SCHOOL  */
        { 0x80072DC4u, 0x80073900u, 0u, 0u },               /* ART GALLERY    */
        { 0x80072DE0u, 0x80073598u, 0u, 0u },               /* OPTION         */
        { (u32)str_ach_menu, (u32)ms1_menu_open_ach, 0u, 0u }, /* ACHIEVEMENTS */
        { (u32)str_ex_options, (u32)ms1_menu_open_ex, 0u, 0u }, /* EX OPTIONS  */
    },
    0xFFFFFFFFu,
};

/* Unlocked Main Menu (9 items: ARCADE MISSION + LOAD GAME + stock 4 + ACHIEVEMENTS + EX OPTIONS + ANOTHER STORY) */
struct {
    struct ms1_menu_hdr  hdr;
    struct ms1_menu_item items[9];
    u32                  term;
} const ms1_main_unlock_desc = {
    { 0x0000090Eu, 0xFFFFFFFFu, 0u, (u32)ms1_menu_main_draw, 0u, 0u, 0u },
    {
        { 0x80072DA8u, 0x80073490u, 0u, 0u },               /* ARCADE MISSION */
        { (u32)str_load_game, (u32)ms1_menu_load_game, 0u, 0u }, /* LOAD GAME */
        { 0x80072DB8u, 0x80073508u, 0u, 0u },               /* HOW TO PLAY    */
        { 0x80072DD0u, 0x80073568u, 0u, 0u },               /* COMBAT SCHOOL  */
        { 0x80072DC4u, 0x80073900u, 0u, 0u },               /* ART GALLERY    */
        { 0x80072DE0u, 0x80073598u, 0u, 0u },               /* OPTION         */
        { (u32)str_ach_menu, (u32)ms1_menu_open_ach, 0u, 0u }, /* ACHIEVEMENTS */
        { (u32)str_ex_options, (u32)ms1_menu_open_ex, 0u, 0u }, /* EX OPTIONS  */
        { 0x80072DE8u, 0x800735E0u, 0u, 0u },               /* ANOTHER STORY  */
    },
    0xFFFFFFFFu,
};

/* Native EX OPTIONS submenu panel (widened 21x7 native OPTION box spr=0x2066!) */
struct {
    struct ms1_menu_hdr  hdr;
    struct ms1_menu_item items[7];
    u32                  term;
} const ms1_ex_opt_desc = {
    { 0x00000715u, 0x00002066u, (u32)ms1_menu_ex_close, (u32)ms1_menu_ex_draw, 0u, 0u, 0u },
    {
        { (u32)str_ex_arcade, (u32)ms1_menu_ex_item0, 0u, 0u },
        { (u32)str_ex_blood,  (u32)ms1_menu_ex_item1, 0u, 0u },
        { (u32)str_ex_fps,    (u32)ms1_menu_ex_item2, 0u, 0u },
        { (u32)str_ex_popups, (u32)ms1_menu_ex_item3, 0u, 0u },
        { (u32)str_ex_cont,   (u32)ms1_menu_ex_item3, 0u, 0u },
        { (u32)str_ex_auto,   (u32)ms1_menu_ex_item3, 0u, 0u },
        { (u32)str_ex_exit,   (u32)ms1_menu_ex_close, 0u, 0u },
    },
    0xFFFFFFFFu,
};

/* Native Achievements Viewer overlay descriptor (suspends Main Menu; cancel_cb cleanly restores Main Menu!) */
struct {
    struct ms1_menu_hdr  hdr;
    struct ms1_menu_item items[1];
    u32                  term;
} const ms1_ach_viewer_desc = {
    { 0x00000101u, 0xFFFFFFFFu, (u32)ms1_menu_close_ach, (u32)ms1_menu_ach_draw, 0u, 0u, 0u },
    {
        { (u32)str_ach_blank, (u32)ms1_menu_ex_noop, 0u, 0u },
    },
    0xFFFFFFFFu,
};

/* Main Menu draw_cb: print 2MB/8MB mode, save badge & achievements count */
void ms1_main_draw_c(u8 *task) {
    mslug_init_once();
    ms1_ex_main_menu_draw(task);
}

/* "EX" sits in the orange header, left of "OPTION" and half a cell off the text grid.
 * The stock close clears whole cells only, so it leaves these two letters behind. */
__attribute__((noinline, section(".close"))) static void ms1_ex_title(const u8 *task, int e, int x) {
    int hx = (task[0x76] + 1) * 8 + 2;
    int hy = (task[0x77] - 2) * 8 + 4;
    fn_fix_put(hx, hy, e);
    fn_fix_put(hx + 8, hy, x);
}

void ms1_ex_close_c(u8 *task) {
    ms1_ex_title(task, 0x320, 0x320);
}

/* EX OPTIONS draw_cb: print live settings in MS1 native font (2=white selected, 5=grey unselected) */
void ms1_ex_draw_c(u8 *task) {
    u32 sel = (u32)task[0x75];
    int col = (int)task[0x76];
    int row = (int)task[0x77];
    ms1_ex_title(task, 0x2300 | 'E', 0x2300 | 'X');
    u8 mode = g_st->opt_arcade_frames;
    const char *label = !mode ? "    OFF" :
                        (g_st->has_8mb || mode == FRAMES_FULL) ? "   FULL" : "OPTIMAL";
    ms1_fix_puts(col + 14, row, label, (sel == 0u) ? 2u : 5u);
    ms1_fix_puts(col + 18, row + 1, g_st->opt_red_blood     ? "RED" : "WHT", (sel == 1u) ? 2u : 5u);
    for (u32 i = 2u; i < 6u; i++) {
        int on = (i == 2u) ? g_st->opt_fps : ms1_ex_get_option((int)i - 3);
        ms1_fix_puts(col + 18, row + (int)i, on ? " ON" : "OFF", (sel == i) ? 2u : 5u);
    }
}

void ms1_apply_frame_mode(void) {
    u8 mode = g_st->opt_arcade_frames;
    if (mode > FRAMES_FULL || g_st->has_8mb) g_st->opt_arcade_frames = mode != 0;
    enforce_uncensored();
}

void ms1_ex_toggle_arcade_c(u8 *task) {
    (void)task;
    u8 mode = g_st->opt_arcade_frames;
    g_st->opt_arcade_frames = mode ? mode - 1u : (g_st->has_8mb ? 1u : FRAMES_FULL);
    sync_arcade_frames_mode();
    ms1_ex_mark_dirty();
}

void ms1_ex_toggle_blood_c(u8 *task) {
    (void)task;
    g_st->opt_red_blood ^= 1u;
    enforce_uncensored();
    ms1_ex_mark_dirty();
}

__attribute__((section(".fix"))) void ms1_ex_toggle_fps_c(u8 *task) {
    (void)task;
    g_st->opt_fps ^= 1u;
    ms1_ex_mark_dirty();
}
