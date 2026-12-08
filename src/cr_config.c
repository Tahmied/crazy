#include "cr_config.h"
#include "cr_hashmap.h"
#include "util.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

int cr_config_load(const char *path, cr_config *cfg) {
    if (!cfg) return -1;
    cfg->entries = cr_map_new(16);
    if (!cfg->entries) return -1;
    FILE *f = fopen(path, "r");
    if (!f) { cr_config_free(cfg); return -1; }
    char line[512];
    while (fgets(line, sizeof(line), f)) {
        char *p = line;
        while (*p == ' ' || *p == '\t') p++;
        if (*p == '#' || *p == '\n' || *p == '\0') continue;
        char *eq = strchr(p, '=');
        if (!eq) continue;
        *eq = '\0';
        char *key = p, *val = eq + 1;
        char *end = key + strlen(key);
        while (end > key && (end[-1] == ' ' || end[-1] == '\t')) *--end = '\0';
        while (*val == ' ' || *val == '\t') val++;
        end = val + strlen(val);
        while (end > val && (end[-1] == '\n' || end[-1] == '\r' || end[-1] == ' ')) *--end = '\0';
        if (*key && *val)
            cr_map_put((cr_hashmap *)cfg->entries, cr_slice_cstr(key),
                       cr_slice_make(val, strlen(val) + 1));
    }
    fclose(f);
    return 0;
}

const char *cr_config_get(const cr_config *cfg, const char *key) {
    if (!cfg || !cfg->entries) return NULL;
    cr_slice v;
    if (cr_map_get((cr_hashmap *)cfg->entries, cr_slice_cstr(key), &v) != CR_OK) return NULL;
    return (const char *)v.data; /* NUL-terminated by cr_map_put */
}

int cr_config_get_int(const cr_config *cfg, const char *key, int fallback) {
    const char *s = cr_config_get(cfg, key);
    return s ? (int)strtol(s, NULL, 10) : fallback;
}

int cr_config_get_bool(const cr_config *cfg, const char *key, int fallback) {
    const char *s = cr_config_get(cfg, key);
    if (!s) return fallback;
    return (strcmp(s, "1") == 0 || strcmp(s, "true") == 0 || strcmp(s, "yes") == 0) ? 1 : 0;
}

void cr_config_free(cr_config *cfg) {
    if (!cfg || !cfg->entries) return;
    cr_map_free((cr_hashmap *)cfg->entries);
    cfg->entries = NULL;
}
