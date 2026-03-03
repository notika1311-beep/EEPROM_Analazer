#ifndef __DEC_TYPE_H__
#define __DEC_TYPE_H__

#ifdef __cplusplus
extern "C" {
#endif

#if 0
#ifndef CHAR
typedef signed char CHAR;
#endif
#endif

#ifndef UCHAR
typedef unsigned char UCHAR;
#endif

#ifndef SHORT
typedef signed short SHORT;
#endif

#ifndef USHORT
typedef unsigned short USHORT;
#endif

#ifndef INT
typedef signed int INT;
#endif

#ifndef UINT
typedef unsigned int UINT;
#endif

#ifndef LONG
typedef signed long LONG;
#endif

#ifndef ULONG
typedef unsigned long ULONG;
#endif

#ifndef INT3
typedef signed int INT3;
#endif

#ifndef UINT3
typedef unsigned int UINT3;
#endif

#ifndef TRUE
#define TRUE 1
#endif

#ifndef FALSE
#define FALSE 0
#endif

#ifndef YES
#define YES 1
#endif

#ifndef NO
#define NO 0
#endif

#ifndef OK
#define OK 1
#endif

#ifndef NOK
#define NOK 0
#endif

#ifndef DOWNLINK
#define DOWNLINK 1
#endif

#ifndef UPLINK
#define UPLINK 0
#endif

#ifndef UNUSED
#define UNUSED(x) (void)(x)
#endif

#ifdef __cplusplus
}
#endif

#endif // __DEC_TYPE_H__
