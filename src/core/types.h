#ifndef LIBCDSA_TYPES_H
#define LIBCDSA_TYPES_H

/**
 * @file types.h
 * @brief Fundamental types, function pointer types, and type limits.
 */

#include <stddef.h>
#include <stdint.h>
#include <stdarg.h>
#include <limits.h>
#include <float.h>

/**
 * @brief Optioned type aliases for existing C types.
 */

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

/**
 * @brief Generic function pointer types for functional-style operations.
 */

typedef void  (*Procedure)(void);
typedef void* (*Supplier)(void);

typedef void  (*Consumer)(void* value);
typedef void* (*Function)(void* value);
typedef bool  (*Predicate)(const void* value);

typedef void  (*BiConsumer)(void* first, void* second);
typedef void* (*BiFunction)(void* first, void* second);
typedef int   (*Comparator)(const void* first, const void* second);

/**
 * @brief Type limits and floating-point properties.
 */

/* Integer types limit values */

#define CHAR_BIT_VALUE                 ((int) CHAR_BIT)
#define MB_LEN_MAX_VALUE               ((int) MB_LEN_MAX)

#define CHAR_MAX_VALUE                 ((char) CHAR_MAX)
#define CHAR_MIN_VALUE                 ((char) CHAR_MIN)
#define SCHAR_MAX_VALUE                ((schar) SCHAR_MAX)
#define SCHAR_MIN_VALUE                ((schar) SCHAR_MIN)
#define UCHAR_MAX_VALUE                ((uchar) UCHAR_MAX)

#define SHORT_MAX_VALUE                ((short) SHRT_MAX)
#define SHORT_MIN_VALUE                ((short) SHRT_MIN)
#define USHORT_MAX_VALUE               ((ushort) USHRT_MAX)

#define INT_MAX_VALUE                  ((int) INT_MAX)
#define INT_MIN_VALUE                  ((int) INT_MIN)
#define UINT_MAX_VALUE                 ((uint) UINT_MAX)

#define LONG_MAX_VALUE                 ((long) LONG_MAX)
#define LONG_MIN_VALUE                 ((long) LONG_MIN)
#define ULONG_MAX_VALUE                ((ulong) ULONG_MAX)

#define LLONG_MAX_VALUE                ((llong) LLONG_MAX)
#define LLONG_MIN_VALUE                ((llong) LLONG_MIN)
#define ULLONG_MAX_VALUE               ((ullong) ULLONG_MAX)

#define INTPTR_MAX_VALUE               ((intptr) INTPTR_MAX)
#define INTPTR_MIN_VALUE               ((intptr) INTPTR_MIN)
#define UINTPTR_MAX_VALUE              ((uintptr) UINTPTR_MAX)

#define INTSIZE_MAX_VALUE              ((intsize) PTRDIFF_MAX)
#define INTSIZE_MIN_VALUE              ((intsize) PTRDIFF_MIN)
#define UINTSIZE_MAX_VALUE             ((uintsize) SIZE_MAX)

#define INTMAX_MAX_VALUE               ((intmax) INTMAX_MAX)
#define INTMAX_MIN_VALUE               ((intmax) INTMAX_MIN)
#define UINTMAX_MAX_VALUE              ((uintmax) UINTMAX_MAX)

/* Floating-point general properties */

#define FLOAT_RADIX_VALUE              ((int) FLT_RADIX)
#define FLOAT_EVAL_METHOD_VALUE        ((int) FLT_EVAL_METHOD)
#define FLOAT_ROUNDS_VALUE             ((int) FLT_ROUNDS)
#define DECIMAL_DIG_VALUE              ((int) DECIMAL_DIG)

/* Float type limit values */

#define FLOAT_MANT_DIG_VALUE           ((int) FLT_MANT_DIG)
#define FLOAT_DIG_VALUE                ((int) FLT_DIG)
#define FLOAT_DECIMAL_DIG_VALUE        ((int) FLT_DECIMAL_DIG)

#define FLOAT_MIN_VALUE                ((float) FLT_MIN)
#define FLOAT_MAX_VALUE                ((float) FLT_MAX)
#define FLOAT_EPSILON_VALUE            ((float) FLT_EPSILON)
#define FLOAT_TRUE_MIN_VALUE           ((float) FLT_TRUE_MIN)

#define FLOAT_MIN_EXP_VALUE            ((int) FLT_MIN_EXP)
#define FLOAT_MAX_EXP_VALUE            ((int) FLT_MAX_EXP)
#define FLOAT_MIN_10_EXP_VALUE         ((int) FLT_MIN_10_EXP)
#define FLOAT_MAX_10_EXP_VALUE         ((int) FLT_MAX_10_EXP)

/* Double type limit values */

#define DOUBLE_MANT_DIG_VALUE          ((int) DBL_MANT_DIG)
#define DOUBLE_DIG_VALUE               ((int) DBL_DIG)
#define DOUBLE_DECIMAL_DIG_VALUE       ((int) DBL_DECIMAL_DIG)

#define DOUBLE_MIN_VALUE               ((double) DBL_MIN)
#define DOUBLE_MAX_VALUE               ((double) DBL_MAX)
#define DOUBLE_EPSILON_VALUE           ((double) DBL_EPSILON)
#define DOUBLE_TRUE_MIN_VALUE          ((double) DBL_TRUE_MIN)

#define DOUBLE_MIN_EXP_VALUE           ((int) DBL_MIN_EXP)
#define DOUBLE_MAX_EXP_VALUE           ((int) DBL_MAX_EXP)
#define DOUBLE_MIN_10_EXP_VALUE        ((int) DBL_MIN_10_EXP)
#define DOUBLE_MAX_10_EXP_VALUE        ((int) DBL_MAX_10_EXP)

/* Long double type limit values */

#define LDOUBLE_MANT_DIG_VALUE         ((int) LDBL_MANT_DIG)
#define LDOUBLE_DIG_VALUE              ((int) LDBL_DIG)
#define LDOUBLE_DECIMAL_DIG_VALUE      ((int) LDBL_DECIMAL_DIG)

#define LDOUBLE_MIN_VALUE              ((ldouble) LDBL_MIN)
#define LDOUBLE_MAX_VALUE              ((ldouble) LDBL_MAX)
#define LDOUBLE_EPSILON_VALUE          ((ldouble) LDBL_EPSILON)
#define LDOUBLE_TRUE_MIN_VALUE         ((ldouble) LDBL_TRUE_MIN)

#define LDOUBLE_MIN_EXP_VALUE          ((int) LDBL_MIN_EXP)
#define LDOUBLE_MAX_EXP_VALUE          ((int) LDBL_MAX_EXP)
#define LDOUBLE_MIN_10_EXP_VALUE       ((int) LDBL_MIN_10_EXP)
#define LDOUBLE_MAX_10_EXP_VALUE       ((int) LDBL_MAX_10_EXP)

#endif
