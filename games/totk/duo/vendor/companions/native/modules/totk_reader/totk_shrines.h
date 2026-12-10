/* totk_shrines.c: where Tears of the Kingdom's shrines are, from the player's own files (MIT, LICENSE.MIT). */
#pragma once
#include <stddef.h>
#include <stdint.h>
#include "totk_gamedata.h"
#ifdef __cplusplus
extern "C" {
#endif
/* One shrine of the main field: DungeonNNN of the game's location table, at index NNN (the index of the GameData flag
   DungeonState.DungeonNNN and of the message label DungeonNNN). ok = 0 when the table has no row for it. */
typedef struct {
    int ok;
    float x, y, z;              /* the location marker's position: where the game's map draws the shrine's icon */
} TotkShrinePlace;
typedef struct {
    int count;                  /* rows found (152 on 1.4.3) */
    TotkShrinePlace at[TOTK_SHRINES];
} TotkShrineMap;
/* The Shrine rows of Banc/MainField/LocationArea/MainField.locationarea.byml.zs (decompressed: d[0..n)). Returns the
   number of shrines placed (0 when the document is not that table). */
int totk_shrine_map(const uint8_t *d, size_t n, TotkShrineMap *out);
#ifdef __cplusplus
}
#endif
