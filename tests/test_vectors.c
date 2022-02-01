#include "test.h"
#include "util.h"
#include <dirent.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

/* Validate every deterministic regression vector shipped in tests/vectors. */
int test_vectors(void) {
    DIR *d = opendir("tests/vectors");
    if (!d) return 0;
    struct dirent *e;
    long files = 0, checks = 0;
    while ((e = readdir(d)) != NULL) {
        size_t n = strlen(e->d_name);
        if (n < 5 || strcmp(e->d_name + n - 4, ".vec") != 0) continue;
        char path[1024];
        snprintf(path, sizeof(path), "tests/vectors/%s", e->d_name);
        FILE *f = fopen(path, "r");
        if (!f) continue;
        char line[512];
        while (fgets(line, sizeof(line), f)) {
            char kind[16], key[256], expect[64];
            if (line[0] == '#') continue;
            if (sscanf(line, "%15s %255s %63s", kind, key, expect) != 3) continue;
            char got[64];
            if (strcmp(kind, "fnv1a") == 0) {
                uint64_t h = cr_fnv1a64((const uint8_t *)key, strlen(key));
                snprintf(got, sizeof(got), "%016llx", (unsigned long long)h);
            } else if (strcmp(kind, "crc32") == 0) {
                uint32_t c = cr_crc32((const uint8_t *)key, strlen(key));
                snprintf(got, sizeof(got), "%08x", c);
            } else {
                continue;
            }
            CHECK(strcmp(got, expect) == 0);
            checks++;
        }
        fclose(f);
        files++;
    }
    closedir(d);
    printf("    (%ld vector files, %ld checks)\n", files, checks);
    return 0;
}
