// SPDX-FileCopyrightText: Copyright 2026 Unicorn Overlord Companion Contributors
// SPDX-License-Identifier: GPL-3.0-or-later
#include "core/mods/dsmod_module_abi.h"
#include "core/mods/dsmod_module_extensions.h"
#include "uo_data.h"

#include <math.h>
#include <stdarg.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define UO_TITLE_ID UINT64_C(0x010069401ADB8000)
#define UO_BUILD_FULL "C841FFE2717FF03A13990480C51DA73F091C04FA000000000000000000000000"
#define UO_BUILD_SHORT "C841FFE2717FF03A"
#define EXPORT __attribute__((visibility("default")))

/* Verified v1.05 (C841FFE2717FF03A) main-relative offsets */
enum {
    OFF_CLASS_TABLE     = 0x00D2DFC8u, /* .rodata, stride 0x58, 75 entries */
    OFF_RAPPORT_CONVS   = 0x027F7CD8u, /* .data, stride 0x28, 376 entries */
    OFF_QUEST_TABLE     = 0x028039A0u, /* .data, stride 0x40, 187 entries */
    OFF_SAVE_MGR_PTR    = 0x028FE100u, /* .bss -> [+0xF8] = SAVE_BUF */
    OFF_FIELD_MGR_PTR   = 0x02904348u, /* .bss -> Overworld Field Manager */
    OFF_STAGE_MGR_PTR   = 0x02904948u, /* .bss -> Active Stage Battle Manager */

    SAVE_GOLD           = 0x000020u,
    SAVE_FAME           = 0x000024u,
    SAVE_ITEMS          = 0x0000A0u, /* stride 20, max 3800 */
    SAVE_CHARAS         = 0x02AF40u, /* stride 464, max 500 */
    SAVE_CHARA_COUNT    = 0x063984u,
    SAVE_SQUADS         = 0x10D870u, /* stride 1720, 10 squads */
    SAVE_BONDS          = 0x1B5830u, /* stride 1316, max 164 */
    SAVE_QUEST_STATUS   = 0x422980u, /* u32[188]: 1=pre, 2=open, 3=done, 4=fail */
    SAVE_PINNED_QUEST   = 0x4231A0u, /* i32, -1 if none */

    FIELD_CLOCK_FRAMES  = 0x00AD78u,
    FIELD_SYM_MGR_PTR   = 0x00AE40u, /* -> [+0x3F8] -> [+0xB0] X, [+0xB8] Y */
    FIELD_IN_STAGE_PTR  = 0x00AEC8u,

    STAGE_TIMER_FRAMES  = 0x0008B0u,
    STAGE_VALOR_GAUGE   = 0x0009E4u,
    STAGE_VALOR_PTS     = 0x0009E8u,
    STAGE_UNIT_MGR_PTR  = 0x000AC8u,

    MAX_CHARS           = 200,
    MAX_SQUADS          = 10,
    MAX_CONVS           = 380,
    MAX_QUESTS          = 188,
    MAX_BOND_PAIRS      = 512,
    ALLY_ROWS           = 8,
    RAPPORT_ROWS        = 8,
    QUEST_ROWS          = 8,
};

typedef struct ClassMeta {
    uint8_t stam;
    uint8_t f50; /* bit0=promo, 2=inf, 3=cav, 4=fly, 5=arm, 6=scout, 7=arch */
    uint8_t f51; /* bit0=caster, 4=healer, 5=magic, 6=can_promo */
} ClassMeta;

typedef struct RapportConvDef {
    uint16_t name_a;
    uint16_t name_b;
    uint8_t conv_lv; /* 1..3 */
    float pos_x;
    float pos_y;
} RapportConvDef;

typedef struct QuestDef {
    uint16_t id;
    uint8_t qtype;  /* 0=Main, 1=Side, 2=Overworld, 3=Liberation, 4=Treasure */
    uint8_t region; /* UoRegion */
    char code[36];
} QuestDef;

typedef struct LiveChar {
    uint32_t cid;
    uint32_t form_id;
    uint16_t name_id;
    uint16_t lv;
    uint32_t exp;
    uint8_t cls;
    uint8_t grid_pos; /* 0..5, 0xFF=bench */
    uint8_t status;   /* bit0=leader, bit4=merc, bit5=inactive */
    uint8_t dew_sum;
    uint8_t eq_count;
    uint8_t squad_idx; /* 0..9, 0xFF=bench */
    uint8_t ap;
    uint8_t pp;
    uint8_t stam;
    uint8_t promoted;
    uint8_t can_promote;
    uint8_t f50;
    uint8_t f51;
    uint16_t rapport_hearts;
    char name[28];
} LiveChar;

typedef struct LiveSquad {
    uint32_t squad_id;
    uint8_t valid;
    uint8_t max_slots;
    uint8_t member_count;
    int16_t slot_char_idx[6]; /* index into State.chars, -1 if empty */
    int16_t leader_char_idx;
    int avg_lv;
    int rapport_links;
} LiveSquad;

typedef struct BondPair {
    int16_t idx_a;
    int16_t idx_b;
    uint16_t pts;
    uint16_t watched;
    uint8_t lv;          /* 0..3 */
    uint8_t max_convs;   /* 0..3 from game table */
    uint8_t ready_conv;  /* 1..3 if an unwatched conv is ready now, else 0 */
    uint16_t pts_to_next;
    float conv_x;
    float conv_y;
    uint8_t has_conv_pos;
} BondPair;

typedef struct UoState {
    /* Cached static tables read from guest main once */
    int tables_loaded;
    ClassMeta classes[80];
    RapportConvDef convs[MAX_CONVS];
    int conv_count;
    QuestDef quests[MAX_QUESTS];
    int quest_def_count;

    /* Live telemetry */
    int in_game;
    uint32_t gold;
    uint32_t fame;
    int renown_rank;
    uint32_t honors;
    uint32_t coliseum_coins;
    uint32_t divine_shards;
    int item_types;
    int equip_count;

    /* Overworld & stage */
    int in_stage;
    uint64_t clock_frames;
    int clock_hour;
    int clock_min;
    int is_night;
    int has_pos;
    float pos_x;
    float pos_y;
    int current_region;
    uint32_t valor_pts;
    uint32_t valor_gauge;
    uint64_t stage_timer_frames;
    int stage_player_units;
    int stage_enemy_units;

    /* Roster, squads, bonds, quests */
    LiveChar chars[MAX_CHARS];
    int char_count;
    int unique_recruited_count;
    uint8_t hero_recruited[UO_HERO_COUNT];
    uint8_t region_visited[6];

    LiveSquad squads[MAX_SQUADS];
    int active_squad_count;

    BondPair bonds[MAX_BOND_PAIRS];
    int bond_count;
    int ready_conv_count;
    int promotable_count;

    uint8_t quest_status[MAX_QUESTS];
    int pinned_quest_id;
    int active_quest_count;
    int completed_quest_count;

    /* UI selection state */
    int sel_squad;
    int squad_view;     /* 0=Formation & Advisor, 1=Class Counter Matrix */
    int ally_filter;    /* 0=Recruited, 1=Bench, 2=Promotable, 3=Unrecruited */
    int ally_page;
    int ally_sel_row;
    int rapport_filter; /* 0=Ready Convs, 1=Near Next Lv, 2=All Bonds */
    int rapport_page;
    int quest_filter;   /* 0=Active, 1=Completed, 2=By Region, 3=Missables */
    int quest_page;
    int guide_tab;      /* 0=Economy, 1=Counters, 2=Tactics, 3=Valor & Towns */

    /* Settings flags read from host snapshot */
    int hide_spoilers;
    int show_tips;
    int show_rapport_locs;

    uint64_t last_heavy_tick;
} UoState;

/* ---------- safe memory helpers ---------- */
static int rmem(const EdenDsmodHostApi *h, uint64_t addr, void *out, size_t sz) {
    if (!h || !addr || addr < 0x10000000ULL) return 0;
    return h->read_memory(h->userdata, addr, out, sz) != 0;
}

static uint64_t ru64(const EdenDsmodHostApi *h, uint64_t addr) {
    uint64_t v = 0;
    return rmem(h, addr, &v, sizeof(v)) ? v : 0;
}

static uint32_t ru32(const EdenDsmodHostApi *h, uint64_t addr) {
    uint32_t v = 0;
    return rmem(h, addr, &v, sizeof(v)) ? v : 0;
}

static int32_t ri32(const EdenDsmodHostApi *h, uint64_t addr) {
    int32_t v = 0;
    return rmem(h, addr, &v, sizeof(v)) ? v : 0;
}

static float rf32(const EdenDsmodHostApi *h, uint64_t addr, int *ok) {
    float v = 0.0f;
    int res = rmem(h, addr, &v, sizeof(v));
    if (ok) *ok = res;
    return res ? v : 0.0f;
}

static uint64_t data_addr(const EdenDsmodHostApi *h, uint32_t off, int64_t reloc) {
    uint64_t a = h->main_base + off;
    if (reloc != 0 && !h->is_mapped(h->userdata, a, 8)) {
        a = (uint64_t)((int64_t)h->main_base + (int64_t)off + reloc);
    }
    return a;
}

static void pub_i(const EdenDsmodHostApi *h, const char *k, int64_t v) {
    h->publish_i64(h->userdata, k, v);
}

static void pub_s(const EdenDsmodHostApi *h, const char *k, const char *v) {
    h->publish_text(h->userdata, k, v ? v : "");
}

static void pub_sf(const EdenDsmodHostApi *h, const char *k, const char *fmt, ...) {
    char buf[256];
    va_list ap;
    va_start(ap, fmt);
    vsnprintf(buf, sizeof(buf), fmt, ap);
    va_end(ap);
    h->publish_text(h->userdata, k, buf);
}

