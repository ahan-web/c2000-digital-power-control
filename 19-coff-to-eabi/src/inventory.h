#ifndef INVENTORY_H
#define INVENTORY_H

#include <stdio.h>

/* All fields borrow NUL-terminated text for the duration of review. */
typedef struct {
    const char *core, *role, *unit, *abi, *defines, *needs, *section, *region;
} Unit;

extern const Unit clean[8];
int review(const Unit *rows, size_t count, FILE *out);

#endif
