#include "spisok.h"

#include "logger.h"

#include <stddef.h>
#include <stdio.h>
#include <stdlib.h>
#include <assert.h>

#define NEXT_COLOR "red"
#define PREV_COLOR "orange"
#define BOTH_COLOR "blue"
#define FREE_COLOR "green"
#define NEXT_ZERO_COLOR "black"
#define PREV_ZERO_COLOR "black"

#define DRAW_SPECIAL_(id, to) \
    fprintf(file, "{\nrank = same;\n" id ";\nfix%zu;\nnode%zu -> " id " [dir = back, minlen = 5];\n}\n", to, to);
static void WriteGraphData(spisok_t const *spisok, FILE *const file) {
    fprintf(file, "digraph {\n");
    fprintf(file, "rankdir=LR;\nsplines=ortho;\n");

    if (spisok->nodes != NULL) {
        // Setup nodes
        fprintf(file, "{\n");
        for (size_t i = 0; i < spisok->capacity; i++) {
            fprintf(file, "{\nrank=same;\nfix%zu [style=invis];\nnode%zu", i, i);
            fprintf(file, " [shape=record, label=\"");
            fprintf(file, "<name> Node %zu ", i);
            if (spisok->nodes[i].isFree)
                fprintf(file, "(free) ");
            fprintf(file, "| value = %d ", spisok->nodes[i].value);
            fprintf(file, "| {<next> next = %zu | <prev> prev = %zu} ", spisok->nodes[i].next, spisok->nodes[i].prev);
            fprintf(file, "\"");
            fprintf(file, "];\n}\n");
        }

        // Draw invisible arrows
        fprintf(file, "edge [style=invis, weight = 100, minlen=2]\n");
        fprintf(file, "fix0");
        for (size_t i = 1; i < spisok->capacity; i++)
            fprintf(file, " -> fix%zu", i);
        fprintf(file, "\n\n");
        fprintf(file, "edge [style=invis, weight = 100, minlen=6]\n");
        for (size_t i = 0; i < spisok->capacity; i++) {
            fprintf(file, "fix%zu -> node%zu;\n", i, i);
        }

        fprintf(file, "\n}\n");

        DRAW_SPECIAL_("free", spisok->free);
        DRAW_SPECIAL_("head", spisok->nodes->next);
        DRAW_SPECIAL_("tail", spisok->nodes->prev);

        fprintf(file, "{\nedge [constraint=false]\n");
        // Draw arrows
        for (size_t i = 1; i <spisok->capacity; i++) {
            // Free
            if (spisok->nodes[i].isFree) {
                if (spisok->nodes[i].next != 0)
                    fprintf(file, "node%zu -> node%zu [color=\"" FREE_COLOR "\"]\n", i, spisok->nodes[i].next);
                continue;
            }

            // Both
            if (1 <= spisok->nodes[i].next && spisok->nodes[i].next <= spisok->capacity-1 && spisok->nodes[spisok->nodes[i].next].prev == i)
                fprintf(file, "node%zu -> node%zu [dir=both color=\"" BOTH_COLOR "\"]\n", i, spisok->nodes[i].next);
            // Next
            else
                fprintf(file, "node%zu -> node%zu [color=\"%s\"]\n", i, spisok->nodes[i].next, spisok->nodes[i].next == 0 ? NEXT_ZERO_COLOR : NEXT_COLOR);
            // Prev
            if (!(1 <= spisok->nodes[i].prev && spisok->nodes[i].prev <= spisok->capacity-1 && spisok->nodes[spisok->nodes[i].prev].next == i))
                fprintf(file, "node%zu -> node%zu [color=\"%s\"]\n", i, spisok->nodes[i].prev, spisok->nodes[i].prev == 0 ? PREV_ZERO_COLOR : PREV_COLOR);
        }
        fprintf(file, "}\n");
    }

    fprintf(file, "}");
}
#undef DRAW_SPECIAL_

static void LogEvent(spisok_t const *const spisok, char const *const name, char const *const body) {
    static size_t id = 0;

    {
        char buffer[1024] = "";
        snprintf(buffer, 1024, "%s/graph_%zu.gv", spisok->logger.dirPath, id);
        FILE *file = fopen(buffer, "w");
        WriteGraphData(spisok, file);
        fclose(file);
    }

    {
        char buffer[2048] = "";
        snprintf(buffer, 2048, "dot -Tpng %s/graph_%zu.gv -o %s/photo_%zu.png", spisok->logger.dirPath, id, spisok->logger.dirPath, id);
        system(buffer);
    }

    FILE *file = LoggerStartEvent(spisok->logger, name);
    fprintf(file, "%s\n", body);

    for (size_t i = 0; i < spisok->capacity; i++) {
        fprintf(file, "Node %zu | next = %3zu | prev = %3zu | value = %2d ", i, spisok->nodes[i].next, spisok->nodes[i].prev, spisok->nodes[i].value);
        if (spisok->nodes[i].isFree) fprintf(file, "(free)");
        fprintf(file, "\n");
    }

    fprintf(file, "<img src=\"%s/photo_%zu.png\">", spisok->logger.dirPath, id);
    LoggerEndEvent(spisok->logger, file);
    id++;
}