static void format_num(uint32_t v, char *out, size_t cap) {
    if (v >= 1000000u)
        snprintf(out, cap, "%u,%03u,%03u", v / 1000000u, (v / 1000u) % 1000u, v % 1000u);
    else if (v >= 1000u)
        snprintf(out, cap, "%u,%03u", v / 1000u, v % 1000u);
    else
        snprintf(out, cap, "%u", v);
}

static int infer_region_from_code(const char *code) {
    if (!code || !code[0]) return UO_REG_OTHER;
    if (strstr(code, "_C") || strstr(code, "_CORNIA")) return UO_REG_CORNIA;
    if (strstr(code, "_D") || strstr(code, "INTRO_D")) return UO_REG_DRAKENHOLD;
    if (strstr(code, "_E") || strstr(code, "INTRO_E")) return UO_REG_ELHEIM;
    if (strstr(code, "_B") || strstr(code, "INTRO_B")) return UO_REG_BASTORIAS;
    if (strstr(code, "_A") || strstr(code, "INTRO_A")) return UO_REG_ALBION;
    if (strstr(code, "_Z")) return UO_REG_CORNIA;
    return UO_REG_OTHER;
}

static int infer_region_from_pos(float x, float y) {
    /* Approximate Fevrith world map quadrants from overworld coordinates */
    if (x < -12000.0f) return UO_REG_ALBION;
    if (y < -4000.0f) return UO_REG_BASTORIAS;
    if (x > 3500.0f && y > 1000.0f) return UO_REG_DRAKENHOLD;
    if (x < -4000.0f && y > 9000.0f) return UO_REG_ELHEIM;
    return UO_REG_CORNIA;
}

static void humanize_quest_code(const char *code, char *out, size_t cap) {
    const char *p = code;
    if (strncmp(p, "UC_QUESTID_", 11) == 0) p += 11;
    if (strncmp(p, "OW_", 3) == 0) p += 3;

    if (strcmp(p, "INTRO_D") == 0) { snprintf(out, cap, "Drakenhold Main Entry"); return; }
    if (strcmp(p, "INTRO_E") == 0) { snprintf(out, cap, "Elheim Main Entry"); return; }
    if (strcmp(p, "INTRO_B") == 0) { snprintf(out, cap, "Bastorias Main Entry"); return; }
    if (strcmp(p, "INTRO_A") == 0) { snprintf(out, cap, "Albion Main Entry"); return; }
    if (strncmp(p, "TREASURE_", 9) == 0) { snprintf(out, cap, "Treasure Map %s", p + 9); return; }
    if (strncmp(p, "ANGEL_", 6) == 0) { snprintf(out, cap, "Divine Shard Offering %s", p + 6); return; }
    if (strncmp(p, "GRAVEYARD_", 10) == 0) { snprintf(out, cap, "Cemetery Restoration (%s)", p + 10); return; }
    if (strncmp(p, "FREESTAGE", 9) == 0) { snprintf(out, cap, "Auxiliary Sigil Trial"); return; }
    if (strncmp(p, "TU_MAP_", 7) == 0) { snprintf(out, cap, "Quarry / Map Survey %s", p + 7); return; }
    if (strncmp(p, "TK_", 3) == 0) { snprintf(out, cap, "Town Liberation %s", p + 3); return; }
    if (strncmp(p, "GK_", 3) == 0) { snprintf(out, cap, "Stronghold Siege %s", p + 3); return; }

    /* Clean underscores -> spaces */
    size_t j = 0;
    for (size_t i = 0; p[i] && j + 1 < cap; ++i) {
        out[j++] = (p[i] == '_') ? ' ' : p[i];
    }
    out[j] = '\0';
}

/* ---------- one-time static table loading from running game ---------- */
static void load_static_tables(UoState *st, const EdenDsmodHostApi *h, int64_t reloc) {
    if (st->tables_loaded) return;

    /* 1. ClassDef table (.rodata @ 0xD2DFC8, stride 0x58) */
    uint8_t cbuf[0x58];
    int got_any_cls = 0;
    for (int i = 1; i < 76; ++i) {
        if (rmem(h, h->main_base + OFF_CLASS_TABLE + (uint64_t)i * 0x58u, cbuf, sizeof(cbuf))) {
            uint32_t stam = 0;
            memcpy(&stam, cbuf + 0x30, 4);
            st->classes[i].stam = (uint8_t)(stam > 9 ? 6 : stam);
            st->classes[i].f50 = cbuf[0x50];
            st->classes[i].f51 = cbuf[0x51];
            if (stam > 0) got_any_cls = 1;
        }
    }
    if (!got_any_cls) return;

    /* 2. Rapport Conv table (.data @ 0x27F7CD8, stride 0x28, 376 entries) */
    uint64_t conv_base = data_addr(h, OFF_RAPPORT_CONVS, reloc);
    uint8_t rbuf[0x28];
    st->conv_count = 0;
    for (int i = 1; i <= 376 && st->conv_count < MAX_CONVS; ++i) {
        if (!rmem(h, conv_base + (uint64_t)i * 0x28u, rbuf, sizeof(rbuf))) break;
        uint32_t id = 0, na = 0, nb = 0, clv = 0;
        float px = 0.0f, py = 0.0f;
        memcpy(&id, rbuf + 0x00, 4);
        memcpy(&na, rbuf + 0x04, 4);
        memcpy(&nb, rbuf + 0x08, 4);
        memcpy(&clv, rbuf + 0x18, 4);
        memcpy(&px, rbuf + 0x20, 4);
        memcpy(&py, rbuf + 0x24, 4);
        if (id == 0 || na == 0 || nb == 0 || clv == 0 || clv > 3) continue;
        RapportConvDef *c = &st->convs[st->conv_count++];
        c->name_a = (uint16_t)na;
        c->name_b = (uint16_t)nb;
        c->conv_lv = (uint8_t)clv;
        c->pos_x = px;
        c->pos_y = py;
    }

    /* 3. Quest Def table (.data @ 0x28039A0, stride 0x40, 187 entries) */
    uint64_t q_base = data_addr(h, OFF_QUEST_TABLE, reloc);
    uint8_t qbuf[0x40];
    st->quest_def_count = 0;
    for (int i = 1; i < MAX_QUESTS; ++i) {
        if (!rmem(h, q_base + (uint64_t)i * 0x40u, qbuf, sizeof(qbuf))) break;
        uint32_t qid = 0, qtype = 0;
        uint64_t sptr = 0;
        memcpy(&qid, qbuf + 0x00, 4);
        memcpy(&sptr, qbuf + 0x08, 8);
        memcpy(&qtype, qbuf + 0x10, 4);
        if (qid != (uint32_t)i) continue;
        QuestDef *qd = &st->quests[i];
        qd->id = (uint16_t)qid;
        qd->qtype = (uint8_t)(qtype <= 4 ? qtype : 2);
        qd->code[0] = '\0';
        /* In relocated runtime memory sptr is either full guest VA or main-relative */
        if (sptr > 0 && sptr < 0x4000000ULL) sptr += h->main_base;
        if (sptr >= 0x10000000ULL) {
            rmem(h, sptr, qd->code, sizeof(qd->code) - 1);
            qd->code[sizeof(qd->code) - 1] = '\0';
        }
        qd->region = (uint8_t)infer_region_from_code(qd->code);
        st->quest_def_count++;
    }

    if (st->quests[1].code[0] != '\0') {
        st->tables_loaded = 1;
    }
}

static const char *compass_dir(float dx, float dy) {
    if (fabsf(dx) < 80.0f && fabsf(dy) < 80.0f) return "HERE";
    /* Note: on Fevrith overworld, +X is East, -Y is North (or +Y South). */
    double ang = atan2((double)dy, (double)dx) * 180.0 / 3.14159265;
    if (ang >= -22.5 && ang < 22.5) return "E";
    if (ang >= 22.5 && ang < 67.5) return "SE";
    if (ang >= 67.5 && ang < 112.5) return "S";
    if (ang >= 112.5 && ang < 157.5) return "SW";
    if (ang >= -67.5 && ang < -22.5) return "NE";
    if (ang >= -112.5 && ang < -67.5) return "N";
    if (ang >= -157.5 && ang < -112.5) return "NW";
    return "W";
}

