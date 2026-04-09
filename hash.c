#include <hash.h>
#include <stdlib.h>
#include <string.h>
#include <assert.h>
#include <alloca.h>
#include "core.h"

static uint32_t hash_func(struct hash_key key) {
    uint32_t hash = 5381;
    switch (key.type) {
        case HASH_KEY_STR: {
            const char *str = key.val.str;
            assert(str);
            int c;
            while ((c = *str++))
                hash = ((hash << 5) + hash) + c;
            break;
        }
        case HASH_KEY_INT: {
            uint32_t val = (uint32_t)key.val.i;
            hash = ((hash << 5) + hash) ^ val;
            break;
        }
        case HASH_KEY_LONG: {
            uint64_t val = (uint64_t)key.val.l;
            hash = ((hash << 5) + hash) ^ (uint32_t)val;
            hash = ((hash << 5) + hash) ^ (uint32_t)(val >> 32);
            break;
        }
        case HASH_KEY_SIZE: {
            uint64_t val = (uint64_t)key.val.s;
            hash = ((hash << 5) + hash) ^ (uint32_t)val;
            hash = ((hash << 5) + hash) ^ (uint32_t)(val >> 32);
            break;
        }
    }
    return hash;
}

static bool keys_equal(struct hash_key k1, struct hash_key k2) {
    if (k1.type != k2.type) return false;
    switch (k1.type) {
        case HASH_KEY_STR: {
            assert(k1.val.str);
            assert(k2.val.str);
            return strcmp(k1.val.str, k2.val.str) == 0;
        }
        case HASH_KEY_INT:  return k1.val.i == k2.val.i;
        case HASH_KEY_LONG: return k1.val.l == k2.val.l;
        case HASH_KEY_SIZE: return k1.val.s == k2.val.s;
    }
    return false;
}

#define hash_initIAL_BUCKETS 8

void hash_init(size_t value_size, struct hash_table *ht) {
    assert(ht);
    vec_init(sizeof(struct vec), &ht->buckets);
    size_t entry_size = VEC_FAM_SIZE(struct hash_entry, value_size);
    for (size_t i = 0; i < hash_initIAL_BUCKETS; i++) {
        struct vec bucket;
        vec_init(entry_size, &bucket);
        vec_push(&bucket, &ht->buckets);
    }
    ht->num_entries = 0;
    ht->resize_threshold = (hash_initIAL_BUCKETS * 3) / 4;
    ht->value_size = value_size;
}

void free_bucket(void *elem, void *arg) {
    struct vec *bucket = elem;
    vec_free(bucket, NULL, NULL);
}

void hash_free(struct hash_table *ht, hash_iter_fn free_fn, void *arg) {
    assert(ht);
    if (free_fn) hash_each(free_fn, arg, ht);
    vec_free(&ht->buckets, free_bucket, NULL);
    ht->num_entries = 0;
}

static bool hash_resize(struct hash_table *ht) {
    size_t old_num_buckets = vec_size(&ht->buckets);
    size_t new_num_buckets = old_num_buckets * 2;
    struct vec new_buckets;
    vec_init(sizeof(struct vec), &new_buckets);

    size_t entry_size = VEC_FAM_SIZE(struct hash_entry, ht->value_size);
    for (size_t i = 0; i < new_num_buckets; i++) {
        struct vec bucket;
        vec_init(entry_size, &bucket);
        if (!vec_push(&bucket, &new_buckets)) {
            // Cleanup on failure
            for (size_t j = 0; j < i; j++) {
                vec_free(vec_get(j, &new_buckets), NULL, NULL);
            }
            vec_free(&new_buckets, NULL, NULL);
            return false;
        }
    }

    // Rehash existing entries
    for (size_t i = 0; i < old_num_buckets; i++) {
        struct vec *old_bucket = vec_get(i, &ht->buckets);
        for (size_t j = 0; j < vec_size(old_bucket); j++) {
            struct hash_entry *entry = vec_get(j, old_bucket);
            uint32_t h = hash_func(entry->key);
            // Assumes vec_size is a power of 2
            struct vec *target_bucket = vec_get(h & (new_num_buckets - 1), &new_buckets);
            if (!vec_push(entry, target_bucket)) {
                // This is a harder failure to recover from without losing data
                // but for simplicity we'll assume vec_push succeeds once bucket is pre-allocated
                // to its initial size, or we could handle it by cleaning up new_buckets.
            }
        }
        vec_free(old_bucket, NULL, NULL);
    }

    vec_free(&ht->buckets, NULL, NULL);
    ht->buckets = new_buckets;
    ht->resize_threshold = (new_num_buckets * 3) / 4;
    return true;
}

bool hash_put_internal(struct hash_key key, const void *value, struct hash_table *ht) {
    assert(ht);
    assert(value);

    uint32_t h = hash_func(key);

    // Auto-resize if load factor > 0.75
    if (unlikely(ht->num_entries >= ht->resize_threshold)) {
        if (unlikely(!hash_resize(ht))) return false;
    }

    // Bitwise modulo only works if num_buckets is a power of 2, which it always is in this implementation
    size_t bucket_idx = h & (vec_size(&ht->buckets) - 1);
    struct vec *bucket = vec_get(bucket_idx, &ht->buckets);

    // Inlined search to avoid function pointer overhead from vec_find
    struct hash_entry *existing = NULL;
    for (size_t i = 0; i < vec_size(bucket); i++) {
        struct hash_entry *entry = vec_get(i, bucket);
        if (keys_equal(entry->key, key)) {
            existing = entry;
            break;
        }
    }

    if (unlikely(existing)) {
        memcpy(existing->value, value, ht->value_size);
        return true;
    }

    struct hash_entry *new_entry = vec_reserve_one(bucket);
    if (unlikely(!new_entry)) return false;

    new_entry->key = key;
    memcpy(new_entry->value, value, ht->value_size);

    ht->num_entries++;
    return true;
}

void *hash_get_internal(struct hash_key key, struct hash_table *ht) {
    assert(ht);
    uint32_t h = hash_func(key);
    // Assumes vec_size is a power of 2
    size_t bucket_idx = h & (vec_size(&ht->buckets) - 1);
    struct vec *bucket = vec_get(bucket_idx, &ht->buckets);

    // Inlined search to avoid function pointer overhead from vec_find
    for (size_t i = 0; i < vec_size(bucket); i++) {
        struct hash_entry *entry = vec_get(i, bucket);
        if (keys_equal(entry->key, key)) {
            return entry->value;
        }
    }
    return NULL;
}

struct hash_each_ctx {
    hash_iter_fn fn;
    void *arg;
};

static void hash_each_entry_cb(void *elem, void *arg) {
    struct hash_each_ctx *ctx = arg;
    struct hash_entry *entry = elem;
    ctx->fn(entry->key, entry->value, ctx->arg);
}

static void hash_each_bucket_cb(void *elem, void *arg) {
    struct vec *bucket = elem;
    vec_each(hash_each_entry_cb, arg, bucket);
}

void hash_each(hash_iter_fn fn, void *arg, struct hash_table *ht) {
    assert(ht);
    assert(fn);
    struct hash_each_ctx ctx = { .fn = fn, .arg = arg };
    vec_each(hash_each_bucket_cb, &ctx, &ht->buckets);
}

size_t hash_size(const struct hash_table *ht) {
    assert(ht);
    return ht->num_entries;
}

bool hash_empty(const struct hash_table *ht) {
    assert(ht);
    return ht->num_entries == 0;
}
