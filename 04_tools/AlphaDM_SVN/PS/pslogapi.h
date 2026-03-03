#ifndef PSLOGAPI_H__INCLUDED
#define PSLOGAPI_H__INCLUDED

#include "dec_type.h"

#ifdef __cplusplus
extern "C" {
#endif

#ifndef PSLOG_MAX_SIZE
#define PSLOG_MAX_SIZE      8000
#endif

#ifndef FRAME_DELIMITER
#define FRAME_DELIMITER     0x7F7F7F7F
#endif

#ifndef FRAME_HEADER_LEN
#define FRAME_HEADER_LEN    8       // delimiter(4), size(4)
#endif

#ifndef COM_HEADER_LEN
#define COM_HEADER_LEN      11      // pool(2), type(1), time(4), index(4)
#endif

#define COM_TIME_POS        3

#ifndef MSG_HEADER_LEN
#define MSG_HEADER_LEN      24      // size(4), pool(4), src(4), dest(4), class(4), name(4)
#endif

#define MSG_POOL_POS        4
#define MSG_CLASS_POS       16
#define MSG_NAME_POS        20

#define LPHY_DLMAC_AP_CLASS     0x80000001
#define LPHY_ULMAC_AP_CLASS     0x80000002
#define PS_USIM_CLASS           0x80000078
#define PS_IP_CLASS             0x80000079
#define PS_RRC_CLASS            0x8000007A
#define PS_NAS_CLASS            0x8000007B

#define LNB_PHY_DL_SCH_DATA_IND 0x00000000
#define LNB_PHY_BCH_DATA_IND    0x00000001
#define LNB_PHY_GET_UL_DATA_CNF 0x0000000E

#define DL_SCH_RNTI_TYPE_POS    0
#define DL_SCH_TB_SIZE_POS      2
#define DL_SCH_MAC_PDU_POS      4

#define BCH_TYPE_POS            0
#define BCH_CRC_PASS_POS        1
#define BCH_TB_SIZE_POS         2
#define BCH_MAC_PDU_POS         8

#define UL_DATA_RESULT_POS      0
#define UL_DATA_LENGTH_POS      2
#define UL_DATA_MAC_PDU_POS     4

#define DL_SCH_C_RNTI           0
#define DL_SCH_P_RNTI           1
#define DL_SCH_TEMP_C_RNTI      2
#define DL_SCH_P_RNTI_DIRECT    3

#define BCCH_ON_BCH             0
#define BCCH_ON_DLSCH           1

#define PSLOG_TYPE_POS      9
#define PSLOG_TYPE_ERROR    'E'
#define PSLOG_TYPE_MESSAGE  'M'
#define PSLOG_TYPE_TRACE    'T'
#define PSLOG_TYPE_RRC      'R'
#define PSLOG_TYPE_NAS      'N'
#define PSLOG_TYPE_IP       'I'
#define PSLOG_TYPE_USIM     'U'

extern char pslogtype(ULONG dataSize, UCHAR *data, UCHAR frameType);
extern int pslogtitle(ULONG dataSize, UCHAR *data, UCHAR frameType, ULONG frameIdx, ULONG frameTime, char *outTitle, ULONG outSize);
extern int pslogtext(ULONG dataSize, UCHAR *data, char *outText, ULONG outSize);

#ifdef __cplusplus
}
#endif

#endif // PSLOGAPI_H__INCLUDED
