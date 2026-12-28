/* setup_int.h: between setup.c and saves.c. */
#ifndef SOM_SETUP_INT_H
#define SOM_SETUP_INT_H
#include <stddef.h>
#include <stdint.h>

typedef struct setup_part { uint32_t size; const char *md5; } setup_part;

void setup_find(char *data, size_t n);      /* the data folder of this copy */
void setup_drop_stand_in(const char *data);     /* the data that stood in for it in the system's place: it is here now */
#endif
