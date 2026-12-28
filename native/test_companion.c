// SPDX-FileCopyrightText: Copyright 2026 Unicorn Overlord Companion Contributors
// SPDX-License-Identifier: GPL-3.0-or-later
#include "companion.c"

#include <assert.h>

typedef struct FakeHost {
    uint8_t *main_img;
    size_t main_sz;
    uint8_t *save_buf;
    size_t save_sz;
    uint8_t save_mgr[0x120];
    uint8_t field_mgr[0xB000];
    uint8_t sym_mgr[0x440];
    uint8_t player_sym[0x100];
    uint8_t stage_mgr[0xC00];
    int has_stage;
    int hide_spoilers;
    int show_tips;
    int show_rapport_locs;
    uint64_t tick;
    int verbose;
} FakeHost;

enum {
    VA_MAIN      = 0x801F9000ULL,
    VA_SAVE_MGR  = 0x2137000000ULL,
    VA_SAVE_BUF  = 0x831300C8ULL,
    VA_FIELD_MGR = 0x2138000000ULL,
    VA_SYM_MGR   = 0x2138100000ULL,
    VA_PLR_SYM   = 0x2138200000ULL,
    VA_STAGE_MGR = 0x2139000000ULL,
};

static uint64_t fh_tick(void *ud) { return ((FakeHost *)ud)->tick; }
static uint64_t fh_heap0(void *ud) { (void)ud; return 0x2100000000ULL; }
static uint64_t fh_heap1(void *ud) { (void)ud; return 0x2200000000ULL; }

static EdenDsmodBool fh_read(void *ud, uint64_t addr, void *out, size_t sz) {
    FakeHost *fh = (FakeHost *)ud;
    /* Check pointers in .bss */
    if (addr == VA_MAIN + OFF_SAVE_MGR_PTR && sz == 8) {
        uint64_t p = VA_SAVE_MGR; memcpy(out, &p, 8); return 1;
    }
    if (addr == VA_MAIN + OFF_FIELD_MGR_PTR && sz == 8) {
        uint64_t p = VA_FIELD_MGR; memcpy(out, &p, 8); return 1;
    }
    if (addr == VA_MAIN + OFF_STAGE_MGR_PTR && sz == 8) {
        uint64_t p = fh->has_stage ? VA_STAGE_MGR : 0; memcpy(out, &p, 8); return 1;
    }
    if (addr >= VA_MAIN && addr + sz <= VA_MAIN + fh->main_sz) {
        memcpy(out, fh->main_img + (addr - VA_MAIN), sz); return 1;
    }
    if (addr >= VA_SAVE_BUF && addr + sz <= VA_SAVE_BUF + fh->save_sz) {
        memcpy(out, fh->save_buf + (addr - VA_SAVE_BUF), sz); return 1;
    }
    if (addr >= VA_SAVE_MGR && addr + sz <= VA_SAVE_MGR + sizeof(fh->save_mgr)) {
        memcpy(out, fh->save_mgr + (addr - VA_SAVE_MGR), sz); return 1;
    }
    if (addr >= VA_FIELD_MGR && addr + sz <= VA_FIELD_MGR + sizeof(fh->field_mgr)) {
        memcpy(out, fh->field_mgr + (addr - VA_FIELD_MGR), sz); return 1;
    }
    if (addr >= VA_SYM_MGR && addr + sz <= VA_SYM_MGR + sizeof(fh->sym_mgr)) {
        memcpy(out, fh->sym_mgr + (addr - VA_SYM_MGR), sz); return 1;
    }
    if (addr >= VA_PLR_SYM && addr + sz <= VA_PLR_SYM + sizeof(fh->player_sym)) {
        memcpy(out, fh->player_sym + (addr - VA_PLR_SYM), sz); return 1;
    }
    if (fh->has_stage && addr >= VA_STAGE_MGR && addr + sz <= VA_STAGE_MGR + sizeof(fh->stage_mgr)) {
        memcpy(out, fh->stage_mgr + (addr - VA_STAGE_MGR), sz); return 1;
    }
    return 0;
}

static EdenDsmodBool fh_mapped(void *ud, uint64_t addr, uint64_t sz) {
    uint8_t tmp[16];
    if (sz > sizeof(tmp)) sz = sizeof(tmp);
    return fh_read(ud, addr, tmp, (size_t)sz);
}

