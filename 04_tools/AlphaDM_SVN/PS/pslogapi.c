#include <stdio.h>
#include <string.h>

#include "../Define.h"

#include "dec_type.h"
#include "dec_util.h"
#include "main_dec.h"
#include "pslogapi.h"

#if defined(PSASN1) //ASN.1 For PS

// return the type of the log item
char pslogtype(ULONG dataSize, UCHAR *data, UCHAR frameType)
{
    switch (frameType)
    {
    case WUEPS_MSG_MESSAGE:
        return PSLOG_TYPE_MESSAGE;

    case WUEPS_MSG_TRACE:
    case WUEPS_MSG_TO_RTSS_SN:
        return PSLOG_TYPE_TRACE;

    case WUEPS_MSG_MONITOR:
        if (NULL == data)
            break;
        if (dataSize <= FRAME_HEADER_LEN + COM_HEADER_LEN + MSG_HEADER_LEN)
            break;

        {
            ULONG psClass = dec_ulong_value(&data[FRAME_HEADER_LEN + COM_HEADER_LEN + MSG_CLASS_POS]);
            switch (psClass)
            {
            case PS_RRC_CLASS:
                return PSLOG_TYPE_RRC;
            case PS_NAS_CLASS:
                return PSLOG_TYPE_NAS;
            case PS_IP_CLASS:
                return PSLOG_TYPE_IP;
            case PS_USIM_CLASS:
                return PSLOG_TYPE_USIM;
            default:
                return PSLOG_TYPE_ERROR;
            }
        }
        break;

    case WUEPS_MSG_COMMAND:
    default:
        break;
    }
    return PSLOG_TYPE_ERROR;
}

// get the title of the log item
int pslogtitle(ULONG dataSize, UCHAR *data, UCHAR frameType, ULONG frameIdx, ULONG frameTime, char *outTitle, ULONG outSize)
{
    if (NULL == data || NULL == outTitle)
        return 0;
    if (dataSize < FRAME_HEADER_LEN + COM_HEADER_LEN || outSize < 16)
        return 0;

    if (dataSize < FRAME_HEADER_LEN + COM_HEADER_LEN + MSG_HEADER_LEN)
    {
        sprintf_s(outTitle, outSize, "%08X _:", frameTime);
    }
    else
    {
        ULONG temp = dec_ulong_value(&data[FRAME_HEADER_LEN + COM_HEADER_LEN + MSG_POOL_POS]);
        sprintf_s(outTitle, outSize, "%08X _:", temp);
    }
    outTitle[PSLOG_TYPE_POS] = pslogtype(dataSize, data, frameType);

    if (0 == main_decode_title(&data[FRAME_HEADER_LEN + COM_HEADER_LEN],
            dataSize - (FRAME_HEADER_LEN + COM_HEADER_LEN), frameType,
            &outTitle[11], outSize - 11))
    {
        strcpy_s(&outTitle[11], outSize - 11, "unknown message");
        outTitle[PSLOG_TYPE_POS] = PSLOG_TYPE_ERROR;
        return 0;
    }

    return strlen(outTitle);
}

// get the text of the log item
int pslogtext(ULONG dataSize, UCHAR *data, char *outText, ULONG outSize)
{
    ULONG i_pos = FRAME_HEADER_LEN + COM_HEADER_LEN;
    ULONG o_pos = 0;
    UCHAR logType = 0;
    if (NULL == data || NULL == outText)
        return 0;
    if (dataSize < FRAME_HEADER_LEN + COM_HEADER_LEN || outSize < 16)
        return 0;

    if (FRAME_DELIMITER != dec_ulong_value(data))
    {
        o_pos = sprintf_s(outText, outSize, "wrong delimiter (%08X)\n", dec_ulong_value(data));
    }
    else
    {
        ULONG logIdx = dec_ulong_value(&data[FRAME_HEADER_LEN + 7]);
        ULONG logTime = dec_ulong_value(&data[FRAME_HEADER_LEN + 3]);
        logType = data[FRAME_HEADER_LEN + 2];
        o_pos = main_decode(&data[i_pos], dataSize - i_pos, logType, logTime, logIdx, outText, outSize);
    }

    if (outSize <= o_pos)
    {
        outText[o_pos - 1] = '\0';
        return strlen(outText);
    }

    if (WUEPS_MSG_MONITOR == logType)
    {
        ULONG i;
        if (dataSize < i_pos + MSG_HEADER_LEN)
            return 0;
        if (PS_RRC_CLASS != dec_ulong_value(&data[i_pos + MSG_CLASS_POS]))
        {
            i_pos += MSG_HEADER_LEN;
            o_pos += sprintf_s(&outText[o_pos], outSize - o_pos, "\nDirection: %02X\n", data[i_pos]);
            i_pos += 1;
        }
        else
        {
            i_pos += MSG_HEADER_LEN;
        }
        if (outSize <= o_pos)
        {
            outText[o_pos - 1] = '\0';
            return strlen(outText);
        }
        o_pos += sprintf_s(&outText[o_pos], outSize - o_pos, "\nRaw Data:\n");
        if (outSize <= o_pos)
        {
            outText[o_pos - 1] = '\0';
            return strlen(outText);
        }
        for (i = 0; i < dataSize - i_pos; i++)
        {
            switch (i % 16)
            {
            case 0:
                o_pos += sprintf_s(&outText[o_pos], outSize - o_pos, "%02X", data[i_pos + i]);
                break;
            default:
                o_pos += sprintf_s(&outText[o_pos], outSize - o_pos, " %02X", data[i_pos + i]);
                break;
            case 15:
                o_pos += sprintf_s(&outText[o_pos], outSize - o_pos, " %02X\n", data[i_pos + i]);
                break;
            }
            if (outSize <= o_pos)
            {
                outText[o_pos - 1] = '\0';
                return strlen(outText);
            }
        }
    }

    if (0 < o_pos)
    {
        return strlen(outText);
    }

    return 0;
}

#endif // defined(PSASN1)
