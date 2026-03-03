#ifndef __DEC_UTIL_H__
#define __DEC_UTIL_H__

#include "dec_type.h"

#ifdef __cplusplus
extern "C" {
#endif

extern ULONG  dec_bit_value     (UCHAR *ptr, ULONG offset, ULONG length);
extern USHORT dec_ushort_value  (UCHAR *ptr);
extern USHORT dec_ushort_reverse(UCHAR *ptr);
extern SHORT  dec_short_value   (UCHAR *ptr);
extern UINT   dec_uint_value    (UCHAR *ptr);
extern INT    dec_int_value     (UCHAR *ptr);
extern ULONG  dec_ulong_value   (UCHAR *ptr);
extern LONG   dec_long_value    (UCHAR *ptr);
extern UINT   dec_uint3_value   (UCHAR *ptr);
extern UINT   dec_uint3_reverse (UCHAR *ptr);
extern INT    dec_int3_value    (UCHAR *ptr);

#ifdef __cplusplus
}
#endif

#endif // __DEC_UTIL_H__