/* ---------- live state sampling ---------- */
static void sample_heavy(UoState *st, const EdenDsmodHostApi *h, uint64_t save_buf) {
    /* 1. Inventory scan (Honors=3, Coliseum=4, Divine Shards=5, totals) */
    st->honors = 0;
    st->coliseum_coins = 0;
    st->divine_shards = 0;
    st->item_types = 0;
    st->equip_count = 0;
    uint8_t iblk[20 * 64];
    for (int base = 0; base < 3800; base += 64) {
        int n = (3800 - base < 64) ? (3800 - base) : 64;
        if (!rmem(h, save_buf + SAVE_ITEMS + (uint64_t)base * 20u, iblk, (size_t)n * 20u)) break;
        int done = 0;
        for (int k = 0; k < n; ++k) {
            uint32_t iid = 0, idx = 0;
            uint16_t cnt = 0;
            memcpy(&iid, iblk + k * 20 + 0, 4);
            memcpy(&idx, iblk + k * 20 + 4, 4);
            memcpy(&cnt, iblk + k * 20 + 8, 2);
            if (idx == 0) { done = 1; break; }
            if (iid == 3) st->honors = cnt;
            else if (iid == 4) st->coliseum_coins = cnt;
            else if (iid == 5) st->divine_shards = cnt;
            if (cnt > 0) st->item_types++;
            else st->equip_count++;
        }
        if (done) break;
    }

    /* 2. Characters scan (SAVE_BUF + 0x2AF40, stride 464) */
    uint32_t raw_cnt = ru32(h, save_buf + SAVE_CHARA_COUNT);
    if (raw_cnt > 500) raw_cnt = 500;
    st->char_count = 0;
    st->promotable_count = 0;
    memset(st->hero_recruited, 0, sizeof(st->hero_recruited));
    memset(st->region_visited, 0, sizeof(st->region_visited));
    st->region_visited[UO_REG_CORNIA] = 1;

    uint8_t cbuf[464];
    for (uint32_t i = 0; i < raw_cnt && st->char_count < MAX_CHARS; ++i) {
        if (!rmem(h, save_buf + SAVE_CHARAS + (uint64_t)i * 464u, cbuf, sizeof(cbuf))) break;
        uint32_t cid = 0, form = 0, exp = 0;
        uint16_t nid = 0, lv = 0;
        memcpy(&cid, cbuf + 0, 4);
        if (cid == 0xFFFFFFFFu) break;
        uint8_t status = cbuf[460];
        if (status & (1u << 5)) continue; /* inactive / removed */

        memcpy(&form, cbuf + 4, 4);
        memcpy(&nid, cbuf + 52, 2);
        memcpy(&exp, cbuf + 56, 4);
        memcpy(&lv, cbuf + 60, 2);

        LiveChar *c = &st->chars[st->char_count++];
        memset(c, 0, sizeof(*c));
        c->cid = cid;
        c->form_id = form;
        c->grid_pos = cbuf[32];
        c->cls = cbuf[40];
        c->name_id = nid;
        c->exp = exp;
        c->lv = lv;
        c->status = status;
        c->squad_idx = 0xFF;

        uint32_t dew = 0;
        for (int d = 0; d < 10; ++d) dew += cbuf[64 + d];
        c->dew_sum = (uint8_t)(dew > 255 ? 255 : dew);

        uint8_t eqc = 0;
        for (int e = 0; e < 4; ++e) {
            uint32_t eqv = 0;
            memcpy(&eqv, cbuf + 76 + e * 4, 4);
            if (eqv != 0) eqc++;
        }
        c->eq_count = eqc;

        if (c->cls < 80) {
            ClassMeta cm = st->classes[c->cls];
            c->stam = cm.stam ? cm.stam : 6;
            c->f50 = cm.f50;
            c->f51 = cm.f51;
            c->promoted = (uint8_t)(cm.f50 & 1u);
            c->can_promote = (uint8_t)((!c->promoted) && ((cm.f51 & 0x40u) != 0));
        } else {
            c->stam = 6;
        }
        c->ap = c->promoted ? 2 : 1;
        c->pp = c->promoted ? 2 : 1;
        if (c->can_promote) st->promotable_count++;

        const UoHeroInfo *hi = uo_find_hero(nid);
        if (hi) {
            snprintf(c->name, sizeof(c->name), "%s", hi->name);
            int idx = (int)(hi - UO_HEROES);
            if (idx >= 0 && idx < UO_HERO_COUNT) {
                st->hero_recruited[idx] = 1;
                if (hi->region < 6) st->region_visited[hi->region] = 1;
            }
        } else if (nid == 0 || (status & 0x10u)) {
            snprintf(c->name, sizeof(c->name), "Merc (%s)", uo_class_name(c->cls));
        } else {
            snprintf(c->name, sizeof(c->name), "Ally #%u", (unsigned)nid);
        }
    }

    st->unique_recruited_count = 0;
    for (int i = 0; i < UO_HERO_COUNT; ++i) {
        if (st->hero_recruited[i]) st->unique_recruited_count++;
    }

    /* 3. Squads scan (SAVE_BUF + 0x10D870, stride 1720, 10 squads) */
    st->active_squad_count = 0;
    uint8_t sbuf[48];
    for (int s = 0; s < MAX_SQUADS; ++s) {
        LiveSquad *sq = &st->squads[s];
        memset(sq, 0, sizeof(*sq));
        sq->leader_char_idx = -1;
        for (int k = 0; k < 6; ++k) sq->slot_char_idx[k] = -1;

        if (!rmem(h, save_buf + SAVE_SQUADS + (uint64_t)s * 1720u, sbuf, sizeof(sbuf))) continue;
        uint32_t sid = 0, valid = 0;
        memcpy(&sid, sbuf + 0x00, 4);
        memcpy(&valid, sbuf + 0x20, 4);
        sq->squad_id = sid;
        sq->valid = (uint8_t)(valid == 1 ? 1 : 0);
        sq->max_slots = sbuf[0x2A];
        if (sq->max_slots > 6) sq->max_slots = 5;

        int lv_sum = 0;
        for (int k = 0; k < 6; ++k) {
            uint32_t mcid = 0;
            memcpy(&mcid, sbuf + 0x04 + k * 4, 4);
            if (mcid == 0xFFFFFFFFu) continue;
            for (int ci = 0; ci < st->char_count; ++ci) {
                if (st->chars[ci].cid == mcid) {
                    sq->slot_char_idx[k] = (int16_t)ci;
                    sq->member_count++;
                    lv_sum += st->chars[ci].lv;
                    st->chars[ci].squad_idx = (uint8_t)s;
                    if (st->chars[ci].status & 1u) sq->leader_char_idx = (int16_t)ci;
                    break;
                }
            }
        }
        if (sq->member_count > 0) {
            sq->avg_lv = lv_sum / sq->member_count;
            if (sq->leader_char_idx < 0) {
                for (int k = 0; k < 6; ++k) {
                    if (sq->slot_char_idx[k] >= 0) { sq->leader_char_idx = sq->slot_char_idx[k]; break; }
                }
            }
            st->active_squad_count++;
        }
    }

    /* 4. Bonds scan (SAVE_BUF + 0x1B5830, stride 1316, max 164 chars) */
    st->bond_count = 0;
    st->ready_conv_count = 0;
    uint8_t bbuf[1316];
    for (int idx = 0; idx < 164; ++idx) {
        if (!rmem(h, save_buf + SAVE_BONDS + (uint64_t)idx * 1316u, bbuf, sizeof(bbuf))) break;
        uint32_t cid_a = 0;
        memcpy(&cid_a, bbuf, 4);
        if (cid_a == 0xFFFFFFFFu) break;

        int ia = -1;
        for (int ci = 0; ci < st->char_count; ++ci) {
            if (st->chars[ci].cid == cid_a) { ia = ci; break; }
        }
        if (ia < 0) continue;

        for (int k = 0; k < 164; ++k) {
            uint32_t cid_b = 0;
            uint16_t pts = 0, wmask = 0;
            memcpy(&cid_b, bbuf + 4 + k * 8, 4);
            if (cid_b == 0xFFFFFFFFu) break;
            if (cid_b <= cid_a) continue; /* deduplicate symmetric pairs (A,B) == (B,A) */
            memcpy(&pts, bbuf + 4 + k * 8 + 4, 2);
            memcpy(&wmask, bbuf + 4 + k * 8 + 6, 2);
            if (pts == 0 && wmask == 0) continue;

            int ib = -1;
            for (int ci = 0; ci < st->char_count; ++ci) {
                if (st->chars[ci].cid == cid_b) { ib = ci; break; }
            }
            if (ib < 0) continue;

            uint8_t lv = 0;
            if (pts >= 900) lv = 3;
            else if (pts >= 400) lv = 2;
            else if (pts >= 100) lv = 1;

            st->chars[ia].rapport_hearts += lv;
            st->chars[ib].rapport_hearts += lv;

            /* Count intra-squad rapport links */
            if (st->chars[ia].squad_idx < MAX_SQUADS &&
                st->chars[ia].squad_idx == st->chars[ib].squad_idx && lv > 0) {
                st->squads[st->chars[ia].squad_idx].rapport_links++;
            }

            if (st->bond_count >= MAX_BOND_PAIRS) continue;

            BondPair *bp = &st->bonds[st->bond_count++];
            memset(bp, 0, sizeof(*bp));
            bp->idx_a = (int16_t)ia;
            bp->idx_b = (int16_t)ib;
            bp->pts = pts;
            bp->watched = wmask;
            bp->lv = lv;

            /* Cross-reference game's own RapportConv table for exact conv count & map coords */
            uint16_t na = st->chars[ia].name_id;
            uint16_t nb = st->chars[ib].name_id;
            uint8_t conv_mask = 0;
            float cx[4] = {0}, cy[4] = {0};
            for (int c = 0; c < st->conv_count; ++c) {
                const RapportConvDef *cd = &st->convs[c];
                if ((cd->name_a == na && cd->name_b == nb) || (cd->name_a == nb && cd->name_b == na)) {
                    if (cd->conv_lv >= 1 && cd->conv_lv <= 3) {
                        conv_mask |= (uint8_t)(1u << (cd->conv_lv - 1));
                        if (cd->conv_lv > bp->max_convs) bp->max_convs = cd->conv_lv;
                        cx[cd->conv_lv] = cd->pos_x;
                        cy[cd->conv_lv] = cd->pos_y;
                    }
                }
            }
            /* Check if any unlocked conversation (<= lv) exists & has not been watched yet */
            for (uint8_t clv = 1; clv <= lv && clv <= 3; ++clv) {
                uint8_t bit = (uint8_t)(1u << (clv - 1));
                if ((conv_mask & bit) && !(wmask & bit)) {
                    bp->ready_conv = clv;
                    bp->conv_x = cx[clv];
                    bp->conv_y = cy[clv];
                    bp->has_conv_pos = (cx[clv] != 0.0f || cy[clv] != 0.0f) ? 1 : 0;
                    st->ready_conv_count++;
                    break;
                }
            }
            if (pts < 100) bp->pts_to_next = (uint16_t)(100 - pts);
            else if (pts < 400) bp->pts_to_next = (uint16_t)(400 - pts);
            else if (pts < 900) bp->pts_to_next = (uint16_t)(900 - pts);
            else bp->pts_to_next = 0;
        }
    }

    /* 5. Quests scan (SAVE_BUF + 0x422980) */
    uint32_t qst[MAX_QUESTS];
    memset(qst, 0, sizeof(qst));
    st->active_quest_count = 0;
    st->completed_quest_count = 0;
    if (rmem(h, save_buf + SAVE_QUEST_STATUS, qst, sizeof(qst))) {
        for (int i = 1; i < MAX_QUESTS; ++i) {
            st->quest_status[i] = (uint8_t)(qst[i] <= 4 ? qst[i] : 0);
            if (st->quest_status[i] == 2) st->active_quest_count++;
            else if (st->quest_status[i] == 3) {
                st->completed_quest_count++;
                if (st->quests[i].region < 6) st->region_visited[st->quests[i].region] = 1;
            }
        }
    }
    st->pinned_quest_id = ri32(h, save_buf + SAVE_PINNED_QUEST);
}

