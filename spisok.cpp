#include "spisok.h"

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

void SpisokDump(spisok_t *spisok) {
    assert(spisok);

    FILE *file = fopen("dump.gv", "w");
    assert(file); // TODO
    
    fprintf(file, "digraph {\n");
    fprintf(file, "rankdir=LR;\nsplines=ortho;\n");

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

#define DRAW_SPECIAL_(id, to) \
    fprintf(file, "{\nrank = same;\n" id ";\nfix%zu;\nnode%zu -> " id " [dir = back, minlen = 5];\n}\n", to, to);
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

    fprintf(file, "}");
    fclose(file);

    system("dot -Tpng dump.gv -o dump.png");
    system("open dump.png");
}

static int SpisokLargenize(spisok_t *spisok) {
    assert(spisok);

    size_t oldCapacity = spisok->capacity;
    size_t newCapacity = oldCapacity * 2;
    if (spisok->nodes == NULL) {
        oldCapacity = 1;
        newCapacity = INIT_SPISOK_CAPACITY;
    }
    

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
    return 0;
}

static size_t PopFreeNode(spisok_t *spisok) {
    if (spisok->free == 0)
        if (SpisokLargenize(spisok) == 0)
            return 0;

    size_t tmp = spisok->free;
    spisok->free = spisok->nodes[spisok->free].next;
    spisok->nodes[tmp].isFree = false;
    return tmp;
}

int SpisokInitialize(spisok_t *spisok) {
    assert(spisok);

    spisok->nodes = NULL;
    if (SpisokLargenize(spisok) != 0)
        return -1;

    spisok->nodes->next = 0;
    spisok->nodes->prev = 0;
    spisok->nodes->value = 0;
    spisok->nodes->isFree = false;

    return 0;
}

int SpisokFinalize(spisok_t *spisok) {
    free(spisok->nodes);
    return 0;
}

size_t SpisokHead(spisok_t *spisok) {
    return spisok->nodes->next;
}

size_t SpisokTail(spisok_t *spisok) {
    return spisok->nodes->prev;
}

size_t SpisokInsertAfter(spisok_t *spisok, size_t index, spisok_elem_t value) {
    assert(spisok);
    if (index >= spisok->capacity || spisok->nodes[index].isFree)
        return 0;

    size_t elem = PopFreeNode(spisok);
    if (elem == 0)
        return 0;

    spisok->nodes[elem].value = value;
        
    spisok->nodes[spisok->nodes[index].next].prev = elem;
    spisok->nodes[elem].next = spisok->nodes[index].next;
    spisok->nodes[elem].prev = index;
    spisok->nodes[index].next = elem;

    return elem;
}

size_t SpisokRemove(spisok_t *spisok, size_t index, spisok_elem_t *value) {
    assert(spisok);

    if (index >= spisok->capacity || spisok->nodes[index].isFree)
        return 0;

    spisok->nodes[spisok->nodes[index].prev].next = spisok->nodes[index].next;
    spisok->nodes[spisok->nodes[index].next].prev = spisok->nodes[index].prev;

    spisok->nodes[index].next = spisok->free;
    spisok->nodes[index].isFree = true;
    if (value != NULL)
        *value = spisok->nodes[index].value;
    spisok->free = index;
    return index;
}
