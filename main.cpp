#include "spisok.h"

#include <stdio.h>

int main () {
    spisok_t spisok = {};
    SpisokInitialize(&spisok);

    SpisokInsertAfter(&spisok, 0, 42);
    SpisokInsertAfter(&spisok, 0, 11);
    SpisokInsertAfter(&spisok, 0, 89);
    SpisokInsertAfter(&spisok, 0, 14);
    SpisokRemove(&spisok, 2, NULL);

    SpisokLinearize(&spisok);

    SpisokDump(&spisok);

    SpisokFinalize(&spisok);
}
