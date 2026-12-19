#ifndef LIBCDSA_TYPES_H
#define LIBCDSA_TYPES_H

/**
 * @file types.h
 * @brief Optioned type aliases for existing C types.
 */

#include <stddef.h>
#include <stdint.h>

typedef  uint8_t             byte;
typedef  size_t              bytes;

typedef  int8_t              int8;
typedef  int16_t             int16;
typedef  int32_t             int32;
typedef  int64_t             int64;
typedef  intptr_t            intptr;
typedef  ptrdiff_t           intsize;
typedef  intmax_t            intmax;

typedef  uint8_t             uint8;
typedef  uint16_t            uint16;
typedef  uint32_t            uint32;
typedef  uint64_t            uint64;
typedef  uintptr_t           uintptr;
typedef  size_t              uintsize;
typedef  uintmax_t           uintmax;

typedef  float               float32;  // not guaranteed
typedef  double              float64;  // not guaranteed

typedef  signed char         schar;
typedef  long long           llong;
typedef  long double         ldouble;

typedef  unsigned char       uchar;
typedef  unsigned short      ushort;
typedef  unsigned int        uint;
typedef  unsigned long       ulong;
typedef  unsigned long long  ullong;

#endif
