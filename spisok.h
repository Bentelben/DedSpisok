#ifndef SPISOK_H
#define SPISOK_H

#include "logger.h"

#include <stdint.h>
#include <stddef.h>

size_t const INIT_SPISOK_CAPACITY = 8;

typedef int spisok_elem_t;

struct spisok_node_t {
    spisok_elem_t value;
    size_t next;
    size_t prev;
    bool isFree;
};

struct spisok_t {
    size_t free;
    spisok_node_t *nodes;
    size_t capacity;
    logger_t logger;
};

void SpisokDump(spisok_t const *const spisok);
int SpisokInitialize(spisok_t *spisok);
size_t SpisokHead(spisok_t const *spisok);
size_t SpisokTail(spisok_t const *spisok);
size_t SpisokInsertAfter(spisok_t *spisok, size_t index, spisok_elem_t value);
size_t SpisokRemove(spisok_t *spisok, size_t index, spisok_elem_t *value);
int SpisokLinearize(spisok_t *spisok);
int SpisokFinalize(spisok_t *spisok);

#endif
