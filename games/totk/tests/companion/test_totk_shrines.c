/* The Tears of the Kingdom page's shrine reader (duo/vendor/companions/native/modules/totk_reader: totk_shrines.c, its
   BYML reader totk_byml.c, the shrine states of totk_gamedata.c) against a made-up location table and a fake
   GameDataMgr: no game files. tests/test_companion_shrines.py writes the table (a little-endian BYML v7 shaped like
   Banc/MainField/LocationArea/MainField.locationarea) and runs this.

       test_totk_shrines <locationarea.byml> */
#include "companion.h"
#include "totk_gamedata.h"
#include "totk_shrines.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static int failures;
static void check(int ok, const char *what) { if (!ok) { fprintf(stderr, "FAIL: %s\n", what); failures++; } }
static int rd(uint64_t a, void *out, size_t n) { if (a < 0x1000) return 0; memcpy(out, (const void *)(uintptr_t)a, n); return 1; }

/* ---------- a fake GameDataMgr (totk_gamedata.c's layout): the Enum table only ---------- */
enum { GDM_SLOT = 0x3ad66b0, ENUM_BASE = 0x248, ENUM_STRIDE = 0x38, ENUM_VALUE = 0x1c, CAP = 401 };
static uint8_t *gdm;
static void enum_table(int n, const uint32_t *hash, const uint32_t *values) {
    uint8_t *entries = calloc((size_t)n, ENUM_STRIDE), *index = calloc(CAP, 8);
    for (int i = 0; i < n; i++) {
        memcpy(entries + (size_t)i * ENUM_STRIDE + ENUM_VALUE, &values[i], 4);
        uint32_t slot = hash[i] % CAP;
        for (;;) { uint32_t h; memcpy(&h, index + 8 * slot, 4); if (!h) break; slot = (slot + 1) % CAP; }
        uint32_t cell[2] = {hash[i], (uint32_t)i};
        memcpy(index + 8 * slot, cell, 8);
    }
    int32_t count = n; uint32_t cap = CAP; uint64_t e = (uintptr_t)entries, x = (uintptr_t)index;
    memcpy(gdm + ENUM_BASE + 8, &count, 4); memcpy(gdm + ENUM_BASE + 0x10, &e, 8); memcpy(gdm + ENUM_BASE + 0x18, &x, 8);
    memcpy(gdm + ENUM_BASE + 0x24, &cap, 4);
}

