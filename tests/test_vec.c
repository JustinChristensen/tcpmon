#include "../vendor/Unity/src/unity.h"
#include "../vec.h"
#include <stdlib.h>

struct vec v;

void setUp(void) {
    vec_init(sizeof(int), &v);
}

void tearDown(void) {
    vec_free(&v);
}

void test_vec_init_empty(void) {
    TEST_ASSERT_TRUE(vec_empty(&v));
    TEST_ASSERT_EQUAL_UINT(0, vec_size(&v));
}

void test_vec_push_get(void) {
    int val1 = 10;
    int val2 = 20;
    TEST_ASSERT_TRUE(vec_push(&val1, &v));
    TEST_ASSERT_TRUE(vec_push(&val2, &v));
    
    TEST_ASSERT_EQUAL_UINT(2, vec_size(&v));
    TEST_ASSERT_EQUAL_INT(10, *(int*)vec_get(0, &v));
    TEST_ASSERT_EQUAL_INT(20, *(int*)vec_get(1, &v));
}

void test_vec_pop(void) {
    int val = 42;
    vec_push(&val, &v);
    
    int popped;
    vec_pop(&popped, &v);
    
    TEST_ASSERT_EQUAL_INT(42, popped);
    TEST_ASSERT_EQUAL_UINT(0, vec_size(&v));
    TEST_ASSERT_TRUE(vec_empty(&v));
}

void test_vec_set(void) {
    int val1 = 10;
    int val2 = 20;
    vec_push(&val1, &v);
    
    vec_set(0, &val2, &v);
    TEST_ASSERT_EQUAL_INT(20, *(int*)vec_get(0, &v));
}

void iter_callback(void *elem, void *arg) {
    int *sum = (int *)arg;
    *sum += *(int *)elem;
}

void test_vec_each(void) {
    int values[] = {1, 2, 3, 4, 5};
    for (int i = 0; i < 5; i++) {
        vec_push(&values[i], &v);
    }
    
    int sum = 0;
    vec_each(iter_callback, &sum, &v);
    TEST_ASSERT_EQUAL_INT(15, sum);
}

void test_vec_growth(void) {
    // vec_init starts with cap 0, first push makes it 8
    for (int i = 0; i < 100; i++) {
        vec_push(&i, &v);
    }
    TEST_ASSERT_EQUAL_UINT(100, vec_size(&v));
    TEST_ASSERT_EQUAL_INT(0, *(int*)vec_get(0, &v));
    TEST_ASSERT_EQUAL_INT(99, *(int*)vec_get(99, &v));
}

int main(void) {
    UNITY_BEGIN();
    RUN_TEST(test_vec_init_empty);
    RUN_TEST(test_vec_push_get);
    RUN_TEST(test_vec_pop);
    RUN_TEST(test_vec_set);
    RUN_TEST(test_vec_each);
    RUN_TEST(test_vec_growth);
    return UNITY_END();
}
