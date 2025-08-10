#ifndef _INFRA_DEBUG_H_
#define _INFRA_DEBUG_H_

#ifdef DEBUG
#include <tonc.h>
#include <stdarg.h>
static void nocash_printf(const char *format, ...) {
    char buffer[256];
    va_list args;
    va_start(args, format);
    vsprintf(buffer, format, args);
    nocash_puts(buffer);
}
#else
#define nocash_printf(...)
#endif

#endif