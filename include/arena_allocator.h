#ifndef ARENA_ALLOCATOR_H
#define ARENA_ALLOCATOR_H

#include <stddef.h>
#include <stdint.h>
#include <stdlib.h>

// ==========================================
// 1. Динамическая арена (цепочка чанков)
// ==========================================

typedef struct ArenaChunk {
    struct ArenaChunk *next;
    size_t capacity;
    size_t offset;
    alignas(max_align_t) uint8_t data[]; // Flexible array member (C99+)
} ArenaChunk;

typedef struct {
    ArenaChunk *head;
    ArenaChunk *current;
    size_t default_chunk_size;
} Arena;

// Универсальный список указателей на любые структуры
typedef struct {
    void **items;
    size_t count;
    size_t capacity;
} PtrList;

bool arena_init(Arena *a, size_t default_chunk_size);
void *arena_alloc(Arena *a, size_t size);
char *arena_strdup(Arena *a, const char *str);
void arena_destroy(Arena *a);
bool ptr_list_push(PtrList *list, Arena *a, void *item);

#endif // ARENA_ALLOCATOR_H