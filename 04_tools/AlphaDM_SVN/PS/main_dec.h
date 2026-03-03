#ifndef __MAIN_DEC_H__
#define __MAIN_DEC_H__

#include <stdio.h>

#include "dec_type.h"

#ifdef __cplusplus
extern "C" {
#endif

/* Log types */
#ifndef WUEPS_MSG_MESSAGE   /* copied from Om.h */
#define  WUEPS_MSG_MESSAGE              0x01
#define  WUEPS_MSG_TRACE                0x02
#define  WUEPS_MSG_MONITOR              0x03
#define  WUEPS_MSG_COMMAND              0x04
#define  WUEPS_MSG_TO_RTSS_SN           0x10
#endif  /* end of copy */

extern ULONG main_decode_title(UCHAR *i_buf, ULONG i_size, UCHAR type, char *o_buf, ULONG o_size);
extern INT main_decode_title_to_file(UCHAR *msg, ULONG size, UCHAR type, ULONG time, ULONG index, FILE *fp);
extern ULONG main_decode(UCHAR *i_buf, ULONG i_size, UCHAR type, ULONG time, ULONG index, char *o_buf, ULONG o_size);
extern INT main_decode_to_file(UCHAR *msg, ULONG size, UCHAR type, ULONG time, ULONG index, FILE *fp);

#ifdef __cplusplus
}
#endif

#endif // __MAIN_DEC_H__
