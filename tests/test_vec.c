#include "../vendor/Unity/src/unity.h"
#include <vec.h>
#include <stdlib.h>

struct vec v;

void setUp(void) {
    vec_init(sizeof(int), &v);
}

void tearDown(void) {
    vec_free(&v, NULL, NULL);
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

bool find_callback(const void *elem, void *arg) {
    int val = *(const int *)elem;
    int target = *(int *)arg;
    return val == target;
}

void test_vec_find(void) {
    int values[] = {1, 2, 3, 4, 5};
    for (int i = 0; i < 5; i++) {
        vec_push(&values[i], &v);
    }
    
    int target = 3;
    int *found = (int *)vec_find(find_callback, &target, &v);
    TEST_ASSERT_NOT_NULL(found);
    TEST_ASSERT_EQUAL_INT(3, *found);
    
    int missing = 10;
    int *not_found = (int *)vec_find(find_callback, &missing, &v);
    TEST_ASSERT_NULL(not_found);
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

struct fam_struct {
    int id;
    char data[];
};

void test_vec_fam_size(void) {
    size_t sz = VEC_FAM_SIZE(struct fam_struct, 10);
    // The size should at least be sizeof(struct fam_struct) + 10
    TEST_ASSERT_TRUE(sz >= sizeof(struct fam_struct) + 10);
    // It should also be aligned to struct fam_struct (usually 4 or 8)
    TEST_ASSERT_EQUAL_UINT(0, sz % _Alignof(struct fam_struct));

    struct vec fam_v;
    vec_init(sz, &fam_v);
    
    struct fam_struct *f = malloc(sz);
    f->id = 1;
    for (int i = 0; i < 10; i++) f->data[i] = 'a' + i;
    
    vec_push(f, &fam_v);
    
    struct fam_struct *f2 = malloc(sz);
    f2->id = 2;
    for (int i = 0; i < 10; i++) f2->data[i] = 'z' - i;
    
    vec_push(f2, &fam_v);
    
    TEST_ASSERT_EQUAL_UINT(2, vec_size(&fam_v));
    
    struct fam_struct *g1 = vec_get(0, &fam_v);
    TEST_ASSERT_EQUAL_INT(1, g1->id);
    TEST_ASSERT_EQUAL_INT('a', g1->data[0]);
    TEST_ASSERT_EQUAL_INT('j', g1->data[9]);
    
    struct fam_struct *g2 = vec_get(1, &fam_v);
    TEST_ASSERT_EQUAL_INT(2, g2->id);
    TEST_ASSERT_EQUAL_INT('z', g2->data[0]);
    TEST_ASSERT_EQUAL_INT('q', g2->data[9]);
    
    vec_free(&fam_v, NULL, NULL);
    free(f);
    free(f2);
}

void test_vec_iter(void) {
    int values[] = {1, 2, 3};
    for (int i = 0; i < 3; i++) {
        vec_push(&values[i], &v);
    }

    struct vec_iter iter;
    vec_iter_init(&v, &iter);

    int *val;
    int count = 0;
    
    // First pass: forward
    while (vec_iter_next((void **)&val, &iter)) {
        TEST_ASSERT_EQUAL_INT(values[count], *val);
        count++;
    }
    TEST_ASSERT_EQUAL_INT(3, count);

    // Second pass: backward (after seek to end)
    vec_iter_seek_to_end(&iter);
    count = 2;
    while (vec_iter_prev((void **)&val, &iter)) {
        TEST_ASSERT_EQUAL_INT(values[count], *val);
        count--;
    }
    TEST_ASSERT_EQUAL_INT(-1, count);

    // Third pass: reuse for forward again
    vec_iter_init(&v, &iter);
    count = 0;
    while (vec_iter_next((void **)&val, &iter)) {
        TEST_ASSERT_EQUAL_INT(values[count], *val);
        count++;
    }
    TEST_ASSERT_EQUAL_INT(3, count);
}

int main(void) {
    UNITY_BEGIN();
    RUN_TEST(test_vec_init_empty);
    RUN_TEST(test_vec_push_get);
    RUN_TEST(test_vec_pop);
    RUN_TEST(test_vec_set);
    RUN_TEST(test_vec_each);
    RUN_TEST(test_vec_find);
    RUN_TEST(test_vec_growth);
    RUN_TEST(test_vec_fam_size);
    RUN_TEST(test_vec_iter);
    return UNITY_END();
}
