#include "arena_allocator.h"
#include <stdio.h>

typedef struct {
    char *subject;
    int32_t priority;
    int32_t ba;
    int32_t sa;
    int32_t be;
    int32_t fe;
    int32_t qa;
} Task;

// Контейнер для неизвестного количества Task (массив указателей на структуры в арене)
typedef struct {
    Task **items;
    size_t count;
    size_t capacity;
} TaskList;

bool task_list_add(TaskList *list, Arena *a, const char *subject,
                   int32_t priority, int32_t ba, int32_t sa,
                   int32_t be, int32_t fe, int32_t qa) {
    // 1. Расширяем массив указателей при необходимости (удваиваем емкость)
    if (list->count == list->capacity) {
        size_t new_cap = (list->capacity == 0) ? 16 : list->capacity * 2;
        Task **new_items = realloc(list->items, new_cap * sizeof(Task *));
        if (!new_items) return false;
        list->items = new_items;
        list->capacity = new_cap;
    }

    // 2. Выделяем саму структуру Task и строку subject внутри арены
    Task *t = arena_alloc(a, sizeof(Task));
    if (!t) return false;

    t->subject = arena_strdup(a, subject);
    if (subject && !t->subject) return false;

    t->priority = priority;
    t->ba = ba;
    t->sa = sa;
    t->be = be;
    t->fe = fe;
    t->qa = qa;

    list->items[list->count++] = t;
    return true;
}

void task_list_free(TaskList *list) {
    free(list->items); // Освобождаем только массив указателей (сами Task лежат в арене)
    list->items = NULL;
    list->count = list->capacity = 0;
}

int main(void) {
    Arena arena;
    // Стартовый блок на 4 КБ; если задач будет 100 000, арена сама довыделит новые блоки
    if (!arena_init(&arena, 4096)) {
        return 1;
    }

    TaskList tasks = {0};

    // Имитация чтения неизвестного количества записей (например, из CSV или БД)
    for (int i = 0; i < 500; i++) {
        char buf[64];
        snprintf(buf, sizeof(buf), "Implement feature #%d", i + 1);

        if (!task_list_add(&tasks, &arena, buf, i % 3 + 1, 2, 4, 8, 5, 3)) {
            fprintf(stderr, "Allocation failed at item %d\n", i);
            break;
        }
    }

    printf("Loaded %zu tasks.\n", tasks.count);
    printf("Sample: %s (prio=%d, be=%d)\n",
           tasks.items[0]->subject, tasks.items[0]->priority, tasks.items[0]->be);
    printf("Sample: %s (prio=%d, be=%d)\n",
           tasks.items[499]->subject, tasks.items[499]->priority, tasks.items[499]->be);

    // Очистка всей памяти в два шага независимо от того, было 10 задач или 1 000 000
    task_list_free(&tasks);
    arena_destroy(&arena);

    return 0;
}