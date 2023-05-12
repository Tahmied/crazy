#ifndef CR_CONFIG_H
#define CR_CONFIG_H
typedef struct { void *entries; } cr_config;
int cr_config_load(const char *path, cr_config *cfg);
const char *cr_config_get(const cr_config *cfg, const char *key);
int cr_config_get_int(const cr_config *cfg, const char *key, int fallback);
int cr_config_get_bool(const cr_config *cfg, const char *key, int fallback);
void cr_config_free(cr_config *cfg);
#endif