void SpisokDump(spisok_t const *const spisok) {
    LogEvent(spisok, "dump", "");
}

static int SpisokEnlarge(spisok_t *const spisok) {
    assert(spisok);

    LogEvent(spisok, "Before enlarge", "");

    size_t const oldCapacity = (spisok->nodes == NULL) ? 0 : spisok->capacity;
    size_t const newCapacity = (spisok->nodes == NULL) ? INIT_SPISOK_CAPACITY : oldCapacity * 2;

    spisok_node_t *tmp = (spisok_node_t*)realloc(spisok->nodes, sizeof(*tmp)*newCapacity);
    if (tmp == NULL)
        return -1;
    spisok->nodes = tmp;
    
    spisok->free = oldCapacity;
    for (size_t i = oldCapacity; i < newCapacity; i++) {
        spisok->nodes[i].next = i + 1;
        spisok->nodes[i].prev = 0;
        spisok->nodes[i].value = 0;
        spisok->nodes[i].isFree = true;
    }
    spisok->nodes[newCapacity-1].next = 0;

    spisok->nodes = tmp;
    spisok->capacity = newCapacity;

    if (oldCapacity == 0) {
        spisok->nodes->isFree = false;
        spisok->nodes->next = 0;
        spisok->free = 1;
    }

    LogEvent(spisok, "After enlarge", "");

    return 0;
}

static size_t PopFreeNode(spisok_t *const spisok) {
    if (spisok->free == 0)
        if (SpisokEnlarge(spisok) == 0)
            return 0;

    size_t const tmp = spisok->free;
    spisok->free = spisok->nodes[spisok->free].next;
    spisok->nodes[tmp].isFree = false;
    return tmp;
}

int SpisokInitialize(spisok_t *const spisok) {
    assert(spisok);

    LoggerInitialize(&spisok->logger);
    LogEvent(spisok, "Initialize", "");

    spisok->nodes = NULL;
    if (SpisokEnlarge(spisok) != 0)
        return -1;

    spisok->nodes->next = 0;
    spisok->nodes->prev = 0;
    spisok->nodes->value = 0;
    spisok->nodes->isFree = false;


    return 0;
}

int SpisokFinalize(spisok_t *const spisok) {
    free(spisok->nodes);
    return 0;
}

size_t SpisokHead(spisok_t const *const spisok) {
    return spisok->nodes->next;
}

size_t SpisokTail(spisok_t const *const spisok) {
    return spisok->nodes->prev;
}

size_t SpisokInsertAfter(spisok_t *const spisok, size_t const index, spisok_elem_t const value) {
    assert(spisok);

    LogEvent(spisok, "Before insert", "");

    if (index >= spisok->capacity || spisok->nodes[index].isFree)
        return 0;

    size_t const elem = PopFreeNode(spisok);
    if (elem == 0)
        return 0;

    spisok->nodes[elem].value = value;
        
    spisok->nodes[spisok->nodes[index].next].prev = elem;
    spisok->nodes[elem].next = spisok->nodes[index].next;
    spisok->nodes[elem].prev = index;
    spisok->nodes[index].next = elem;

    LogEvent(spisok, "After insert", "");

    return elem;
}

size_t SpisokRemove(spisok_t *const spisok, size_t const index, spisok_elem_t *const value) {
    assert(spisok);

    LogEvent(spisok, "Before remove", "");

    if (index >= spisok->capacity || spisok->nodes[index].isFree)
        return 0;

    spisok->nodes[spisok->nodes[index].prev].next = spisok->nodes[index].next;
    spisok->nodes[spisok->nodes[index].next].prev = spisok->nodes[index].prev;

    spisok->nodes[index].next = spisok->free;
    spisok->nodes[index].isFree = true;
    if (value != NULL)
        *value = spisok->nodes[index].value;
    spisok->free = index;

    LogEvent(spisok, "After remove", "");

    return index;
}

int SpisokLinearize(spisok_t *const spisok) {
    assert(spisok);

    LogEvent(spisok, "Before linearize", "");
    
    spisok_node_t *const new_nodes = (spisok_node_t *)calloc(spisok->capacity, sizeof(*new_nodes));
    if (new_nodes == NULL)
        return -1;

    new_nodes[0] = spisok->nodes[0];
    new_nodes[0].next = 1;
    new_nodes[0].isFree = 0;
    
    size_t i = 1;
    for (size_t cur = spisok->nodes->next; cur != 0; cur = spisok->nodes[cur].next, i++) {
        new_nodes[i].value = spisok->nodes[cur].value;
        new_nodes[i].next = i+1;
        new_nodes[i].prev = i-1;
        new_nodes[i].isFree = false;
    }
    new_nodes[i-1].next = 0;
    new_nodes[0].prev = i-1;

    for (; i < spisok->capacity; i++) {
        new_nodes[i].next = i+1;
        new_nodes[i].isFree = true;
    }

    new_nodes[spisok->capacity - 1].next = 0;

    spisok_node_t *const tmp = spisok->nodes;
    spisok->nodes = new_nodes;
    free(tmp);

    LogEvent(spisok, "After linearize", "");

    return 1;
}
