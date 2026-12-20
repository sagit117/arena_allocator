#include "arena_allocator.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static ArenaChunk *chunk_create(size_t capacity) {
    ArenaChunk *chunk = malloc(sizeof(ArenaChunk) + capacity);
    
    if (!chunk) return NULL;

    chunk->next = NULL;
    chunk->capacity = capacity;
    chunk->offset = 0;

    return chunk;
}

bool arena_init(Arena *a, size_t default_chunk_size) {
    ArenaChunk *first = chunk_create(default_chunk_size);

    if (!first) return false;

    a->head = first;
    a->current = first;
    a->default_chunk_size = default_chunk_size;

    return true;
}

void *arena_alloc(Arena *a, size_t size) {
    size_t align = alignof(max_align_t);
    ArenaChunk *c = a->current;

    size_t aligned_offset = (c->offset + (align - 1)) & ~(align - 1);

    // Если в текущем чанке не хватает места — выделяем новый чанк
    if (aligned_offset + size > c->capacity) {
        size_t next_cap = (size > a->default_chunk_size) ? size : a->default_chunk_size;
        ArenaChunk *new_chunk = chunk_create(next_cap);
        if (!new_chunk) return NULL;

        c->next = new_chunk;
        a->current = new_chunk;
        c = new_chunk;
        aligned_offset = 0;
    }

    void *ptr = c->data + aligned_offset;
    c->offset = aligned_offset + size;

    return ptr;
}

char *arena_strdup(Arena *a, const char *str) {
    if (!str) return NULL;

    size_t len = strlen(str) + 1;
    char *copy = arena_alloc(a, len);

    if (copy) {
        memcpy(copy, str, len);
    }

    return copy;
}

void arena_destroy(Arena *a) {
    ArenaChunk *curr = a->head;

    while (curr) {
        ArenaChunk *next = curr->next;
        free(curr);
        curr = next;
    }

    a->head = a->current = NULL;
}

bool ptr_list_push(PtrList *list, Arena *a, void *item) {
    if (list->count == list->capacity) {
        size_t new_cap = (list->capacity == 0) ? 256 : list->capacity * 2;
        size_t old_bytes = list->capacity * sizeof(void *);
        size_t new_bytes = new_cap * sizeof(void *);

        ArenaChunk *c = a->current;
        // Приводим к uint8_t *, как и тип поля c->data
        if (list->items && (uint8_t *)list->items + old_bytes == c->data + c->offset) {
            size_t extra_bytes = new_bytes - old_bytes;
            if (c->offset + extra_bytes <= c->capacity) {
                c->offset += extra_bytes;
                list->capacity = new_cap;
                list->items[list->count++] = item;
                return true;
            }
        }

        // Обычное выделение в арене, если между переаллокациями были другие аллокации
        void **new_items = arena_alloc(a, new_bytes);
        if (!new_items) return false;
        
        if (list->items) {
            memcpy(new_items, list->items, old_bytes);
        }
        list->items = new_items;
        list->capacity = new_cap;
    }

    list->items[list->count++] = item;
    return true;
}