static void publish_squad_page(UoState *st, const EdenDsmodHostApi *h) {
    if (st->sel_squad < 0 || st->sel_squad >= MAX_SQUADS) st->sel_squad = 0;
    const LiveSquad *sq = &st->squads[st->sel_squad];

    pub_i(h, "sq.sel", st->sel_squad);
    pub_i(h, "sq.view", st->squad_view);
    for (int s = 0; s < MAX_SQUADS; ++s) {
        char k[32];
        snprintf(k, sizeof(k), "sq.tab%d", s);
        if (st->squads[s].member_count > 0)
            pub_sf(h, k, "U%d:%d", s + 1, st->squads[s].member_count);
        else
            pub_sf(h, k, "U%d", s + 1);

        snprintf(k, sizeof(k), "sq.active%d", s);
        pub_i(h, k, st->squads[s].member_count > 0 ? 1 : 0);
        snprintf(k, sizeof(k), "sq.sel%d", s);
        pub_i(h, k, s == st->sel_squad ? 1 : 0);
    }

    if (sq->member_count == 0) {
        pub_sf(h, "sq.title", "UNIT %d - EMPTY - SLOTS: %d", st->sel_squad + 1, sq->max_slots);
        pub_s(h, "sq.meta", "ASSIGN ALLIES IN UNIT FORMATIONS TO ANALYZE SYNERGY.");
    } else {
        const char *lname = (sq->leader_char_idx >= 0) ? st->chars[sq->leader_char_idx].name : "NONE";
        const char *lcls = (sq->leader_char_idx >= 0) ? uo_class_name(st->chars[sq->leader_char_idx].cls) : "";
        pub_sf(h, "sq.title", "UNIT %d  -  %d/%d ALLIES  -  AVG LV %d",
               st->sel_squad + 1, sq->member_count, sq->max_slots ? sq->max_slots : 5, sq->avg_lv);
        pub_sf(h, "sq.meta", "LEADER: %s / %s  -  SQUAD RAPPORT LINKS: %d",
               lname, lcls, sq->rapport_links);
    }

    int has_front_tank = 0, has_healer = 0, has_anti_armor = 0, has_anti_flier = 0, front_cnt = 0;
    int leader_cav = 0, leader_fly = 0, leader_assist = 0;

    for (int k = 0; k < 6; ++k) {
        char kn[32], kc[32], ks[32], kr[32], kf[32];
        snprintf(kn, sizeof(kn), "sq.slot%d.name", k);
        snprintf(kc, sizeof(kc), "sq.slot%d.cls", k);
        snprintf(ks, sizeof(ks), "sq.slot%d.stat", k);
        snprintf(kr, sizeof(kr), "sq.slot%d.role", k);
        snprintf(kf, sizeof(kf), "sq.slot%d.filled", k);

        int ci = sq->slot_char_idx[k];
        if (ci < 0 || ci >= st->char_count) {
            pub_s(h, kn, (k < 3) ? "EMPTY FRONT" : "EMPTY BACK");
            pub_s(h, kc, "");
            pub_s(h, ks, "");
            pub_s(h, kr, "");
            pub_i(h, kf, 0);
            continue;
        }
        const LiveChar *c = &st->chars[ci];
        int is_leader = (ci == sq->leader_char_idx);
        pub_i(h, kf, 1);
        pub_sf(h, kn, "%s%s", is_leader ? "LDR: " : "", c->name);
        pub_sf(h, kc, "%s%s", uo_class_name(c->cls), c->promoted ? " +" : "");
        pub_sf(h, ks, "LV %u - %uAP/%uPP - STAM %u",
               (unsigned)c->lv, (unsigned)c->ap, (unsigned)c->pp, (unsigned)c->stam);
        pub_s(h, kr, uo_class_role(c->cls, c->f50, c->f51));

        if (k < 3) {
            front_cnt++;
            if ((c->f50 & 0x20u) || (c->f50 & 0x40u) || (c->f50 & 0x10u) ||
                c->cls == 1 || c->cls == 2 || c->cls == 15 || c->cls == 16 || c->cls == 61)
                has_front_tank = 1;
        }
        if ((c->f51 & 0x10u) || c->cls == 5 || c->cls == 6 || c->cls == 27 || c->cls == 28 || c->cls == 61)
            has_healer = 1;
        if ((c->f51 & 0x20u) || c->cls == 17 || c->cls == 18 || c->cls == 7 || c->cls == 8 || c->cls == 29 || c->cls == 30)
            has_anti_armor = 1;
        if ((c->f50 & 0x80u) || c->cls == 9 || c->cls == 10 || (c->f51 & 0x20u))
            has_anti_flier = 1;

        if (is_leader) {
            if (c->f50 & 0x08u) leader_cav = 1;
            if (c->f50 & 0x10u) leader_fly = 1;
            if ((c->f50 & 0x80u) || (c->f51 & 0x10u) || (c->f51 & 0x20u)) leader_assist = 1;
        }
    }

    if (!st->show_tips) {
        pub_s(h, "sq.adv0", "GUIDE TIPS HIDDEN - ENABLE IN SETTINGS.");
        pub_s(h, "sq.adv1", "");
        pub_s(h, "sq.adv2", "");
        pub_s(h, "sq.adv3", "");
    } else if (sq->member_count == 0) {
        pub_s(h, "sq.adv0", "TIP: PUT ARMORED/SCOUT/LORD FRONT, CASTERS/HEALERS BACK.");
        pub_s(h, "sq.adv1", "TIP: CAVALRY OR FLYING LEADERS GIVE HIGH MAP MOBILITY.");
        pub_s(h, "sq.adv2", "TIP: PAIR ALLIES IN THE SAME SQUAD TO BUILD RAPPORT.");
        pub_s(h, "sq.adv3", "");
    } else {
        if (front_cnt == 0)
            pub_s(h, "sq.adv0", "WARN: NO FRONTLINE - MOVE A TANK OR DODGE UNIT TO TOP ROW.");
        else if (!has_front_tank)
            pub_s(h, "sq.adv0", "WARN: FRAGILE FRONT - TRY HOPLITE/FIGHTER/THIEF/LORD.");
        else
            pub_s(h, "sq.adv0", "OK: SOLID FRONTLINE PROTECTION AND EVASION.");

        if (!has_healer)
            pub_s(h, "sq.adv1", "WARN: NO HEALER - ADD CLERIC/SOLDIER/PRIESTESS OR FIRST AID.");
        else
            pub_s(h, "sq.adv1", "OK: SQUAD HAS HEALING AND SUSTAIN SUPPORT.");

        if (!has_anti_armor && !has_anti_flier)
            pub_s(h, "sq.adv2", "WARN: WEAK VS ARMOR/FLIERS - ADD MAGIC/BREAKER OR ARCHER.");
        else if (!has_anti_armor)
            pub_s(h, "sq.adv2", "WARN: WEAK VS ARMORED - PAIR WIZARD/WITCH/WARRIOR/VIKING.");
        else if (!has_anti_flier)
            pub_s(h, "sq.adv2", "WARN: WEAK VS FLIERS/SCOUTS - ADD HUNTER OR TRUESTRIKE.");
        else
            pub_s(h, "sq.adv2", "OK: BALANCED COVERAGE VS ARMORED AND FLYING FOES.");

        if (leader_fly)
            pub_s(h, "sq.adv3", "LEADER: FLYING - IGNORES TERRAIN. WATCH OUT FOR ARCHERS.");
        else if (leader_cav)
            pub_s(h, "sq.adv3", "LEADER: CAVALRY - 2X ROAD SPEED, STRONG VS INFANTRY.");
        else if (leader_assist)
            pub_s(h, "sq.adv3", "LEADER: ASSIST - SUPPORTS NEARBY BATTLES WITH RANGED/HEAL.");
        else
            pub_s(h, "sq.adv3", "TIP: SWAP LEADER TO CAVALRY/FLIER FOR SPEED OR ARCHER ASSIST.");
    }
}

