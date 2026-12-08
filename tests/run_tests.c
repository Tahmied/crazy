#include "test.h"
#include "crazy.h"

int cr_test_failures = 0;

int test_crc32(void);
int test_slice_basic(void);
int test_vector(void);
int test_hashmap(void);
int test_bloom(void);
int test_skiplist(void);
int test_wal(void);
int test_sstable(void);
int test_db(void);
int test_config(void);
int test_bloom_fp(void);
int test_stress(void);
int test_prefix(void);
int test_backup(void);
int test_rng(void);
int test_large(void);
int test_corrupt(void);
int test_vec_search(void);
int test_cmp(void);
int test_crc_vectors(void);
int test_header(void);
int test_sstable_bounds(void);
int test_hashmap_stress(void);
int test_sl_snapshot(void);
int test_sync(void);
int test_api_contract(void);
int test_recovery(void);
int test_verify(void);

int main(void) {
    printf("crazy test suite (v%s)\n", CRZY_VERSION);
    RUN(test_crc32);
    RUN(test_slice_basic);
    RUN(test_vector);
    RUN(test_hashmap);
    RUN(test_bloom);
    RUN(test_skiplist);
    RUN(test_wal);
    RUN(test_sstable);
    RUN(test_db);
    RUN(test_config);
    RUN(test_bloom_fp);
    RUN(test_stress);
    RUN(test_prefix);
    RUN(test_backup);
    RUN(test_rng);
    RUN(test_large);
    RUN(test_corrupt);
    RUN(test_vec_search);
    RUN(test_cmp);
    RUN(test_crc_vectors);
    RUN(test_header);
    RUN(test_sstable_bounds);
    RUN(test_hashmap_stress);
    RUN(test_sl_snapshot);
    RUN(test_sync);
    RUN(test_api_contract);
    RUN(test_recovery);
    RUN(test_verify);
    printf("%d failure(s)\n", cr_test_failures);
    return cr_test_failures ? 1 : 0;
}
