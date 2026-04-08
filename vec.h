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

void vec_init(struct vec *v, size_t elem_size);
void vec_free(struct vec *v);

size_t vec_size(const struct vec *v);
bool vec_empty(const struct vec *v);

void *vec_get(struct vec *v, size_t index);
void vec_set(struct vec *v, size_t index, const void *elem);

bool vec_push(struct vec *v, const void *elem);
void vec_pop(struct vec *v, void *out_elem);

typedef void (*vec_iter_fn)(void *elem, void *arg);
void vec_each(struct vec *v, vec_iter_fn fn, void *arg);

#endif
