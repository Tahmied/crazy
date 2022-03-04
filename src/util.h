#ifndef CR_UTIL_H
#define CR_UTIL_H
#include <stddef.h>
#include <stdint.h>
uint32_t cr_crc32(const uint8_t *buf, size_t len);
uint64_t cr_fnv1a64(const uint8_t *buf, size_t len);
uint32_t cr_xorshift32(uint32_t *state);
uint32_t cr_le32(const uint8_t *p);
uint64_t cr_le64(const uint8_t *p);
void cr_put_le32(uint8_t *p, uint32_t v);
void cr_put_le64(uint8_t *p, uint64_t v);
int cr_write_all(int fd, const void *buf, size_t len);
int cr_read_exact(int fd, void *buf, size_t len);
char *cr_strdup(const char *s);
int cr_file_exists(const char *path);
#endif
