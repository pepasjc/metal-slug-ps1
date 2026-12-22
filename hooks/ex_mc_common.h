/* Shared Memory Card & Achievement Runtime Helpers for Metal Slug 1 & Metal Slug X.
 * Uses direct PS1 BIOS B0:32/34/35/36 stubs (declared in assembly entry files).
 */
#ifndef EX_MC_COMMON_H
#define EX_MC_COMMON_H

#include <stdint.h>
#include "ex_ach_dict.h"

/* Direct PS1 BIOS B0 syscalls (implemented as tiny 3-insn leaf stubs in boot/entry asm) */
extern int ex_bios_open(const char *path, int mode);
extern int ex_bios_read(int fd, void *buf, int len);
extern int ex_bios_write(int fd, const void *buf, int len);
extern int ex_bios_close(int fd);

#define EX_POPUP_QMAX     8u
#ifndef EX_POPUP_FRAMES
#define EX_POPUP_FRAMES   105u
#endif

/* Compact runtime state for Saves + Achievements + Light Popups (192 bytes) */
struct ex_ach_rt {
    struct ex_mc_payload mc;     /* 128 B mirrored MC payload */
    uint8_t  mc_loaded;          /* 1 after boot MC probe */
    uint8_t  mc_present;         /* 1 if bu00: or bu10: save succeeded/found */
    uint8_t  mc_slot;            /* 0 = bu00:, 1 = bu10: */
    uint8_t  mc_dirty;           /* 1 if achievements/options changed and need flush */
    uint8_t  pop_q[EX_POPUP_QMAX];
    uint8_t  pop_head;
    uint8_t  pop_tail;
    uint8_t  pop_cur;            /* 0xFF = none active */
    uint8_t  pop_timer;          /* frames remaining for active light popup */
    /* Per-mission / per-run tracking for RetroAchievements */
    uint8_t  run_active;         /* 1 when tracking an Arcade run */
    uint8_t  run_no_cont;        /* 1 while zero continues used this run */
    uint8_t  stg_no_death;       /* 1 while zero deaths in current mission */
    uint8_t  stg_no_gren;        /* 1 while zero grenades thrown in current mission */
    uint8_t  prev_lives;         /* P1 lives on previous frame */
    uint8_t  prev_gren;          /* P1 grenades on previous frame */
    uint8_t  prev_cont;          /* continues on previous frame */
    uint8_t  prev_stage;         /* previous mission index (0xFF = menu) */
    uint8_t  gren_thrown;        /* grenades thrown in current mission */
    uint8_t  load_pending;       /* 1 when Main Menu LOAD GAME was triggered */
    uint8_t  pause_sel;          /* 0=RESUME, 1=SAVE GAME, 2=EXIT TO TITLE */
    uint8_t  pause_msg;          /* 0=none, 1=SAVED!, 2=NO MEMORY CARD, 3=SAVE ERROR */
    uint8_t  pause_msg_t;        /* feedback banner timer */
    uint8_t  ach_open;           /* 1 if Achievements viewer is open */
    uint8_t  ach_sel;            /* selected achievement index */
    uint8_t  ach_top;            /* scroll top index */
    uint32_t run_frames;         /* 30 Hz frames elapsed since Mission 1 start */
    uint32_t prev_pows;          /* previous POW count in current mission */
    uint32_t stg_items;          /* collected items/score pickups in current mission */
    uint32_t prev_score;         /* previous P1 score */
    uint8_t  prev_weapon;        /* previous P1 weapon ID */
    uint8_t  clear_latched;      /* prevents double-firing mission clear on same stage */
    uint8_t  save_just_loaded;   /* 1 while restoring continues after LOAD GAME */
    uint8_t  active_slot;        /* 0..2: selected/active save slot for Save & Load menus */
};

static inline struct ex_mc_slot *ex_mc_slot_ptr(struct ex_mc_payload *mc, uint8_t idx) {
    return (idx == 0u) ? &mc->slot0 : &mc->extra[(idx > 2u ? 2u : idx) - 1u];
}

static inline uint32_t ex_mc_slot_count(const struct ex_mc_payload *mc) {
    uint32_t n = 0u;
    if (mc->flags & 1u) n++;
    if (mc->flags & 2u) n++;
    if (mc->flags & 4u) n++;
    return n;
}

static inline uint8_t ex_mc_first_slot(const struct ex_mc_payload *mc) {
    if (mc->flags & 1u) return 0u;
    if (mc->flags & 2u) return 1u;
    if (mc->flags & 4u) return 2u;
    return 0u;
}

static inline int ex_ach_has(const struct ex_ach_rt *rt, uint32_t id) {
    if (id < 32u) return (int)((rt->mc.ach_lo >> id) & 1u);
    if (id < 64u) return (int)((rt->mc.ach_hi >> (id - 32u)) & 1u);
    return 0;
}

static inline uint32_t ex_ach_pts(const uint8_t *pts5, uint32_t id) {
    uint8_t b = pts5[id >> 1];
    uint32_t n = (id & 1u) ? (uint32_t)(b >> 4) : (uint32_t)(b & 0x0Fu);
    return n * 5u;
}

