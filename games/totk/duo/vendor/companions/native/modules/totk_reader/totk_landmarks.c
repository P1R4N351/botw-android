/* Skyview Tower and Lightroot coordinates from the player's RomFS. MIT (LICENSE.MIT). */
#include "totk_landmarks.h"
#include "totk_byml.h"
#include <math.h>
#include <stdio.h>
#include <string.h>

static int number(const char *s, const char *name, int digits, int first, int count) {
    static const char pre[] = "Work/Location/", suf[] = ".game__location__Location.gyml";
    if (!s || strncmp(s, pre, sizeof pre - 1)) return -1;
    s += sizeof pre - 1;
    const size_t len = strlen(name);
    if (strncmp(s, name, len)) return -1;
    s += len;
    int n = 0;
    for (int k = 0; k < digits; ++k) {
        if (!s[k] || s[k] < '0' || s[k] > '9') return -1;
        n = n * 10 + s[k] - '0';
    }
    if (strcmp(s + digits, suf) || n < first || n >= first + count) return -1;
    return n - first;
}
static int parse(const uint8_t *data, size_t size, const char *category, const char *prefix, int digits,
                 int first, int cap, TotkLandmarkPlace *places) {
    if (!data || !size) return 0;
    TotkBymlVal *root = totk_byml(data, size);
    const TotkBymlVal *rows = root ? totk_byml_get(root, category) : NULL;
    int found = 0;
    for (size_t r = 0; rows && rows->type == TOTK_BYML_ARR && r < rows->n; ++r) {
        const TotkBymlVal *row = &rows->items[r], *name = totk_byml_get(row, "LocationName"),
                          *trans = totk_byml_get(row, "Trans");
        const int i = name && name->type == TOTK_BYML_STR ? number(name->s, prefix, digits, first, cap) : -1;
        if (i < 0 || places[i].ok || !trans || trans->type != TOTK_BYML_ARR || !trans->n) continue;
        const TotkBymlVal *pos = &trans->items[0];
        if (pos->type != TOTK_BYML_ARR || pos->n != 3) continue;
        const double x = totk_byml_num(&pos->items[0], NAN), y = totk_byml_num(&pos->items[1], NAN),
                     z = totk_byml_num(&pos->items[2], NAN);
        if (!isfinite(x) || !isfinite(y) || !isfinite(z) || fabs(x) > 6000 || fabs(z) > 5000 || fabs(y) > 10000) continue;
        places[i] = (TotkLandmarkPlace){1, (float)x, (float)y, (float)z};
        ++found;
    }
    totk_byml_free(root);
    return found;
}
/* The location table may contain multiple floors per temple; use the first map-location marker. */
static int parse_temples(const uint8_t *data, size_t size, TotkLandmarkPlace *places) {
    static const char *const ids[TOTK_TEMPLES] = {"LargeDungeonHyruleCastle", "LargeDungeonThunder",
        "LargeDungeonWater", "LargeDungeonWind", "LargeDungeonFire", "LargeDungeonSoul"};
    if (!data || !size) return 0;
    TotkBymlVal *root = totk_byml(data, size);
    const TotkBymlVal *rows = root ? totk_byml_get(root, "Dungeon") : NULL;
    int count = 0;
    for (size_t r = 0; rows && rows->type == TOTK_BYML_ARR && r < rows->n; ++r) {
        const TotkBymlVal *row = &rows->items[r], *name = totk_byml_get(row, "LocationName"),
                          *trans = totk_byml_get(row, "Trans");
        if (!name || name->type != TOTK_BYML_STR || !name->s || !trans || trans->type != TOTK_BYML_ARR || !trans->n) continue;
        char expected[96]; int index = -1;
        for (int k = 0; k < TOTK_TEMPLES; ++k) {
            snprintf(expected, sizeof expected, "Work/Location/%s.game__location__Location.gyml", ids[k]);
            if (!strcmp(name->s, expected)) { index = k; break; }
        }
        if (index < 0 || places[index].ok) continue;
        const TotkBymlVal *p = &trans->items[0];
        if (p->type != TOTK_BYML_ARR || p->n != 3) continue;
        const double x = totk_byml_num(&p->items[0], NAN), y = totk_byml_num(&p->items[1], NAN),
                     z = totk_byml_num(&p->items[2], NAN);
        if (!isfinite(x) || !isfinite(y) || !isfinite(z) || fabs(x) > 6000 || fabs(z) > 5000 || fabs(y) > 10000) continue;
        places[index] = (TotkLandmarkPlace){1, (float)x, (float)y, (float)z}; ++count;
    }
    totk_byml_free(root);
    return count;
}
void totk_landmarks(const uint8_t *main_data, size_t main_size, const uint8_t *depth_data, size_t depth_size,
                    TotkLandmarks *out) {
    if (!out) return;
    memset(out, 0, sizeof *out);
    out->count += parse(main_data, main_size, "Tower", "Tower", 2, 1, TOTK_TOWERS, out->towers);
    out->count += parse(depth_data, depth_size, "CheckPoint", "CheckPoint", 3, 0, TOTK_LIGHTROOTS, out->roots);
    out->count += parse_temples(main_data, main_size, out->temples);
    out->count += parse_temples(depth_data, depth_size, out->temples);
}
