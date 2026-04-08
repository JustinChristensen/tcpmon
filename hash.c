#include <hash.h>
#include <stdlib.h>
#include <string.h>
#include <assert.h>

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
    for (size_t i = 0; i < num_buckets; i++) {
        struct vec bucket;
        vec_init(sizeof(struct hash_entry *), &bucket);
        vec_push(&bucket, &ht->buckets);
    }
    ht->num_entries = 0;
    ht->value_size = value_size;
}

void hash_free(struct hash_table *ht, void (*free_value)(void *)) {
    if (!ht) return;
    for (size_t i = 0; i < vec_size(&ht->buckets); i++) {
        struct vec *bucket = vec_get(i, &ht->buckets);
        for (size_t j = 0; j < vec_size(bucket); j++) {
            struct hash_entry **entry = vec_get(j, bucket);
            if (free_value)
                free_value((*entry)->value);
            free(*entry);
        }
        vec_free(bucket);
    }
    vec_free(&ht->buckets);
    ht->num_entries = 0;
}

static struct hash_entry *find_entry(struct vec *bucket, struct hash_key key, size_t *index_out) {
    assert(bucket);
    for (size_t i = 0; i < vec_size(bucket); i++) {
        struct hash_entry **entry = vec_get(i, bucket);
        if (keys_equal((*entry)->key, key)) {
            if (index_out) *index_out = i;
            return *entry;
        }
    }
    return NULL;
}

bool hash_put_internal(struct hash_key key, const void *value, struct hash_table *ht) {
    assert(ht);
    assert(value);
    uint32_t h = hash_func(key);
    size_t bucket_idx = h % vec_size(&ht->buckets);
    struct vec *bucket = vec_get(bucket_idx, &ht->buckets);

    struct hash_entry *existing = find_entry(bucket, key, NULL);
    if (existing) {
        memcpy(existing->value, value, ht->value_size);
        return true;
    }

    struct hash_entry *new_entry = malloc(sizeof(*new_entry) + ht->value_size);
    if (!new_entry) return false;

    new_entry->key = key;
    memcpy(new_entry->value, value, ht->value_size);

    if (!vec_push(&new_entry, bucket)) {
        free(new_entry);
        return false;
    }

    ht->num_entries++;
    return true;
}

void *hash_get_internal(struct hash_key key, struct hash_table *ht) {
    assert(ht);
    uint32_t h = hash_func(key);
    size_t bucket_idx = h % vec_size(&ht->buckets);
    struct vec *bucket = vec_get(bucket_idx, &ht->buckets);

    struct hash_entry *entry = find_entry(bucket, key, NULL);
    return entry ? entry->value : NULL;
}

bool hash_remove_internal(struct hash_key key, struct hash_table *ht) {
    assert(ht);
    uint32_t h = hash_func(key);
    size_t bucket_idx = h % vec_size(&ht->buckets);
    struct vec *bucket = vec_get(bucket_idx, &ht->buckets);

    size_t entry_idx;
    struct hash_entry *entry = find_entry(bucket, key, &entry_idx);
    if (!entry) return false;

    // Use vec_get + vec_pop to remove at specific index is not directly supported by vec.h's basic API
    // Actually vec.h doesn't have vec_remove. Let's look at vec.h again or implement with vec_set + vec_pop.
    size_t b_size = vec_size(bucket);
    if (entry_idx < b_size - 1) {
        void *last_entry = vec_get(b_size - 1, bucket);
        vec_set(entry_idx, last_entry, bucket);
    }
    
    struct hash_entry *to_free;
    vec_pop(&to_free, bucket);
    free(to_free);
    
    ht->num_entries--;
    return true;
}

void hash_each(hash_iter_fn fn, void *arg, struct hash_table *ht) {
    assert(ht);
    assert(fn);
    for (size_t i = 0; i < vec_size(&ht->buckets); i++) {
        struct vec *bucket = vec_get(i, &ht->buckets);
        for (size_t j = 0; j < vec_size(bucket); j++) {
            struct hash_entry **entry = vec_get(j, bucket);
            fn((*entry)->key, (*entry)->value, arg);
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