static void publish_allies_page(UoState *st, const EdenDsmodHostApi *h) {
    pub_i(h, "ally.filter", st->ally_filter);
    pub_sf(h, "ally.summary", "RECRUITED: %d TOTAL  -  %d/%d UNIQUE  -  PROMOTABLE: %d",
           st->char_count, st->unique_recruited_count, UO_HERO_COUNT, st->promotable_count);

    if (st->ally_filter == 3) {
        int list[UO_HERO_COUNT], n = 0;
        for (int i = 0; i < UO_HERO_COUNT; ++i) {
            if (!st->hero_recruited[i]) list[n++] = i;
        }
        int pages = (n + ALLY_ROWS - 1) / ALLY_ROWS;
        if (pages < 1) pages = 1;
        if (st->ally_page >= pages) st->ally_page = pages - 1;
        if (st->ally_page < 0) st->ally_page = 0;
        pub_sf(h, "ally.page_txt", "PAGE %d/%d - %d LEFT", st->ally_page + 1, pages, n);

        if (st->hide_spoilers) {
            for (int r = 0; r < ALLY_ROWS; ++r) {
                char kl[32], kr[32];
                snprintf(kl, sizeof(kl), "ally.r%d.l", r);
                snprintf(kr, sizeof(kr), "ally.r%d.r", r);
                int idx = st->ally_page * ALLY_ROWS + r;
                if (idx < n) {
                    const UoHeroInfo *hi = &UO_HEROES[list[idx]];
                    const char *reg = st->region_visited[hi->region] ? UO_REGION_NAMES[hi->region] : "LOCKED REGION";
                    pub_sf(h, kl, "HIDDEN ALLY - %s%s", reg, hi->missable ? " - MISSABLE" : "");
                    pub_s(h, kr, "SPOILER HIDDEN");
                } else {
                    pub_s(h, kl, "");
                    pub_s(h, kr, "");
                }
            }
            pub_s(h, "ally.detail_title", "SPOILER SHIELD ACTIVE");
            pub_s(h, "ally.detail_body",
                  "TAP SPOILERS IN HEADER OR SETTINGS TO SHOW NAMES AND RECRUIT STEPS. TIP: SPARE DEFEATED FOES AND TALK TO NAMED UNITS WITH ALAIN.");
            return;
        }

        if (st->ally_sel_row < 0 || st->ally_sel_row >= ALLY_ROWS) st->ally_sel_row = 0;
        for (int r = 0; r < ALLY_ROWS; ++r) {
            char kl[32], kr[32];
            snprintf(kl, sizeof(kl), "ally.r%d.l", r);
            snprintf(kr, sizeof(kr), "ally.r%d.r", r);
            int idx = st->ally_page * ALLY_ROWS + r;
            if (idx < n) {
                const UoHeroInfo *hi = &UO_HEROES[list[idx]];
                pub_sf(h, kl, "%s%s - %s", (r == st->ally_sel_row) ? "+ " : "  ",
                       hi->name, UO_REGION_NAMES[hi->region]);
                pub_s(h, kr, hi->missable ? "MISSABLE" : "RECRUITABLE");
            } else {
                pub_s(h, kl, "");
                pub_s(h, kr, "");
            }
        }
        int sel_idx = st->ally_page * ALLY_ROWS + st->ally_sel_row;
        if (sel_idx < n) {
            const UoHeroInfo *hi = &UO_HEROES[list[sel_idx]];
            pub_sf(h, "ally.detail_title", "%s - %s%s",
                   hi->name, UO_REGION_NAMES[hi->region], hi->missable ? " - MISSABLE" : "");
            pub_s(h, "ally.detail_body", hi->recruit_hint);
        } else {
            pub_s(h, "ally.detail_title", "ALL 62 UNIQUE ALLIES RECRUITED");
            pub_s(h, "ally.detail_body", "LIBERATION ARMY ROSTER COMPLETE.");
        }
        return;
    }

    int list[MAX_CHARS], n = 0;
    for (int i = 0; i < st->char_count; ++i) {
        const LiveChar *c = &st->chars[i];
        if (st->ally_filter == 1 && c->squad_idx < MAX_SQUADS) continue;
        if (st->ally_filter == 2 && !c->can_promote) continue;
        list[n++] = i;
    }
    int pages = (n + ALLY_ROWS - 1) / ALLY_ROWS;
    if (pages < 1) pages = 1;
    if (st->ally_page >= pages) st->ally_page = pages - 1;
    if (st->ally_page < 0) st->ally_page = 0;
    pub_sf(h, "ally.page_txt", "PAGE %d/%d - %d ALLIES", st->ally_page + 1, pages, n);

    if (st->ally_sel_row < 0 || st->ally_sel_row >= ALLY_ROWS) st->ally_sel_row = 0;
    for (int r = 0; r < ALLY_ROWS; ++r) {
        char kl[32], kr[32];
        snprintf(kl, sizeof(kl), "ally.r%d.l", r);
        snprintf(kr, sizeof(kr), "ally.r%d.r", r);
        int idx = st->ally_page * ALLY_ROWS + r;
        if (idx < n) {
            const LiveChar *c = &st->chars[list[idx]];
            char sqt[20];
            if (c->squad_idx < MAX_SQUADS)
                snprintf(sqt, sizeof(sqt), "U%d %s", c->squad_idx + 1, (c->grid_pos < 3) ? "FRONT" : "BACK");
            else
                snprintf(sqt, sizeof(sqt), "BENCH");
            pub_sf(h, kl, "%s%s - %s - LV %u",
                   (r == st->ally_sel_row) ? "+ " : "  ", c->name, uo_class_name(c->cls), (unsigned)c->lv);
            pub_sf(h, kr, "%s - %s", sqt, c->promoted ? "PROMO" : (c->can_promote ? "CAN PROMO" : "UNIQUE"));
        } else {
            pub_s(h, kl, "");
            pub_s(h, kr, "");
        }
    }

    int sel_idx = st->ally_page * ALLY_ROWS + st->ally_sel_row;
    if (sel_idx < n) {
        const LiveChar *c = &st->chars[list[sel_idx]];
        int best_b = -1, best_ready = -1;
        for (int b = 0; b < st->bond_count; ++b) {
            if (st->bonds[b].idx_a == list[sel_idx] || st->bonds[b].idx_b == list[sel_idx]) {
                if (st->bonds[b].ready_conv && best_ready < 0) best_ready = b;
                if (best_b < 0 || st->bonds[b].pts > st->bonds[best_b].pts) best_b = b;
            }
        }
        pub_sf(h, "ally.detail_title", "%s - %s / %s - LV %u - %uAP/%uPP",
               c->name, uo_class_name(c->cls), uo_class_role(c->cls, c->f50, c->f51),
               (unsigned)c->lv, (unsigned)c->ap, (unsigned)c->pp);
        if (best_ready >= 0) {
            int partner = (st->bonds[best_ready].idx_a == list[sel_idx]) ? st->bonds[best_ready].idx_b : st->bonds[best_ready].idx_a;
            pub_sf(h, "ally.detail_body",
                   "NEXT RAPPORT: WATCH CONV %u WITH %s. DEW +%u, GEAR %u/4. %s",
                   (unsigned)st->bonds[best_ready].ready_conv, st->chars[partner].name,
                   (unsigned)c->dew_sum, (unsigned)c->eq_count,
                   c->can_promote ? (st->renown_rank >= 3 ? "READY TO PROMOTE AT FORT." : "PROMOTE AT RENOWN B.") : "PROMOTED.");
        } else if (best_b >= 0) {
            int partner = (st->bonds[best_b].idx_a == list[sel_idx]) ? st->bonds[best_b].idx_b : st->bonds[best_b].idx_a;
            pub_sf(h, "ally.detail_body",
                   "TOP BOND: %s LV %u / %u PTS. DEW +%u, GEAR %u/4. %s",
                   st->chars[partner].name, (unsigned)st->bonds[best_b].lv, (unsigned)st->bonds[best_b].pts,
                   (unsigned)c->dew_sum, (unsigned)c->eq_count,
                   c->can_promote ? (st->renown_rank >= 3 ? "READY TO PROMOTE AT FORT." : "PROMOTE AT RENOWN B.") : "PROMOTED.");
        } else {
            pub_sf(h, "ally.detail_body",
                   "NO RAPPORT YET - PAIR IN A SQUAD OR DINE AT A TAVERN. GEAR %u/4, DEW +%u.",
                   (unsigned)c->eq_count, (unsigned)c->dew_sum);
        }
    } else {
        pub_s(h, "ally.detail_title", "NO ALLIES MATCH THIS FILTER");
        pub_s(h, "ally.detail_body", "");
    }
}

static void publish_rapport_page(UoState *st, const EdenDsmodHostApi *h) {
    pub_i(h, "rap.filter", st->rapport_filter);
    pub_sf(h, "rap.summary", "READY CONVS: %d  -  ACTIVE BONDS: %d  -  LV1:100 LV2:400 LV3:900",
           st->ready_conv_count, st->bond_count);

    int list[MAX_BOND_PAIRS], n = 0;
    for (int i = 0; i < st->bond_count; ++i) {
        const BondPair *b = &st->bonds[i];
        if (st->rapport_filter == 0 && b->ready_conv == 0) continue;
        if (st->rapport_filter == 1 && (b->pts_to_next == 0 || b->ready_conv != 0)) continue;
        list[n++] = i;
    }

    for (int i = 1; i < n; ++i) {
        int key = list[i];
        int j = i - 1;
        while (j >= 0) {
            const BondPair *a = &st->bonds[list[j]];
            const BondPair *b = &st->bonds[key];
            int swap = 0;
            if (st->rapport_filter == 1) swap = (b->pts_to_next < a->pts_to_next);
            else if (st->rapport_filter == 0) swap = (b->pts > a->pts);
            else swap = ((b->ready_conv > a->ready_conv) || (b->ready_conv == a->ready_conv && b->pts > a->pts));
            if (!swap) break;
            list[j + 1] = list[j];
            j--;
        }
        list[j + 1] = key;
    }

    int pages = (n + RAPPORT_ROWS - 1) / RAPPORT_ROWS;
    if (pages < 1) pages = 1;
    if (st->rapport_page >= pages) st->rapport_page = pages - 1;
    if (st->rapport_page < 0) st->rapport_page = 0;
    pub_sf(h, "rap.page_txt", "PAGE %d/%d - %d PAIRS", st->rapport_page + 1, pages, n);

    for (int r = 0; r < RAPPORT_ROWS; ++r) {
        char kl[32], kr[32];
        snprintf(kl, sizeof(kl), "rap.r%d.l", r);
        snprintf(kr, sizeof(kr), "rap.r%d.r", r);
        int idx = st->rapport_page * RAPPORT_ROWS + r;
        if (idx >= n) {
            pub_s(h, kl, (r == 0 && n == 0) ? "NONE YET - FIGHT TOGETHER OR SHARE TAVERN MEALS." : "");
            pub_s(h, kr, "");
            continue;
        }
        const BondPair *b = &st->bonds[list[idx]];
        const char *na = st->chars[b->idx_a].name;
        const char *nb = st->chars[b->idx_b].name;
        pub_sf(h, kl, "%s + %s - LV %u / %u PTS", na, nb, (unsigned)b->lv, (unsigned)b->pts);

        if (b->ready_conv > 0) {
            if (b->has_conv_pos && st->has_pos && (!st->hide_spoilers || st->show_rapport_locs)) {
                float dx = b->conv_x - st->pos_x;
                float dy = b->conv_y - st->pos_y;
                int dist = (int)(sqrtf(dx * dx + dy * dy) / 10.0f);
                pub_sf(h, kr, "WATCH CONV %u - %s %dM", (unsigned)b->ready_conv, compass_dir(dx, dy), dist);
            } else {
                pub_sf(h, kr, "WATCH CONV %u ON MAP", (unsigned)b->ready_conv);
            }
        } else if (b->pts_to_next > 0) {
            const char *how = (b->pts_to_next <= 60) ? "1 TAVERN MEAL"
                            : (b->pts_to_next <= 150) ? "TAVERN / GIFT"
                            : "SQUAD + TAVERN";
            pub_sf(h, kr, "+%u PTS - %s", (unsigned)b->pts_to_next, how);
        } else {
            pub_s(h, kr, "MAX RAPPORT LV 3");
        }
    }

    if (st->show_tips) {
        pub_s(h, "rap.tip",
              "FASTEST RAPPORT: SHARE TAVERN MEALS +60..+120 PTS FOR WHOLE SQUAD, FIGHT IN SAME SQUAD +10..+20, OR GIFT AT GUARDED TOWNS.");
    } else {
        pub_s(h, "rap.tip", "GUIDE TIPS HIDDEN - ENABLE IN SETTINGS.");
    }
}

