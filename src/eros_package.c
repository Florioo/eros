
#include "eros.h"
#include "freertos/FreeRTOS.h"
#include <string.h>
#include <stdlib.h>
#include <stdbool.h>
#include <stdio.h>

/* A package is shared by the task that publishes it and by the endpoints it is routed to (the eros worker among them),
 * which run on both cores. The reference count is changed, and tested for zero, in one critical section. Only the
 * caller whose own decrement took the count from 1 to 0 frees the package: nobody re-reads the count afterwards. */
static portMUX_TYPE reference_lock = portMUX_INITIALIZER_UNLOCKED;

eros_package_t *eros_package_new(uint8_t *data, size_t size)
{
    eros_package_t *package = malloc(sizeof(eros_package_t));
    if (package == NULL)
    {
        return NULL;
    }
    uint8_t *data_copy = malloc(size);
    if (data_copy == NULL)
    {
        free(package);
        return NULL;
    }

    memcpy(data_copy, data, size);
    package->data = data_copy;
    package->size = size;
    package->reference_count = 1;
    return package;
}
void eros_package_increase_reference(eros_package_t *package)
{
    portENTER_CRITICAL(&reference_lock);
    package->reference_count++;
    portEXIT_CRITICAL(&reference_lock);
}

bool eros_package_decrease_reference(eros_package_t *package)
{
    bool last = false;

    portENTER_CRITICAL(&reference_lock);
    if (package->reference_count > 0)
    {
        package->reference_count--;
        last = (package->reference_count == 0);
    }
    portEXIT_CRITICAL(&reference_lock);
    return last;
}

void eros_package_delete(eros_package_t *package)
{
    if (eros_package_decrease_reference(package))
    {
        free(package->data);
        free(package);
    }
}
