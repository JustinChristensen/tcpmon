#ifndef VEC_H
#define VEC_H

#include <stddef.h>
#include <stdbool.h>

/**
 * Helper to calculate the size of a struct with a Flexible Array Member.
 * struct_type: The base struct (e.g., struct sock_stats)
 * fam_size:    The size of the FAM in bytes (e.g., 64 or sizeof(uint64_t))
 */
#define VEC_FAM_SIZE(struct_type, fam_size) \
    ((sizeof(struct_type) + (fam_size) + (_Alignof(struct_type) - 1)) & ~(_Alignof(struct_type) - 1))

struct vec {
    void *data;
    size_t size;
    size_t cap;
    size_t elem_size;
};

struct vec_iter {
    struct vec *v;
    size_t i;
};

void vec_init(size_t elem_size, struct vec *v);

typedef void (*vec_iter_fn)(void *elem, void *arg);

void vec_free(struct vec *v, vec_iter_fn free_value_fn, void *arg);

size_t vec_size(const struct vec *v);
bool vec_empty(const struct vec *v);

void *vec_get(size_t index, struct vec *v);
void vec_set(size_t index, const void *elem, struct vec *v);

bool vec_push(const void *elem, struct vec *v);
void *vec_reserve_one(struct vec *v);
void vec_pop(void *out_elem, struct vec *v);

typedef bool (*vec_find_fn)(const void *elem, void *arg);
void *vec_find(vec_find_fn fn, void *arg, const struct vec *v);

void vec_each(vec_iter_fn fn, void *arg, struct vec *v);

void vec_iter_init(struct vec *v, struct vec_iter *iter);
bool vec_iter_next(void **elem, struct vec_iter *iter);
void vec_iter_seek_to_end(struct vec_iter *iter);
bool vec_iter_prev(void **elem, struct vec_iter *iter);

#endif