static void publish_quests_page(UoState *st, const EdenDsmodHostApi *h) {
    pub_i(h, "q.filter", st->quest_filter);
    pub_sf(h, "q.summary", "ACTIVE: %d  -  DONE: %d  -  REGION: %s",
           st->active_quest_count, st->completed_quest_count, UO_REGION_NAMES[st->current_region]);

    if (st->pinned_quest_id > 0 && st->pinned_quest_id < MAX_QUESTS) {
        char hname[64];
        humanize_quest_code(st->quests[st->pinned_quest_id].code, hname, sizeof(hname));
        pub_sf(h, "q.pinned", "PINNED: %s - %s", hname,
               UO_REGION_NAMES[st->quests[st->pinned_quest_id].region]);
    } else {
        pub_s(h, "q.pinned", "PINNED: NONE");
    }

    if (st->quest_filter == 2) {
        pub_s(h, "q.page_txt", "REGIONAL PROGRESS");
        for (int reg = 0; reg < 5; ++reg) {
            char kl[32], kr[32];
            snprintf(kl, sizeof(kl), "q.r%d.l", reg);
            snprintf(kr, sizeof(kr), "q.r%d.r", reg);
            int act = 0, done = 0, tot = 0;
            for (int i = 1; i < MAX_QUESTS; ++i) {
                if (st->quests[i].id == 0 || st->quests[i].region != reg) continue;
                tot++;
                if (st->quest_status[i] == 2) act++;
                else if (st->quest_status[i] == 3) done++;
            }
            if (st->hide_spoilers && !st->region_visited[reg]) {
                pub_sf(h, kl, "REGION %d - UNVISITED", reg + 1);
                pub_s(h, kr, "SPOILER HIDDEN");
            } else {
                pub_sf(h, kl, "%s", UO_REGION_NAMES[reg]);
                pub_sf(h, kr, "DONE: %d/%d  -  ACTIVE: %d", done, tot, act);
            }
        }
        for (int r = 5; r < QUEST_ROWS; ++r) {
            char kl[32], kr[32];
            snprintf(kl, sizeof(kl), "q.r%d.l", r);
            snprintf(kr, sizeof(kr), "q.r%d.r", r);
            pub_s(h, kl, "");
            pub_s(h, kr, "");
        }
        return;
    }

    if (st->quest_filter == 3) {
        pub_s(h, "q.page_txt", st->hide_spoilers ? "SPOILER-FREE CHECKLIST" : "MISSABLES CHECKLIST");
        static const char *const SAFE_TIPS[8][2] = {
            {"1. POST-BATTLE CHOICES", "SPARE OR ACCEPT NAMED COMMANDERS"},
            {"2. STATION TOWN GUARDS", "REBUILD TOWNS - ASSIGN PASSIVE GUARDS"},
            {"3. QUARRY MINING", "FARM TREASURE MAPS, GOLD, HONORS"},
            {"4. DIVINE SHARDS", "TRADE GROUND SHARDS FOR RARE GEAR"},
            {"5. TIMED STAGE BONUSES", "SAVE GREEN ALLIES BEFORE BOSS DIES"},
            {"6. RENOWN RANK B", "1,750 RENOWN UNLOCKS PROMOTIONS"},
            {"7. TAVERN DINING", "FASTEST RAPPORT FOR 4-5 UNIT SQUADS"},
            {"8. SPOILER DETAILS", "TOGGLE SPOILERS ON FOR EXACT NAMES"},
        };
        static const char *const SPOILER_TIPS[8][2] = {
            {"1. GAMMEL + MANDRIN", "SPARE BOTH IN CORNIA FOR ELHEIM"},
            {"2. OCHLYS + SHARON", "RECRUIT SHARON - DELIVER SHARDS"},
            {"3. MELISANDRE + COLM", "ALAIN FIGHTS MELISANDRE - ACCEPT"},
            {"4. ARAMIS + GILBERT", "PRIMM TALKS TO ARAMIS - TALK GILBERT"},
            {"5. HILDA - DRAKENHOLD", "PRIMM TALKS TO HILDA IN WYVERN NEST"},
            {"6. NINA + BRYCE", "MORDON TO NINA, THEN NINA TO BRYCE"},
            {"7. RITE OF COVENANT", "RANK 3 RAPPORT WITH ALAIN + ALTAR"},
            {"8. FINAL SIEGE", "CLEAR ALL SHRINES BEFORE ENDGAME"},
        };
        for (int r = 0; r < QUEST_ROWS; ++r) {
            char kl[32], kr[32];
            snprintf(kl, sizeof(kl), "q.r%d.l", r);
            snprintf(kr, sizeof(kr), "q.r%d.r", r);
            pub_s(h, kl, st->hide_spoilers ? SAFE_TIPS[r][0] : SPOILER_TIPS[r][0]);
            pub_s(h, kr, st->hide_spoilers ? SAFE_TIPS[r][1] : SPOILER_TIPS[r][1]);
        }
        return;
    }

    int want = (st->quest_filter == 0) ? 2 : 3;
    int list[MAX_QUESTS], n = 0;
    for (int i = 1; i < MAX_QUESTS; ++i) {
        if (st->quest_status[i] == want) list[n++] = i;
    }
    int pages = (n + QUEST_ROWS - 1) / QUEST_ROWS;
    if (pages < 1) pages = 1;
    if (st->quest_page >= pages) st->quest_page = pages - 1;
    if (st->quest_page < 0) st->quest_page = 0;
    pub_sf(h, "q.page_txt", "PAGE %d/%d - %d QUESTS", st->quest_page + 1, pages, n);

    static const char *const QTYPE_TAG[5] = {"MAIN", "SIDE", "WORLD", "LIB", "MAP"};
    for (int r = 0; r < QUEST_ROWS; ++r) {
        char kl[32], kr[32];
        snprintf(kl, sizeof(kl), "q.r%d.l", r);
        snprintf(kr, sizeof(kr), "q.r%d.r", r);
        int idx = st->quest_page * QUEST_ROWS + r;
        if (idx >= n) {
            pub_s(h, kl, "");
            pub_s(h, kr, "");
            continue;
        }
        int qid = list[idx];
        const QuestDef *qd = &st->quests[qid];
        char hname[64];
        if (qd->code[0]) humanize_quest_code(qd->code, hname, sizeof(hname));
        else snprintf(hname, sizeof(hname), "QUEST %d", qid);

        if (st->hide_spoilers && qd->region < 5 && !st->region_visited[qd->region] && want == 2) {
            pub_sf(h, kl, "%s: %s", QTYPE_TAG[qd->qtype % 5], hname);
            pub_s(h, kr, "NEW REGION");
        } else {
            pub_sf(h, kl, "%s%s: %s", (qid == st->pinned_quest_id) ? "PIN - " : "",
                   QTYPE_TAG[qd->qtype % 5], hname);
            pub_s(h, kr, UO_REGION_NAMES[qd->region < 6 ? qd->region : 5]);
        }
    }
}

