/* ReUnix project code; not part of original Research Unix V7. */

#ifndef REUNIX_USER_STDINT_H
#define REUNIX_USER_STDINT_H

typedef signed char int8_t;
typedef short int16_t;
typedef int int32_t;
typedef long long int64_t;

typedef unsigned char uint8_t;
typedef unsigned short uint16_t;
typedef unsigned int uint32_t;
typedef unsigned long long uint64_t;

typedef long intmax_t;
typedef unsigned long uintmax_t;

typedef int32_t intptr_t;
typedef uint32_t uintptr_t;

#define INT8_MIN (-128)
#define INT8_MAX 127
#define UINT8_MAX 255U
#define INT16_MIN (-32768)
#define INT16_MAX 32767
#define UINT16_MAX 65535U
#define INT32_MIN (-2147483647 - 1)
#define INT32_MAX 2147483647
#define UINT32_MAX 4294967295U
#define INT64_MIN (-9223372036854775807LL - 1)
#define INT64_MAX 9223372036854775807LL
#define UINT64_MAX 18446744073709551615ULL
#define SIZE_MAX UINT32_MAX
#define INTMAX_MAX 2147483647L
#define INTMAX_MIN (-2147483647L - 1)
#define UINTMAX_MAX 4294967295UL

#endif
