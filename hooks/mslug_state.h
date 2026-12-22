/* Shared resident state layout for Metal Slug PS1 Restored (SLPS_009.50).
 *
 * User RAM only (0x801F9D00..0x801FEFFF, strictly above MET.EXE's 0x801F9600..0x801F9CFF scratch!):
 *   0x801F9D00..0x801F9D8F : Six 2 MB frame timing records
 *   0x801F9D90..0x801FD9FF : Resident hook code + RO data
 *   0x801FDA00..0x801FEFFF : Resident state `struct mslug_state`
 *   0x801FF000..0x801FFFFF : Main stack (4 KB; stock sp0 = 0x801FFFF0)
 *
 * Kernel RAM (0x80000000..0x8000FFFF) and libetc IRQ stack (0x80038438..0x80039418)
 * are NEVER touched.
 */
#ifndef MSLUG_STATE_H
#define MSLUG_STATE_H

#define RESIDENT_LO      0x801F9D90
#define RESIDENT_HI      0x801FDA00
#define STATE_LO         0x801FDA00
#define STATE_HI         0x801FF000

/* Scratchpad backup & vram_tag offsets inside struct mslug_state (compile-time verified) */
#define FIRE_CNT         0x801FEFE0  /* fire_cnt below */
#define DSM_SP_BAK_OFF   0
#define VRAM_TAG_OFF     0x300

/* Fixed 2 MB layout for resident DSX JYO.TPC at top of dynamic RAM (strictly below EX_LO = 0x801F6500!) */
#define JYO_2MB_ADDR     0x801A2000u
#define EX_LO            0x801F6500u
#define EX_HI            0x801F9600u   /* 12,544 B contiguous Save/Pause/RetroAchievements module */
#define DYN_RAM_TOP      0x801F6500u

/* 8 MB expansion RAM layout (0x80200000..0x807FFFFF = 6,144 KB; CPU-only!) */
#define RAM8_JYO_RAW     0x80200000u
/* Decode the shared bank before reading the first stage into this buffer. */
#define RAM8_PAK_BUF     0x80580000u
#define RAM8_STG_MIN     0x80642400u
#define RAM8_TAGS        0x807FF000
#define RAM8_DIRECTORY   0x807FFFC0u

/* Fixed 8 MB lower-2MB SEL address (above largest ST6.BIN end 0x8013A3A8) */
#define SEL_8MB_ADDR     0x8013AC00u

/* The local VRAM tags stay in place to preserve the menu addresses.
 * Expanded stages use RAM8_TAGS after the final decoded strip. */
#define VRAM_TAG_LOCAL   2588u
#define VRAM_TAG_MAX     4032u
#define FRAMES_FULL      2u
#define FILTER_STRIPS    1248u
#define DCACHE_MAX_SLOTS 342u
#define DCACHE_2MB_MAX   264u
#define STRIP_BYTES      1792u

#define MAGIC_MS1D       0x4431534Du   /* 'MS1D' DSM1 strip bank */
#define MAGIC_MS3D       0x4433534Du   /* 'MS3D' DSM3 strip bank carrying its own decoder (2 MB hot bank) */
#define MAGIC_MS2P       0x5032534Du   /* 'MS2P' 2 MB sprite banks and optional map deltas */
#define MAGIC_MSS8       0x3853534Du   /* 'MSS8' 8MB full-arcade stage pack */
#define MAGIC_MS8P       0x5038534Du   /* 'MS8P' DUMMY.DAT 8MB pack directory */
#define MAGIC_TPVM       0x4D565054u   /* 'TPVM' 512B map + MS1D full TPV */
#define MAGIC_TPVR       0x52565054u   /* 'TPVR' same delta header with raw strips for DMA */
#define MAGIC_TPV2       0x32565054u   /* 'TPV2' B21 ends with 49 pairs of matching tiles */
#define MAGIC_TPVD       0x44565054u   /* 'TPVD' compressed map delta */
#define MAGIC_TPVA       0x41565054u   /* 'TPVA' Mission 1 reverse expansion */

#ifndef __ASSEMBLER__
#include <stdint.h>

struct mss8_tpv_ent {
    char     name[12];
    uint32_t off;
    uint32_t size;
};

struct sel_toggle_ent {
    uint16_t slot;
    uint16_t alt_wo;
};

struct ms2p_hdr {
    uint32_t magic;          /* MAGIC_MS2P */
    uint32_t stpc_off;       /* offset to fast MS3D strip bank (strips 0..fast_n_strips-1) */
    uint32_t stpc_size;
    uint32_t cold_off;       /* offset to compact MS3D strip bank (strips >= fast_n_strips), 0 if none */
    uint32_t cold_size;
    uint32_t fast_n_strips;  /* number of strips in fast bank */
    uint32_t n_tpv;          /* 0..2 preloaded TPVD delta entries */
    uint32_t toggle_off;     /* SEL toggles, or Full prefetch entry when count is zero */
    uint32_t toggle_cnt;
    struct mss8_tpv_ent tpv[2];
};

struct mss8_hdr {
    uint32_t magic;          /* MAGIC_MSS8 */
    uint32_t jyo_strip_base; /* strip index where stage strips begin */
    uint32_t sel_off;
    uint32_t sel_size;
    uint32_t stpc_off;
    uint32_t stpc_size;
    uint32_t n_tpv;
    uint32_t toggle_off;     /* offset to sel_toggle_ent[toggle_cnt] for live ARCADE FRAMES ON/OFF */
    uint32_t toggle_cnt;
    struct mss8_tpv_ent tpv[3];
};