static void publish_guide_page(UoState *st, const EdenDsmodHostApi *h) {
    pub_i(h, "g.tab", st->guide_tab);
    static const char *const TITLES[4] = {
        "ECONOMY, HONORS AND RENOWN MILESTONES",
        "CLASS COUNTER MATRIX - 2X DAMAGE",
        "TACTICS AND PRIORITY PROGRAMMING",
        "VALOR SKILLS, STAMINA AND TOWN GUARDS"
    };
    pub_s(h, "g.title", TITLES[st->guide_tab & 3]);

    if (st->guide_tab == 0) {
        char gbuf[24];
        format_num(st->gold, gbuf, sizeof(gbuf));
        pub_sf(h, "g.r0", "GOLD: %s G  -  HONORS: %u  -  SHARDS: %u  -  COLISEUM: %u",
               gbuf, (unsigned)st->honors, (unsigned)st->divine_shards, (unsigned)st->coliseum_coins);
        pub_sf(h, "g.r1", "INVENTORY: %d CONSUMABLE STACKS  -  %d WEAPONS AND GEAR",
               st->item_types, st->equip_count);
        pub_sf(h, "g.r2", "RENOWN: %u - RANK %s - %s",
               (unsigned)st->fame, UO_RANK_LETTER[st->renown_rank], UO_RANK_UNLOCK[st->renown_rank]);
        pub_s(h, "g.r3", "SQUAD SLOTS: 3RD 30 HONORS, 4TH 50, 5TH 200 AT RANK A.");
        pub_s(h, "g.r4", "PROMOTION AT RANK B: 25-50 HONORS FOR +1 BASE AP AND +1 BASE PP.");
        pub_s(h, "g.r5", "TIP: SAVE 200 HONORS BEFORE RANK A FOR 5-UNIT SQUAD EXPANSION.");
    } else if (st->guide_tab == 1) {
        pub_s(h, "g.r0", "CAVALRY: 2X VS INFANTRY - WEAK TO FLIERS 2X AND SOLDIERS.");
        pub_s(h, "g.r1", "FLIERS: 2X VS CAVALRY + 50% GROUND EVADE - WEAK TO ARCHERS 2X.");
        pub_s(h, "g.r2", "ARCHERS: 2X VS FLIERS + TRUESTRIKE VS SCOUTS - WEAK TO ARMOR.");
        pub_s(h, "g.r3", "MAGIC/BREAKER: SHREDS ARMORED TANKS - WEAK TO RADIANT/SCOUTS.");
        pub_s(h, "g.r4", "ARMORED: WALLS PHYSICAL AND ARCHERS - WEAK TO MAGIC/BREAKERS.");
        pub_s(h, "g.r5", "SCOUTS: DODGE SLOW HITTERS + STEAL PP - WEAK TO TRUESTRIKE.");
    } else if (st->guide_tab == 2) {
        pub_s(h, "g.r0", "1. TOP TO BOTTOM: UNITS RUN THE FIRST MATCHING TACTIC THEY AFFORD.");
        pub_s(h, "g.r1", "2. FOCUS FIRE: SET ATTACKERS TO LOWEST HP TO REMOVE ENEMY AP.");
        pub_s(h, "g.r2", "3. TARGET RULES: SET FLYING FOR ARCHERS, ARMORED FOR MAGES.");
        pub_s(h, "g.r3", "4. PP PRIORITY: PUT COVER, EVADE, HEAL ABOVE LUXURY BUFFS.");
        pub_s(h, "g.r4", "5. INITIATIVE: WITCH/SHAMAN/THIEF BUFF OR DEBUFF BEFORE HITTERS.");
        pub_s(h, "g.r5", "6. PREVIEW: SWAP FRONT/BACK SLOTS TO FLIP CLOSE LOSSES TO WINS.");
    } else {
        pub_s(h, "g.r0", "VALOR 0-10: GAINED FROM KILLS AND BASES. SPEND ON SKILLS/DEPLOYS.");
        pub_s(h, "g.r1", "TOP SKILLS: ROYAL ORDER 2X EXP+GOLD, HASTENED CALL, RESCUE.");
        pub_s(h, "g.r2", "STAMINA: 0 STAMINA CANNOT INITIATE. GARRISON FORTS FOR +2/TICK.");
        pub_s(h, "g.r3", "RESTING: RECOVERS STAMINA ON FIELD BUT CANNOT GUARD IF ATTACKED.");
        pub_s(h, "g.r4", "TOWN GUARDS: STATION ANY SPARE ALLY AFTER REBUILD FOR FREE MATS.");
        pub_s(h, "g.r5", "ASSISTS: KEEP ARCHER/MAGE/CLERIC LEADER NEARBY FOR FREE SUPPORT.");
    }
}

/* ---------- ABI callbacks ---------- */
static EdenDsmodBool uo_supports_build(const char *build_hex) {
    if (!build_hex) return 0;
    return (strncmp(build_hex, UO_BUILD_SHORT, 16) == 0) ? 1 : 0;
}

static void *uo_create(const EdenDsmodHostApi *host, const char *config_json) {
    (void)host;
    (void)config_json;
    UoState *st = (UoState *)calloc(1, sizeof(UoState));
    if (!st) return 0;
    st->hide_spoilers = 1;
    st->show_tips = 1;
    st->show_rapport_locs = 0;
    st->pinned_quest_id = -1;
    return st;
}

static void uo_destroy(void *inst) {
    free(inst);
}

static void uo_sample(void *inst, const EdenDsmodHostApi *h) {
    UoState *st = (UoState *)inst;
    if (!st || !h) return;

    /* Read persisted user settings / spoiler shield flags */
    st->hide_spoilers = (int)h->get_i64(h->userdata, "@flag:hide_spoilers", 1);
    st->show_tips = (int)h->get_i64(h->userdata, "@flag:show_tips", 1);
    st->show_rapport_locs = (int)h->get_i64(h->userdata, "@flag:show_rapport_locs", 0);

    int64_t reloc = h->get_i64(h->userdata, "__relocation_delta", 0);

    /* Fast-path pointers */
    uint64_t save_mgr = ru64(h, data_addr(h, OFF_SAVE_MGR_PTR, reloc));
    uint64_t save_buf = save_mgr ? ru64(h, save_mgr + 0xF8u) : 0;

    if (!save_buf) {
        st->in_game = 0;
        pub_i(h, "in_game", 0);
        pub_s(h, "hdr.status", "WAITING FOR SAVE TO LOAD...");
        return;
    }

    if (!st->tables_loaded) load_static_tables(st, h, reloc);

    /* Require a loaded save (title screen initializes UCSD magic with 0 characters) */
    uint32_t magic = ru32(h, save_buf + 4);
    uint32_t gold = ru32(h, save_buf + SAVE_GOLD);
    uint32_t fame = ru32(h, save_buf + SAVE_FAME);
    uint32_t char_cnt = ru32(h, save_buf + SAVE_CHARA_COUNT);
    if (char_cnt == 0 || char_cnt > 500u || (magic != 0x44534355u && gold == 0 && fame == 0)) {
        st->in_game = 0;
        pub_i(h, "in_game", 0);
        pub_s(h, "hdr.status", "TITLE SCREEN - LOAD A SAVE");
        return;
    }

    st->in_game = 1;
    st->gold = gold;
    st->fame = fame;
    st->renown_rank = uo_renown_rank(fame);

    /* Overworld Field Manager */
    uint64_t fmgr = ru64(h, data_addr(h, OFF_FIELD_MGR_PTR, reloc));
    if (fmgr) {
        st->clock_frames = ru64(h, fmgr + FIELD_CLOCK_FRAMES);
        st->clock_hour = (int)((st->clock_frames / 216000ULL) % 24ULL);
        st->clock_min = (int)((st->clock_frames / 3600ULL) % 60ULL);
        st->is_night = (st->clock_hour >= 18 || st->clock_hour < 6) ? 1 : 0;
        st->in_stage = (ru64(h, fmgr + FIELD_IN_STAGE_PTR) != 0) ? 1 : 0;

        uint64_t sym_mgr = ru64(h, fmgr + FIELD_SYM_MGR_PTR);
        uint64_t player_sym = sym_mgr ? ru64(h, sym_mgr + 0x3F8u) : 0;
        if (player_sym) {
            int okx = 0, oky = 0;
            float px = rf32(h, player_sym + 0xB0u, &okx);
            float py = rf32(h, player_sym + 0xB8u, &oky);
            if (okx && oky && isfinite(px) && isfinite(py)) {
                st->has_pos = 1;
                st->pos_x = px;
                st->pos_y = py;
                st->current_region = infer_region_from_pos(px, py);
            }
        }
    }

    /* Stage Battle Manager */
    uint64_t smgr = ru64(h, data_addr(h, OFF_STAGE_MGR_PTR, reloc));
    if (smgr) {
        st->in_stage = 1;
        st->valor_gauge = ru32(h, smgr + STAGE_VALOR_GAUGE);
        st->valor_pts = ru32(h, smgr + STAGE_VALOR_PTS);
        if (st->valor_pts > 10) st->valor_pts = 10;
        if (st->valor_gauge > 100) st->valor_gauge = 100;
        st->stage_timer_frames = ru64(h, smgr + STAGE_TIMER_FRAMES);

        uint64_t umgr = ru64(h, smgr + STAGE_UNIT_MGR_PTR);
        if (umgr) {
            uint64_t p0 = ru64(h, umgr + 0x2E0u), p1 = ru64(h, umgr + 0x2E8u);
            uint64_t e0 = ru64(h, umgr + 0x328u), e1 = ru64(h, umgr + 0x330u);
            st->stage_player_units = (p1 >= p0 && (p1 - p0) < 0x10000ULL) ? (int)((p1 - p0) >> 5) : 0;
            st->stage_enemy_units = (e1 >= e0 && (e1 - e0) < 0x10000ULL) ? (int)((e1 - e0) >> 5) : 0;
        }
    } else {
        st->valor_pts = 0;
        st->valor_gauge = 0;
        st->stage_player_units = 0;
        st->stage_enemy_units = 0;
    }

    /* Heavy table scan throttled to 4 Hz (every 15 ticks) */
    uint64_t tick = h->get_tick ? h->get_tick(h->userdata) : (st->last_heavy_tick + 15);
    if (st->last_heavy_tick == 0 || tick >= st->last_heavy_tick + 15 || tick < st->last_heavy_tick) {
        sample_heavy(st, h, save_buf);
        st->last_heavy_tick = tick;
    }

    /* ---------- Publish Header & Overview ---------- */
    pub_i(h, "in_game", 1);
    pub_i(h, "in_stage", st->in_stage);
    pub_i(h, "gold", (int64_t)st->gold);
    pub_i(h, "honors", (int64_t)st->honors);
    pub_i(h, "fame", (int64_t)st->fame);
    pub_i(h, "shards", (int64_t)st->divine_shards);
    pub_i(h, "coliseum", (int64_t)st->coliseum_coins);
    pub_i(h, "valor", (int64_t)st->valor_pts);
    pub_i(h, "valor_gauge", (int64_t)st->valor_gauge);
    pub_i(h, "ready_convs", (int64_t)st->ready_conv_count);
    pub_i(h, "promotable", (int64_t)st->promotable_count);
    pub_i(h, "active_quests", (int64_t)st->active_quest_count);
    pub_i(h, "recruited_unique", (int64_t)st->unique_recruited_count);

    char gstr[24];
    format_num(st->gold, gstr, sizeof(gstr));
    pub_sf(h, "hdr.gold", "%s G", gstr);
    pub_sf(h, "hdr.honors", "%u", (unsigned)st->honors);
    pub_sf(h, "hdr.renown", "%s - %u", UO_RANK_LETTER[st->renown_rank], (unsigned)st->fame);
    pub_sf(h, "hdr.shards", "%u", (unsigned)st->divine_shards);
    pub_s(h, "hdr.spoiler_pill", st->hide_spoilers ? "SPOILERS: OFF" : "SPOILERS: ON");

    if (st->in_stage) {
        int smin = (int)((st->stage_timer_frames / 3600ULL) % 60ULL);
        int shr = (int)(st->stage_timer_frames / 216000ULL);
        pub_sf(h, "hdr.status", "STAGE BATTLE - VALOR %u/10 %u%% - TIME %02d:%02d",
               (unsigned)st->valor_pts, (unsigned)st->valor_gauge, shr, smin);
        pub_sf(h, "ov.mode_title", "LIVE STAGE BATTLE - VALOR %u/10", (unsigned)st->valor_pts);
        pub_sf(h, "ov.mode_sub", "GAUGE: %u%% - TIMER: %02d:%02d - UNITS: %d ALLY VS %d ENEMY",
               (unsigned)st->valor_gauge, shr, smin, st->stage_player_units, st->stage_enemy_units);
    } else {
        if (st->has_pos) {
            pub_sf(h, "hdr.status", "%s  %02d:%02d %s  -  POS %.0f, %.0f",
                   UO_REGION_NAMES[st->current_region], st->clock_hour, st->clock_min,
                   st->is_night ? "NIGHT" : "DAY", (double)st->pos_x, (double)st->pos_y);
            pub_sf(h, "ov.mode_title", "OVERWORLD: %s - %02d:%02d %s",
                   UO_REGION_NAMES[st->current_region], st->clock_hour, st->clock_min,
                   st->is_night ? "NIGHT" : "DAY");
            pub_sf(h, "ov.mode_sub", "POS: %.0f, %.0f  -  SQUADS: %d  -  ALLIES: %d / %d UNIQUE",
                   (double)st->pos_x, (double)st->pos_y, st->active_squad_count,
                   st->unique_recruited_count, UO_HERO_COUNT);
        } else {
            pub_sf(h, "hdr.status", "%s  %02d:%02d %s",
                   UO_REGION_NAMES[st->current_region], st->clock_hour, st->clock_min,
                   st->is_night ? "NIGHT" : "DAY");
            pub_sf(h, "ov.mode_title", "OVERWORLD: %s - %02d:%02d %s",
                   UO_REGION_NAMES[st->current_region], st->clock_hour, st->clock_min,
                   st->is_night ? "NIGHT" : "DAY");
            pub_sf(h, "ov.mode_sub", "ACTIVE SQUADS: %d  -  ALLIES: %d TOTAL / %d UNIQUE",
                   st->active_squad_count, st->char_count, st->unique_recruited_count);
        }
    }

    /* Renown progress bar 0..100 */
    uint32_t rprev = UO_RANK_PREV[st->renown_rank];
    uint32_t rnext = UO_RANK_NEXT[st->renown_rank];
    int rpct = 100;
    if (st->renown_rank < 5 && rnext > rprev) {
        rpct = (int)(((st->fame - rprev) * 100u) / (rnext - rprev));
        if (rpct < 0) rpct = 0;
        if (rpct > 100) rpct = 100;
    }
    pub_i(h, "ov.renown_pct", rpct);
    pub_sf(h, "ov.renown_txt", "RANK %s: %u/%u - %s",
           UO_RANK_LETTER[st->renown_rank], (unsigned)st->fame, (unsigned)rnext,
           UO_RANK_UNLOCK[st->renown_rank]);

    /* Overview Next Steps */
    if (st->ready_conv_count > 0)
        pub_sf(h, "ov.next0", "RAPPORT: %d CONVERSATIONS READY ON MAP - OPEN RAPPORT TAB.", st->ready_conv_count);
    else
        pub_s(h, "ov.next0", "RAPPORT: NONE WAITING - DINE AT TAVERNS OR BATTLE IN SQUADS.");

    if (st->renown_rank >= 3 && st->promotable_count > 0)
        pub_sf(h, "ov.next1", "PROMOTE: %d ALLIES READY AT FORT - YOU HAVE %u HONORS.",
               st->promotable_count, (unsigned)st->honors);
    else
        pub_sf(h, "ov.next1", "PROMOTE: %u RENOWN TO RANK B - UNLOCKS +1 AP / +1 PP.",
               (st->fame < 1750u) ? (unsigned)(1750u - st->fame) : 0u);

    pub_sf(h, "ov.next2", "QUESTS: %d ACTIVE - %d COMPLETED - PINNED: %d",
           st->active_quest_count, st->completed_quest_count, st->pinned_quest_id);
    pub_sf(h, "ov.next3", "ROSTER: %d/%d UNIQUE ALLIES - %d ITEMS, %d GEAR PIECES",
           st->unique_recruited_count, UO_HERO_COUNT, st->item_types, st->equip_count);

    /* Publish all sub-pages */
    publish_squad_page(st, h);
    publish_allies_page(st, h);
    publish_rapport_page(st, h);
    publish_quests_page(st, h);
    publish_guide_page(st, h);
}