static void fh_pub_i(void *ud, const char *k, int64_t v) {
    FakeHost *fh = (FakeHost *)ud;
    if (fh->verbose) printf("  [i64] %-20s = %lld\n", k, (long long)v);
}
static void fh_pub_f(void *ud, const char *k, double v) {
    FakeHost *fh = (FakeHost *)ud;
    if (fh->verbose) printf("  [f64] %-20s = %g\n", k, v);
}
static void fh_pub_s(void *ud, const char *k, const char *v) {
    FakeHost *fh = (FakeHost *)ud;
    if (fh->verbose && v && v[0]) printf("  [str] %-20s = %s\n", k, v);
}
static int64_t fh_get_i(void *ud, const char *k, int64_t fb) {
    FakeHost *fh = (FakeHost *)ud;
    if (strcmp(k, "@flag:hide_spoilers") == 0) return fh->hide_spoilers;
    if (strcmp(k, "@flag:show_tips") == 0) return fh->show_tips;
    if (strcmp(k, "@flag:show_rapport_locs") == 0) return fh->show_rapport_locs;
    if (strcmp(k, "__relocation_delta") == 0) return 0;
    return fb;
}

static uint8_t *slurp(const char *path, size_t *out_sz) {
    FILE *f = fopen(path, "rb");
    if (!f) return 0;
    fseek(f, 0, SEEK_END);
    long n = ftell(f);
    fseek(f, 0, SEEK_SET);
    uint8_t *buf = (uint8_t *)malloc((size_t)n);
    assert(buf != 0);
    assert(fread(buf, 1, (size_t)n, f) == (size_t)n);
    fclose(f);
    *out_sz = (size_t)n;
    return buf;
}

int main(int argc, char **argv) {
    const EdenDsmodModuleApi *api = eden_dsmod_get_module(EDEN_DSMOD_MODULE_ABI_VERSION, EDEN_DSMOD_MODULE_ABI_HASH);
    const EdenDsmodModuleExtensions *ext = eden_dsmod_get_extensions(EDEN_DSMOD_EXT_VERSION, EDEN_DSMOD_EXT_HASH);
    assert(api != 0 && ext != 0);
    assert(api->supports_build(UO_BUILD_FULL) == 1);
    assert(api->supports_build(UO_BUILD_SHORT) == 1);
    assert(api->supports_build("496AED536D7CA19D") == 0);
    printf("[PASS] ABI & build-ID gate verified.\n");

    if (argc < 3) return 0;
    FakeHost fh;
    memset(&fh, 0, sizeof(fh));
    fh.main_img = slurp(argv[1], &fh.main_sz);
    fh.save_buf = slurp(argv[2], &fh.save_sz);
    assert(fh.main_img && fh.save_buf);

    uint64_t p_save = VA_SAVE_BUF;
    memcpy(fh.save_mgr + 0xF8, &p_save, 8);
    uint64_t clock_f = 11758680ULL;
    memcpy(fh.field_mgr + FIELD_CLOCK_FRAMES, &clock_f, 8);
    uint64_t p_sym = VA_SYM_MGR, p_plr = VA_PLR_SYM;
    memcpy(fh.field_mgr + FIELD_SYM_MGR_PTR, &p_sym, 8);
    memcpy(fh.sym_mgr + 0x3F8, &p_plr, 8);
    float px = -3452.85f, py = 7370.18f;
    memcpy(fh.player_sym + 0xB0, &px, 4);
    memcpy(fh.player_sym + 0xB8, &py, 4);

    EdenDsmodHostApi host;
    memset(&host, 0, sizeof(host));
    host.abi_version = EDEN_DSMOD_MODULE_ABI_VERSION;
    host.struct_size = sizeof(host);
    host.abi_hash = EDEN_DSMOD_MODULE_ABI_HASH;
    host.userdata = &fh;
    host.title_id = UO_TITLE_ID;
    host.main_base = VA_MAIN;
    host.main_size = fh.main_sz;
    host.get_tick = fh_tick;
    host.get_heap_begin = fh_heap0;
    host.get_heap_end = fh_heap1;
    host.is_mapped = fh_mapped;
    host.read_memory = fh_read;
    host.publish_i64 = fh_pub_i;
    host.publish_f64 = fh_pub_f;
    host.publish_text = fh_pub_s;
    host.get_i64 = fh_get_i;

    void *inst = api->create(&host, "{}");
    assert(inst != 0);

    fh.hide_spoilers = 1;
    fh.show_tips = 1;
    fh.tick = 100;
    fh.verbose = 1;
    printf("\n=== SAMPLE (Spoilers HIDDEN, Overworld) ===\n");
    api->sample(inst, &host);

    printf("\n=== TEST ACTIONS: Unrecruited Allies (Spoilers HIDDEN -> SHOWN) ===\n");
    assert(ext->on_action(inst, "ally_filter", 3) == 1);
    assert(ext->on_action(inst, "rapport_filter", 0) == 1);
    assert(ext->on_action(inst, "quest_filter", 2) == 1);
    fh.hide_spoilers = 0;
    fh.tick = 120;
    api->sample(inst, &host);

    api->destroy(inst);
    free(fh.main_img);
    free(fh.save_buf);
    printf("\n[PASS] All module tests succeeded!\n");
    return 0;
}
