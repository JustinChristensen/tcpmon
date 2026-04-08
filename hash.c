#include <hash.h>
#include <stdlib.h>
#include <string.h>
#include <assert.h>
#include <alloca.h>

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

void hash_init(size_t num_buckets, size_t value_size, struct hash_table *ht) {
    assert(ht);
    vec_init(sizeof(struct vec), &ht->buckets);
    size_t entry_size = VEC_FAM_SIZE(struct hash_entry, value_size);
    for (size_t i = 0; i < num_buckets; i++) {
        struct vec bucket;
        vec_init(entry_size, &bucket);
        vec_push(&bucket, &ht->buckets);
    }
    ht->num_entries = 0;
    ht->value_size = value_size;
}

void hash_free(struct hash_table *ht, free_fn free_value) {
    if (!ht) return;
    for (size_t i = 0; i < vec_size(&ht->buckets); i++) {
        struct vec *bucket = vec_get(i, &ht->buckets);
        if (free_value) {
            for (size_t j = 0; j < vec_size(bucket); j++) {
                struct hash_entry *entry = vec_get(j, bucket);
                free_value(entry->value);
            }
        }
        vec_free(bucket);
    }
    vec_free(&ht->buckets);
    ht->num_entries = 0;
}

static bool find_callback(const void *elem, void *arg) {
    struct hash_key *key = arg;
    const struct hash_entry *entry = elem;
    return keys_equal(entry->key, *key);
}

static struct hash_entry *find_entry(struct vec *bucket, struct hash_key key) {
    assert(bucket);
    return vec_find(find_callback, &key, bucket);
}

bool hash_put_internal(struct hash_key key, const void *value, struct hash_table *ht) {
    assert(ht);
    assert(value);
    uint32_t h = hash_func(key);
    size_t bucket_idx = h % vec_size(&ht->buckets);
    struct vec *bucket = vec_get(bucket_idx, &ht->buckets);

    struct hash_entry *existing = find_entry(bucket, key);
    if (existing) {
        memcpy(existing->value, value, ht->value_size);
        return true;
    }

    size_t entry_size = VEC_FAM_SIZE(struct hash_entry, ht->value_size);
    struct hash_entry *new_entry = alloca(entry_size);

    new_entry->key = key;
    memcpy(new_entry->value, value, ht->value_size);

    bool ok = vec_push(new_entry, bucket);

    if (!ok) return false;

    ht->num_entries++;
    return true;
}

void *hash_get_internal(struct hash_key key, struct hash_table *ht) {
    assert(ht);
    uint32_t h = hash_func(key);
    size_t bucket_idx = h % vec_size(&ht->buckets);
    struct vec *bucket = vec_get(bucket_idx, &ht->buckets);

    struct hash_entry *entry = find_entry(bucket, key);
    return entry ? entry->value : NULL;
}

void hash_each(hash_iter_fn fn, void *arg, struct hash_table *ht) {
    assert(ht);
    assert(fn);
    for (size_t i = 0; i < vec_size(&ht->buckets); i++) {
        struct vec *bucket = vec_get(i, &ht->buckets);
        for (size_t j = 0; j < vec_size(bucket); j++) {
            struct hash_entry *entry = vec_get(j, bucket);
            fn(entry->key, entry->value, arg);
        }
    }
}

size_t hash_size(const struct hash_table *ht) {
    assert(ht);
    return ht->num_entries;
}

bool hash_empty(const struct hash_table *ht) {
    assert(ht);
    return ht->num_entries == 0;
}
