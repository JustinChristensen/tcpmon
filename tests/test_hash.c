#include "../vendor/Unity/src/unity.h"
#include <hash.h>
#include <string.h>

struct hash_table ht;

void setUp(void) {
    hash_init(16, sizeof(int), &ht);
}

void tearDown(void) {
    hash_free(&ht, NULL);
}

void test_hash_init_empty(void) {
    TEST_ASSERT_TRUE(hash_empty(&ht));
    TEST_ASSERT_EQUAL_UINT(0, hash_size(&ht));
}

void test_hash_put_get_int(void) {
    int val = 42;
    TEST_ASSERT_TRUE(hash_put(&ht, "key1", &val));
    
    int *ret = hash_get(&ht, "key1");
    TEST_ASSERT_NOT_NULL(ret);
    TEST_ASSERT_EQUAL_INT(42, *ret);
    TEST_ASSERT_EQUAL_UINT(1, hash_size(&ht));
}

void test_hash_put_overwrite(void) {
    int val1 = 42;
    int val2 = 84;
    hash_put(&ht, "key1", &val1);
    hash_put(&ht, "key1", &val2);
    
    int *ret = hash_get(&ht, "key1");
    TEST_ASSERT_NOT_NULL(ret);
    TEST_ASSERT_EQUAL_INT(84, *ret);
    TEST_ASSERT_EQUAL_UINT(1, hash_size(&ht));
}

void test_hash_remove(void) {
    int val = 42;
    hash_put(&ht, "key1", &val);
    TEST_ASSERT_EQUAL_UINT(1, hash_size(&ht));
    
    TEST_ASSERT_TRUE(hash_remove(&ht, "key1"));
    TEST_ASSERT_NULL(hash_get(&ht, "key1"));
    TEST_ASSERT_EQUAL_UINT(0, hash_size(&ht));
}

void test_hash_multiple_keys(void) {
    int v1 = 10, v2 = 20, v3 = 30;
    hash_put(&ht, "key1", &v1);
    hash_put(&ht, "key2", &v2);
    hash_put(&ht, "key3", &v3);
    
    TEST_ASSERT_EQUAL_UINT(3, hash_size(&ht));
    TEST_ASSERT_EQUAL_INT(10, *(int*)hash_get(&ht, "key1"));
    TEST_ASSERT_EQUAL_INT(20, *(int*)hash_get(&ht, "key2"));
    TEST_ASSERT_EQUAL_INT(30, *(int*)hash_get(&ht, "key3"));
}

void test_hash_numeric_keys(void) {
    int val = 100;
    hash_put(&ht, 123, &val);
    int *ret = hash_get(&ht, 123);
    TEST_ASSERT_NOT_NULL(ret);
    TEST_ASSERT_EQUAL_INT(100, *ret);
    
    size_t s_key = 456;
    int val2 = 200;
    hash_put(&ht, s_key, &val2);
    ret = hash_get(&ht, s_key);
    TEST_ASSERT_NOT_NULL(ret);
    TEST_ASSERT_EQUAL_INT(200, *ret);
}

void iter_callback(struct hash_key key, void *value, void *arg) {
    int *count = (int *)arg;
    (*count)++;
}

void test_hash_each(void) {
    int val = 1;
    hash_put(&ht, "a", &val);
    hash_put(&ht, "b", &val);
    hash_put(&ht, "c", &val);
    
    int count = 0;
    hash_each(iter_callback, &count, &ht);
    TEST_ASSERT_EQUAL_INT(3, count);
}

int main(void) {
    UNITY_BEGIN();
    RUN_TEST(test_hash_init_empty);
    RUN_TEST(test_hash_put_get_int);
    RUN_TEST(test_hash_put_overwrite);
    RUN_TEST(test_hash_remove);
    RUN_TEST(test_hash_multiple_keys);
    RUN_TEST(test_hash_numeric_keys);
    RUN_TEST(test_hash_each);
    return UNITY_END();
}
