
#ifndef __FLINT_STD_H
#define __FLINT_STD_H

#include <cstddef>
#include <stdint.h>

#if UINTPTR_MAX == 0xFFFFFFFFu
    #define ARCH_32BIT  1
#elif UINTPTR_MAX == 0xFFFFFFFFFFFFFFFFu
    #define ARCH_64BIT  1
#else
    #error "Supports 32-bit and 64-bit only"
#endif

#endif /* __FLINT_STD_H */
