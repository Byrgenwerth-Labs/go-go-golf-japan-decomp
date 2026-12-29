#ifndef STDARG_H
#define STDARG_H

/* Standard GCC 2.9 varargs for EE (64-bit argument slots; va_list from types.h). */
typedef void *va_list;

#define __va_rounded_size(TYPE) \
    (((sizeof(TYPE) + sizeof(long) - 1) / sizeof(long)) * sizeof(long))

#define va_start(AP, LASTARG) \
    ((AP) = (va_list)((char *)__builtin_next_arg(LASTARG) - \
      (__builtin_args_info(2) < 8 ? (8 - __builtin_args_info(2)) * 8 : 0)))

#define va_arg(AP, TYPE) \
    ((AP) = (char *)(AP) + __va_rounded_size(TYPE), \
     *((TYPE *)((char *)(AP) - __va_rounded_size(TYPE))))

#define va_end(AP) ((void)0)

#endif