static __attribute__((noinline)) void ex_ach_unlock(struct ex_ach_rt *rt, uint32_t id, uint32_t max_count) {
    if (id >= max_count) return;
    if (ex_ach_has(rt, id)) return;
    if (id < 32u) rt->mc.ach_lo |= (1u << id);
    else          rt->mc.ach_hi |= (1u << (id - 32u));
    rt->mc_dirty = 1u;
    if (rt->mc.opt_popups) {
        uint8_t next = (uint8_t)((rt->pop_tail + 1u) & (EX_POPUP_QMAX - 1u));
        if (next != rt->pop_head) {
            rt->pop_q[rt->pop_tail] = (uint8_t)id;
            rt->pop_tail = next;
        }
    }
}

static inline void ex_popup_tick(struct ex_ach_rt *rt) {
    if (rt->pop_timer > 0u) {
        rt->pop_timer--;
        if (rt->pop_timer == 0u)
            rt->pop_cur = 0xFFu;
    }
    if (rt->pop_timer == 0u && rt->pop_head != rt->pop_tail) {
        rt->pop_cur = rt->pop_q[rt->pop_head];
        rt->pop_head = (uint8_t)((rt->pop_head + 1u) & (EX_POPUP_QMAX - 1u));
        rt->pop_timer = EX_POPUP_FRAMES;
    }
}

static inline void ex_mc_init_defaults(struct ex_ach_rt *rt, uint32_t magic) {
    uint8_t *p = (uint8_t *)&rt->mc;
    int i;
    for (i = 0; i < (int)sizeof(rt->mc); i++) p[i] = 0;
    rt->mc.magic = magic;
    rt->mc.version = EX_MC_VER;
    rt->mc.opt_arcade_frames = 1u;
    rt->mc.opt_red_blood = 1u;
    rt->mc.opt_fps = 0u;
    rt->mc.opt_popups = 1u;
    rt->pop_cur = 0xFFu;
    rt->prev_stage = 0xFFu;
}

/* Format path "buX0:<name>" into dst */
static inline void ex_mc_make_path(char *dst, uint8_t slot, const char *name) {
    int i = 0;
    dst[0] = 'b'; dst[1] = 'u'; dst[2] = (char)('0' + (slot & 1u)); dst[3] = '0'; dst[4] = ':';
    while (name[i] && i < 24) {
        dst[5 + i] = name[i];
        i++;
    }
    dst[5 + i] = '\0';
}

/* Load 512-byte EX save block (header + icon + 128B payload) from bu00: or bu10:.
 * Uses caller-supplied 512-byte scratch buffer to keep stack tiny!
 * Returns 1 if valid EX save loaded, 0 otherwise. */
static __attribute__((noinline)) int ex_mc_load_file(struct ex_ach_rt *rt, const char *fname, uint32_t magic, uint8_t *buf512) {
    char path[32];
    uint8_t slot;
    for (slot = 0; slot < 2u; slot++) {
        int fd, n;
        ex_mc_make_path(path, slot, fname);
        fd = ex_bios_open(path, 0x0001); /* O_RDONLY */
        if (fd < 0) continue;
        n = ex_bios_read(fd, buf512, 512);
        ex_bios_close(fd);
        if (n == 512) {
            const struct ex_mc_payload *pl = (const struct ex_mc_payload *)(buf512 + 0x100);
            uint32_t csum = ex_fnv1a((const uint8_t *)pl, 124);
            if (pl->magic == magic && pl->version == EX_MC_VER && pl->checksum == csum) {
                uint8_t *dst = (uint8_t *)&rt->mc;
                const uint8_t *src = (const uint8_t *)pl;
                int i;
                for (i = 0; i < 128; i++) dst[i] = src[i];
                rt->mc_present = 1u;
                rt->mc_slot = slot;
                rt->mc_dirty = 0u;
                return 1;
            }
        }
    }
    return 0;
}

/* Save 512-byte EX save block to bu00: (or bu10: fallback).
 * Returns 1 on success, 0 on failure (no card / full). */
static __attribute__((noinline)) int ex_mc_save_file(struct ex_ach_rt *rt, const char *fname, const char *sc_title,
                                  uint32_t magic, uint8_t *buf512) {
    char path[32];
    int i;
    uint8_t first_slot = rt->mc_present ? rt->mc_slot : 0u;
    uint8_t attempt;

    rt->mc.magic = magic;
    rt->mc.version = EX_MC_VER;
    rt->mc.checksum = ex_fnv1a((const uint8_t *)&rt->mc, 124);

    ex_mc_build_sc_hdr(buf512, sc_title);
    for (i = 0; i < 128; i++) buf512[0x80 + i] = ex_mc_icon_pix[i];
    for (i = 0; i < 128; i++) buf512[0x100 + i] = ((const uint8_t *)&rt->mc)[i];
    for (i = 0; i < 128; i++) buf512[0x180 + i] = 0;

    for (attempt = 0; attempt < 2u; attempt++) {
        uint8_t slot = (uint8_t)((first_slot + attempt) & 1u);
        int fd, n;
        ex_mc_make_path(path, slot, fname);
        fd = ex_bios_open(path, 0x0002); /* O_WRONLY existing */
        if (fd < 0) {
            /* Create 1-block file: O_CREAT (0x0200) | (1 block << 16) = 0x00010200 */
            fd = ex_bios_open(path, 0x00010200);
            if (fd < 0) continue;
            ex_bios_close(fd);
            fd = ex_bios_open(path, 0x0002);
            if (fd < 0) continue;
        }
        n = ex_bios_write(fd, buf512, 512);
        ex_bios_close(fd);
        if (n == 512) {
            rt->mc_present = 1u;
            rt->mc_slot = slot;
            rt->mc_dirty = 0u;
            return 1;
        }
    }
    return 0;
}

#endif /* EX_MC_COMMON_H */