struct ms8p_hdr {
    uint32_t magic;       /* MAGIC_MS8P */
    uint32_t jyo_sec;     /* sector offset from DUMMY.DAT LBA */
    uint32_t jyo_sz;
    uint32_t stg_sec[6];  /* STG1..STG6 sector offsets */
    uint32_t stg_sz[6];
};

struct mslug_state {
    /* +0x000: 20-byte scratchpad save area for mslug_dsm.S / mslug_dsx.S (must be at offset 0!) */
    uint32_t spad_save[5];
    uint32_t anim_table;

    /* +0x018: Runtime flags & mode */
    uint8_t  inited;
    uint8_t  has_8mb;
    volatile uint8_t cd_busy;
    uint8_t  burst_done;        /* low command byte of the effect already seen */
    uint8_t  jyo8_loaded;       /* 1 if 8MB Full-Arcade JYO is decoded at RAM8_JYO_RAW */
    uint8_t  ram8_stage_active; /* 1 if current stage uses 8MB raw strips */
    uint8_t  cur_stage;         /* 1..6 when in STG1..6, 0 otherwise */
    uint8_t  xa_loop_init;

    /* +0x020: Strip bank parameters */
    uint16_t jyo_n_strips;      /* 600 stock, ~608 in 2MB enhanced, 2048 in 8MB Full-Arcade */
    uint16_t stg_n_strips;
    uint16_t last_miss_strip;   /* hint for HBlank decode-ahead */
    uint16_t vsync_hblank;      /* Timer 1 HBlank snapshot right after VSync returns */

    /* +0x028: Decoded-Sprite RAM Cache (lower-2MB DMA2-safe ring) */
    uint32_t dc_base;
    uint16_t dc_cap;            /* number of 1,792-byte slots (<= DCACHE_MAX_SLOTS) */
    uint16_t dc_wp;             /* ring write pointer (0..dc_cap-1) */
    uint32_t dc_hits;
    uint32_t dc_misses;

    /* +0x038: XA seamless loop tracking */
    uint32_t xa_track_lba;      /* base LBA of currently playing XA file */
    uint16_t xa_cur_track;      /* 0xFFFF = none */
    uint16_t xa_loop_start_sec; /* 0 = stock */
    uint16_t xa_loop_end_sec;   /* 0 = stock */
    uint16_t xa_vsync_elapsed;  /* VSyncs since track start / loop */

    /* +0x048: Stage 8MB active PAK pointer & counters */
    uint32_t pak8_ptr;          /* RAM8_PAK_BUF when ram8_stage_active */
    uint32_t ms8p_lba;          /* LBA of DUMMY.DAT MS8P container (0 = not cached) */
    uint32_t mid_skips;         /* count of skipped mid-stage reloads */
    uint32_t tpv_ram_hits;      /* count of 0-CD-read TPV loads (both 2MB TPVD & 8MB TPVM!) */
    /* dcache slot -> strip index tag (0xFFFF = empty), 342 * 2 = 684 B */
    union {
        uint16_t dc_strip[DCACHE_MAX_SLOTS];
        struct {
            uint16_t dc_2mb[DCACHE_2MB_MAX];
            uint8_t strip_unseen[(FILTER_STRIPS + 7u) / 8u];
        };
    };

    /* strip index -> VRAM cache slot (0xFF = not in VRAM) */
    uint8_t  vram_tag[VRAM_TAG_LOCAL];
    /* Low VBlank byte for each of the 98 stock slots, rounded to a word.
     * Only the eviction score uses it. A wrap cannot invalidate a tag. */
    uint8_t  vram_used[100];
    /* LoadImage queues a pointer. Keep its pixels until DrawSync. */
    uint8_t  dc_pending[(DCACHE_MAX_SLOTS + 3u) & ~3u];

    /* Dedicated 1,792-byte DMA2 staging buffer for TPV & fallback decodes */
    uint8_t  stage_buf[STRIP_BYTES];

    uint16_t stg_ring_wp;       /* rotating 4-slot DMA staging cursor for cold 1st-hit strips */

    /* EX OPTIONS & Operating Mode OSD state (kept at end so VRAM_TAG_OFF stays 0x300!) */
    uint8_t  opt_arcade_frames; /* 0 Off, 1 Optimal on 2 MB or Full on 8 MB, 2 Full on 2 MB */
    uint8_t  opt_red_blood;     /* 1 = ON (default, uncensored), 0 = OFF */
    uint8_t  opt_fps;           /* 0 = OFF (default), 1 = ON */
    uint8_t  sel_is_arcade;     /* 1 if active .SEL currently has arcade offsets, 0 if stock */
    uint8_t  ex_open;           /* 1 if EX OPTIONS overlay is currently open */
    uint8_t  ex_sel;            /* selected row 0..4 */
    uint8_t  fire_cnt;          /* autofire clock, one step per player and game frame */
    uint8_t  fps_val;           /* measured displayed FPS */
    uint16_t pad_prev;          /* previous P1 PsyQ pad bitmask */
    uint16_t pad_cur;           /* latest raw P1 PsyQ pad bitmask */
    uint16_t fps_frames;        /* frames rendered in current 1-sec window */
    volatile uint16_t blank_start; /* Timer 1 at VBlank callback entry */
    volatile uint32_t vblank_cnt; /* 60Hz VBlank counter incremented in VSyncCallback */
    uint32_t fps_last_vb;       /* vblank_cnt at start of current FPS window */
    uint32_t pace_target_vb;    /* 1-VBlank-granular 30 FPS pacing target (no VSync(2) double-drop!) */

    uint32_t da_decoded;        /* strips pre-decoded by idle decode-ahead */
    uint32_t pending_bg;        /* B12 delta while B11 is on screen */
};

#define g_st ((struct mslug_state *)STATE_LO)

#endif /* !__ASSEMBLER__ */
#endif /* MSLUG_STATE_H */