int main(int argc, char **argv) {
    if (argc != 2) return 2;
    FILE *f = fopen(argv[1], "rb");
    if (!f) return 2;
    static uint8_t doc[1 << 16];
    size_t n = fread(doc, 1, sizeof doc, f);
    fclose(f);

    /* where they are */
    TotkShrineMap m;
    check(totk_shrine_map((const uint8_t *)"XX", 2, &m) == 0 && !m.count, "not a BYML: nothing placed");
    check(totk_shrine_map(doc, n, &m) == 3, "three shrines placed (the other rows are refused)");
    check(m.at[0].ok && m.at[0].x == 343.5f && m.at[0].y == 135.25f && m.at[0].z == 1009.0f, "Dungeon000 at its Trans");
    check(m.at[5].ok && m.at[5].z == -2876.0f, "Dungeon005");
    check(m.at[151].ok && m.at[151].x == -4000.0f, "Dungeon151, the last one");
    check(!m.at[1].ok && !m.at[2].ok, "a CheckPoint row and an unnumbered row place nothing");
    check(m.at[7].ok == 0, "a row with no position places nothing");
    check(m.at[9].ok == 0, "a position off the map is refused");

    /* their state: DungeonState.DungeonNNN, Enum {Hidden, Appear, Open, Enter, Clear} */
    uint8_t *main_image = calloc(1, GDM_SLOT + 8);
    gdm = calloc(1, 0xd38);
    uint64_t g = (uintptr_t)gdm;
    memcpy(main_image + GDM_SLOT, &g, 8);
    static const char *const NAMES[] = {"Hidden", "Appear", "Open", "Enter", "Clear"};
    uint32_t hash[TOTK_SHRINES + 2], value[TOTK_SHRINES + 2];
    for (int i = 0; i < TOTK_SHRINES; i++) {
        char name[40];
        snprintf(name, sizeof name, "DungeonState.Dungeon%03d", i);
        hash[i] = companion_hash(name);
        value[i] = companion_hash(NAMES[i % 5]);
    }
    hash[TOTK_SHRINES] = companion_hash("ArrivalPointState.CheckPoint000");
    value[TOTK_SHRINES] = companion_hash("Open");
    hash[TOTK_SHRINES + 1] = companion_hash("ArrivalPointState.CheckPoint001");
    value[TOTK_SHRINES + 1] = companion_hash("Hidden");
    enum_table(TOTK_SHRINES + 2, hash, value);
    /* One activated tower in a Bool table; absent flags remain unknown. */
    uint8_t *bool_entries = calloc(2, 0x18), *bool_index = calloc(CAP, 8);
    uint32_t th = companion_hash("IsOpenCannon.Tower01"), cap = CAP, cell[2] = {th, 0};
    int32_t one = 2; uint64_t e = (uintptr_t)bool_entries, ix = (uintptr_t)bool_index;
    bool_entries[0x16] = 1; memcpy(bool_index + 8 * (th % CAP), cell, 8);
    th = companion_hash("IsVisitLocation.LargeDungeonThunder");
    uint32_t slot = th % CAP;
    while (memcmp(bool_index + 8 * slot, "\0\0\0\0", 4)) slot = (slot + 1) % CAP;
    cell[0] = th; cell[1] = 1; bool_entries[0x18 + 0x16] = 1;
    memcpy(bool_index + 8 * slot, cell, 8);
    memcpy(gdm + 0x10, &one, 4); memcpy(gdm + 0x18, &e, 8);
    memcpy(gdm + 0x20, &ix, 8); memcpy(gdm + 0x2c, &cap, 4);
    TotkGameData d;
    check(totk_gamedata_read((uintptr_t)main_image, rd, 1, &d) == 1 && d.shrines_ok, "every state read");
    check(d.shrine_state[0] == TOTK_SHRINE_HIDDEN && d.shrine_state[1] == TOTK_SHRINE_APPEAR &&
          d.shrine_state[2] == TOTK_SHRINE_OPEN && d.shrine_state[3] == TOTK_SHRINE_ENTER &&
          d.shrine_state[4] == TOTK_SHRINE_CLEAR && d.shrine_state[151] == TOTK_SHRINE_APPEAR, "each shrine's state");
    /* 152 shrines over 5 states: 31 of the first two (0, 1), 30 of the others: found = Open, Enter, Clear */
    check(d.shrines_found == 90 && d.shrines_clear == 30, "found from Open on, as the game counts");
    check(d.tower_active[0] == 1 && d.tower_active[1] == -1, "activated tower and unknown tower");
    check(d.temple_visited[1] == 1 && d.temple_visited[0] == -1, "visited and unknown temples");
    check(d.root_active[0] == 1 && d.root_active[1] == 0 && d.root_active[2] == -1,
          "opened, hidden and unknown lightroots");
    check(totk_gamedata_read((uintptr_t)main_image, rd, 0, &d) == 1 && !d.shrines_ok, "no shrines on a live read");
    value[60] = companion_hash("Elsewhere");
    enum_table(TOTK_SHRINES, hash, value);
    check(totk_gamedata_read((uintptr_t)main_image, rd, 1, &d) == 1 && d.shrine_state[60] == TOTK_SHRINE_UNKNOWN &&
          d.shrine_state[59] == TOTK_SHRINE_CLEAR, "a value outside the Enum is unknown, not found");
    hash[70] = companion_hash("DungeonState.Missing");
    enum_table(TOTK_SHRINES, hash, value);
    check(totk_gamedata_read((uintptr_t)main_image, rd, 1, &d) == 1 && !d.shrines_ok &&
          d.shrine_state[0] == TOTK_SHRINE_UNKNOWN, "a flag missing: no state at all");
    if (failures) return 1;
    printf("pass: shrine table and states\n");
    return 0;
}
