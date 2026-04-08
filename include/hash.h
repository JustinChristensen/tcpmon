#ifndef HASH_H
#define HASH_H

#include <stddef.h>
#include <stdbool.h>
#include <stdint.h>
#include "vec.h"

enum hash_key_type {
    HASH_KEY_STR,
    HASH_KEY_INT,
    HASH_KEY_LONG,
    HASH_KEY_SIZE,
};

struct hash_key {
    enum hash_key_type type;
    union {
        const char *str;
        int i;
        long l;
        size_t s;
    } val;
};

// Entries in the buckets are pointers to hash_entry elements
// since they have a flexible array member
struct hash_entry {
    struct hash_key key;
    uint8_t value[];
};

struct hash_table {
    struct vec buckets; // vector of struct vec (each bucket is a vec of *hash_entry)
    size_t num_entries;
    size_t value_size;
};

void hash_init(size_t num_buckets, size_t value_size, struct hash_table *ht);
void hash_free(struct hash_table *ht, void (*free_value)(void *));

bool hash_put_internal(struct hash_key key, const void *value, struct hash_table *ht);
void *hash_get_internal(struct hash_key key, struct hash_table *ht);
bool hash_remove_internal(struct hash_key key, struct hash_table *ht);

typedef void (*hash_iter_fn)(struct hash_key key, void *value, void *arg);
void hash_each(hash_iter_fn fn, void *arg, struct hash_table *ht);

size_t hash_size(const struct hash_table *ht);
bool hash_empty(const struct hash_table *ht);

static inline struct hash_key hash_key_str(const char *str) {
    return (struct hash_key){ .type = HASH_KEY_STR, .val.str = str };
}

static inline struct hash_key hash_key_int(int i) {
    return (struct hash_key){ .type = HASH_KEY_INT, .val.i = i };
}

static inline struct hash_key hash_key_long(long l) {
    return (struct hash_key){ .type = HASH_KEY_LONG, .val.l = l };
}

static inline struct hash_key hash_key_size(size_t s) {
    return (struct hash_key){ .type = HASH_KEY_SIZE, .val.s = s };
}

#define HASH_KEY(x) _Generic((x), \
    char *: hash_key_str, \
    const char *: hash_key_str, \
    int: hash_key_int, \
    long: hash_key_long, \
    unsigned long: hash_key_long, \
    unsigned long long: hash_key_long \
)(x)

#define hash_put(ht, key, val) hash_put_internal(HASH_KEY(key), val, ht)
#define hash_get(ht, key) hash_get_internal(HASH_KEY(key), ht)
#define hash_remove(ht, key) hash_remove_internal(HASH_KEY(key), ht)

#endif
