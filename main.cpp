#include "spisok.h"

#include <stdio.h>

int main () {
    spisok_t spisok = {};
    SpisokInitialize(&spisok);

    size_t a = 0, b = 0;
    a = SpisokInsertAfter(&spisok, a, 42);
    b = SpisokInsertAfter(&spisok, a, 43);
    SpisokInsertAfter(&spisok, b, 44);
    SpisokRemove(&spisok, b, NULL);
    SpisokDump(&spisok);

    SpisokFinalize(&spisok);
}