static void uo_tick(void *inst, const EdenDsmodHostApi *host) {
    (void)inst;
    (void)host;
}

/* ---------- Action extension ---------- */
static void uo_ext_configure(void *inst, const EdenDsmodHostExtensions *ext) {
    (void)inst;
    (void)ext;
}

static EdenDsmodBool uo_load_image(void *inst, const EdenDsmodHostApi *host, const char *key,
                                   void *receiver, EdenDsmodImageSink sink) {
    (void)inst;
    (void)host;
    (void)key;
    (void)receiver;
    (void)sink;
    return 0;
}

static EdenDsmodBool uo_on_action(void *inst, const char *action, int64_t arg) {
    UoState *st = (UoState *)inst;
    if (!st || !action) return 0;

    if (strcmp(action, "squad_select") == 0) {
        if (arg >= 0 && arg < MAX_SQUADS) { st->sel_squad = (int)arg; return 1; }
    } else if (strcmp(action, "squad_view") == 0) {
        st->squad_view = (arg != 0) ? 1 : 0;
        return 1;
    } else if (strcmp(action, "ally_filter") == 0) {
        if (arg >= 0 && arg <= 3) { st->ally_filter = (int)arg; st->ally_page = 0; st->ally_sel_row = 0; return 1; }
    } else if (strcmp(action, "ally_page") == 0) {
        st->ally_page += (int)arg;
        if (st->ally_page < 0) st->ally_page = 0;
        st->ally_sel_row = 0;
        return 1;
    } else if (strcmp(action, "ally_select") == 0) {
        if (arg >= 0 && arg < ALLY_ROWS) { st->ally_sel_row = (int)arg; return 1; }
    } else if (strcmp(action, "rapport_filter") == 0) {
        if (arg >= 0 && arg <= 2) { st->rapport_filter = (int)arg; st->rapport_page = 0; return 1; }
    } else if (strcmp(action, "rapport_page") == 0) {
        st->rapport_page += (int)arg;
        if (st->rapport_page < 0) st->rapport_page = 0;
        return 1;
    } else if (strcmp(action, "quest_filter") == 0) {
        if (arg >= 0 && arg <= 3) { st->quest_filter = (int)arg; st->quest_page = 0; return 1; }
    } else if (strcmp(action, "quest_page") == 0) {
        st->quest_page += (int)arg;
        if (st->quest_page < 0) st->quest_page = 0;
        return 1;
    } else if (strcmp(action, "guide_tab") == 0) {
        if (arg >= 0 && arg <= 3) { st->guide_tab = (int)arg; return 1; }
    }
    return 0;
}

static const EdenDsmodModuleApi UO_MODULE_API = {
    .abi_version = EDEN_DSMOD_MODULE_ABI_VERSION,
    .struct_size = sizeof(EdenDsmodModuleApi),
    .abi_hash = EDEN_DSMOD_MODULE_ABI_HASH,
    .title_id = UO_TITLE_ID,
    .name = "Unicorn Overlord Companion",
    .capabilities = EDEN_DSMOD_CAP_EXTENSIONS | EDEN_DSMOD_CAP_NO_TICK_WHEN_HIDDEN,
    .supports_build = uo_supports_build,
    .create = uo_create,
    .destroy = uo_destroy,
    .sample = uo_sample,
    .tick = uo_tick,
};

static const EdenDsmodModuleExtensions UO_EXT_API = {
    .version = EDEN_DSMOD_EXT_VERSION,
    .struct_size = sizeof(EdenDsmodModuleExtensions),
    .abi_hash = EDEN_DSMOD_EXT_HASH,
    .configure = uo_ext_configure,
    .on_action = uo_on_action,
    .load_image = uo_load_image,
};

EXPORT const EdenDsmodModuleApi *eden_dsmod_get_module(uint32_t host_abi_version, uint64_t host_abi_hash) {
    if (host_abi_version != EDEN_DSMOD_MODULE_ABI_VERSION || host_abi_hash != EDEN_DSMOD_MODULE_ABI_HASH) {
        return 0;
    }
    return &UO_MODULE_API;
}

EXPORT const EdenDsmodModuleExtensions *eden_dsmod_get_extensions(uint32_t version, uint64_t abi_hash) {
    if (version != EDEN_DSMOD_EXT_VERSION || abi_hash != EDEN_DSMOD_EXT_HASH) {
        return 0;
    }
    return &UO_EXT_API;
}
