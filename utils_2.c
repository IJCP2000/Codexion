#include "codexion.h"

void free_all(priority_queue, dongles_array, coders_array)
{
    free(priority_queue);
    free(dongles_array);
    free(coders_array);
}
