#ifndef VEC_H
#define VEC_H

#include <stddef.h>
#include <stdbool.h>

struct vec {
    void *data;
    size_t size;
    size_t cap;
    size_t elem_size;
};

void vec_init(size_t elem_size, struct vec *v);
void vec_free(struct vec *v);

size_t vec_size(const struct vec *v);
bool vec_empty(const struct vec *v);

void *vec_get(size_t index, struct vec *v);
void vec_set(size_t index, const void *elem, struct vec *v);

bool vec_push(const void *elem, struct vec *v);
void vec_pop(void *out_elem, struct vec *v);

typedef void (*vec_iter_fn)(void *elem, void *arg);
void vec_each(vec_iter_fn fn, void *arg, struct vec *v);

#endif
