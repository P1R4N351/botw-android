/* Where Tears of the Kingdom's shrines are. MIT, like the reader (LICENSE.MIT).

   Everything comes from the player's own files at runtime; no shrine name or position is built in.
   - Banc/MainField/LocationArea/MainField.locationarea.byml.zs (zstd with the zs.zsdic dictionary) is the game's table
     of map locations, one array per kind. Its "Shrine" array has one row per shrine of the main field (152 on 1.4.3):
     LocationName "Work/Location/DungeonNNN.game__location__Location.gyml", Trans [[x, y, z]] (the location marker's
     position, where the game's own map puts the icon), InstanceID [...]. NNN is the same number as in the GameData
     flag DungeonState.DungeonNNN (totk_gamedata.c) and in the shrine's name label DungeonNNN of
     LocationMsg/Location.msbt (the module reads that). The Depths' Lightroots are the "CheckPoint" rows of
     MinusField.locationarea (CheckPoint000..119), not read here.
   - Parsed with totk_byml.c (TotK Native's BYML reader). */
#include "totk_shrines.h"
#include "totk_byml.h"
#include <math.h>
#include <string.h>

static const char PREFIX[] = "Work/Location/Dungeon", SUFFIX[] = ".game__location__Location.gyml";

/* NNN of ".../DungeonNNN.game__location__Location.gyml", -1 otherwise */
static int shrine_index(const char *s) {
    size_t lp = sizeof PREFIX - 1, ls = sizeof SUFFIX - 1, n = s ? strlen(s) : 0;
    if (n != lp + 3 + ls || strncmp(s, PREFIX, lp) || strcmp(s + lp + 3, SUFFIX)) return -1;
    int v = 0;
    for (size_t i = lp; i < lp + 3; i++) {
        if (s[i] < '0' || s[i] > '9') return -1;
        v = v * 10 + (s[i] - '0');
    }
    return v < TOTK_SHRINES ? v : -1;
}

int totk_shrine_map(const uint8_t *d, size_t n, TotkShrineMap *out) {
    memset(out, 0, sizeof *out);
    TotkBymlVal *root = totk_byml(d, n);
    const TotkBymlVal *rows = root ? totk_byml_get(root, "Shrine") : NULL;
    for (size_t r = 0; rows && rows->type == TOTK_BYML_ARR && r < rows->n; r++) {
        const TotkBymlVal *row = &rows->items[r], *name = totk_byml_get(row, "LocationName"),
                          *trans = totk_byml_get(row, "Trans");
        const int i = name && name->type == TOTK_BYML_STR ? shrine_index(name->s) : -1;
        if (i < 0 || out->at[i].ok || !trans || trans->type != TOTK_BYML_ARR || trans->n < 1) continue;
        const TotkBymlVal *p = &trans->items[0];   /* a shrine has one marker */
        if (p->type != TOTK_BYML_ARR || p->n != 3) continue;
        const double x = totk_byml_num(&p->items[0], NAN), y = totk_byml_num(&p->items[1], NAN),
                     z = totk_byml_num(&p->items[2], NAN);
        if (!isfinite(x) || !isfinite(y) || !isfinite(z) || fabs(x) > 6000 || fabs(z) > 5000 || fabs(y) > 10000) continue;
        out->at[i] = (TotkShrinePlace){1, (float)x, (float)y, (float)z};
        out->count++;
    }
    totk_byml_free(root);
    return out->count;
}
