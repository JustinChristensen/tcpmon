#include <vec.h>
#include <stdlib.h>
#include <string.h>
#include <assert.h>

static bool resize_if_needed(struct vec *v) {
    assert(v);
    if (v->size < v->cap) return true;
    size_t new_cap = v->cap == 0 ? 8 : v->cap * 2;
    void *new_data = realloc(v->data, new_cap * v->elem_size);
    if (!new_data) return false;
    v->data = new_data;
    v->cap = new_cap;
    return true;
}

void vec_init(size_t elem_size, struct vec *v) {
    assert(v);
    v->data = NULL;
    v->size = 0;
    v->cap = 0;
    v->elem_size = elem_size;
}

void vec_iter_init(struct vec *v, struct vec_iter *iter) {
    assert(v);
    assert(iter);
    iter->v = v;
    iter->i = 0;
}

void vec_free(struct vec *v, vec_iter_fn free_value_fn, void *arg) {
    assert(v);
    if (free_value_fn) {
        vec_each(free_value_fn, arg, v);
    }
    free(v->data);
    v->data = NULL;
    v->size = v->cap = 0;
}

inline size_t vec_size(const struct vec *v) {
    assert(v);
    return v->size;
}

inline bool vec_empty(const struct vec *v) {
    assert(v);
    return v->size == 0;
}

bool vec_iter_next(void **elem, struct vec_iter *iter) {
    assert(iter);
    assert(iter->v);
    assert(elem);
    if (iter->i >= iter->v->size) {
        iter->i = 0;
        return false;
    }
    *elem = iter->v->data + iter->i++ * iter->v->elem_size;
    return true;
}

void vec_iter_seek_to_end(struct vec_iter *iter) {
    assert(iter);
    assert(iter->v);
    iter->i = vec_size(iter->v);
}


/*
 * Before calling vec_iter_prev to iterate backwards for the first time, 
 * the iterator must be positioned at the end with vec_iter_seek_to_end.
 */
bool vec_iter_prev(void **elem, struct vec_iter *iter) {
    assert(iter);
    assert(iter->v);
    assert(elem);
    if (iter->i == 0) {
        vec_iter_seek_to_end(iter);
        return false;
    }
    *elem = iter->v->data + --iter->i * iter->v->elem_size;
    return true;
}

inline void *vec_get(size_t index, struct vec *v) {
    assert(v);
    assert(index < v->size);
    return (char *)v->data + (index * v->elem_size);
}

inline void vec_set(size_t index, const void *elem, struct vec *v) {
    assert(v);
    assert(elem);
    assert(index < v->size);
    memcpy((char *)v->data + (index * v->elem_size), elem, v->elem_size);
}

inline bool vec_push(const void *elem, struct vec *v) {
    assert(v);
    assert(elem);
    if (!resize_if_needed(v)) return false;
    memcpy((char *)v->data + (v->size * v->elem_size), elem, v->elem_size);
    v->size++;
    return true;
}

inline void *vec_reserve_one(struct vec *v) {
    assert(v);
    if (!resize_if_needed(v)) return NULL;
    return v->data + v->size++ * v->elem_size;
}

void vec_pop(void *out_elem, struct vec *v) {
    assert(v);
    assert(v->size > 0);
    assert(out_elem);
    v->size--;
    memcpy(out_elem, (char *)v->data + (v->size * v->elem_size), v->elem_size);
}

void *vec_find(vec_find_fn fn, void *arg, const struct vec *v) {
    assert(v);
    assert(fn);
    for (size_t i = 0; i < v->size; i++) {
        void *elem = (char *)v->data + (i * v->elem_size);
        if (fn(elem, arg)) return elem;
    }
    return NULL;
}

void vec_each(vec_iter_fn fn, void *arg, struct vec *v) {
    assert(v);
    assert(fn);
    for (size_t i = 0; i < v->size; i++) {
        fn(vec_get(i, v), arg);
    }
}
