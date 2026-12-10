#include "totk_landmarks.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
static int readfile(const char *path, unsigned char *buf, size_t cap, size_t *n) {
    FILE *f = fopen(path, "rb"); if (!f) return 0; *n = fread(buf, 1, cap, f); fclose(f); return 1;
}
int main(int argc, char **argv) {
    if (argc != 3) return 2;
    unsigned char a[65536], b[65536]; size_t na, nb;
    if (!readfile(argv[1],a,sizeof a,&na) || !readfile(argv[2],b,sizeof b,&nb)) return 2;
    TotkLandmarks m; totk_landmarks(a,na,b,nb,&m);
    if (m.count != 7 || !m.towers[0].ok || m.towers[0].x != 1 || !m.towers[14].ok ||
        !m.roots[0].ok || m.roots[0].z != -7 || !m.roots[119].ok || !m.roots[147].ok || !m.temples[1].ok || !m.temples[4].ok || m.temples[0].ok || m.towers[1].ok || m.roots[1].ok) return 1;
    totk_landmarks((const unsigned char *)"XX", 2, NULL, 0, &m);
    if (m.count || m.towers[0].ok || m.roots[0].ok) return 1;
    puts("pass: tower and lightroot locations"); return 0;
}
