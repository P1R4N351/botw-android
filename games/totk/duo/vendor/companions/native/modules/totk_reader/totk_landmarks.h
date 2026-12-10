/* Locations for the owner's map: read from the player's own 1.4.3 game files. MIT (LICENSE.MIT). */
#pragma once
#include <stddef.h>
#include <stdint.h>
#ifdef __cplusplus
extern "C" {
#endif
enum { TOTK_TOWERS = 15, TOTK_LIGHTROOTS = 152, TOTK_TEMPLES = 6 };
typedef struct { int ok; float x, y, z; } TotkLandmarkPlace;
typedef struct { int count; TotkLandmarkPlace towers[TOTK_TOWERS]; TotkLandmarkPlace roots[TOTK_LIGHTROOTS]; TotkLandmarkPlace temples[TOTK_TEMPLES]; } TotkLandmarks;
/* Parse main-field Tower and depths CheckPoint rows. Missing files or malformed entries remain absent. */
void totk_landmarks(const uint8_t *main_data, size_t main_size, const uint8_t *depth_data, size_t depth_size, TotkLandmarks *out);
#ifdef __cplusplus
}
#endif
