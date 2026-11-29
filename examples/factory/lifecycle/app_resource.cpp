/**
 * @file  app_resource.cpp
 * @brief The readable error a resource gives when it can't be acquired (app_resource.h).
 */
#include "app_resource.h"

#include <stdarg.h>
#include <stdio.h>

void resource_error_set(resource_error_t *error, const char *format, ...)
{
    if (!error) return;
    va_list args;
    va_start(args, format);
    vsnprintf(error->message, sizeof(error->message), format, args);
    va_end(args);
}

void resource_error_clear(resource_error_t *error)
{
    if (error) error->message[0] = '\0';
}
