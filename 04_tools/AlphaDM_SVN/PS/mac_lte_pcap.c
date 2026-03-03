#include <string.h>
#include <winsock.h>

#include "../Define.h"

#include "mac_lte_pcap.h"
#include "packet_mac_lte.h"
#include "dec_util.h"
#include "main_dec.h"
#include "pslogapi.h"

#if defined(PSASN1) //ASN.1 For PS

#pragma pack(1)

/* Refer https://www.tcpdump.org/linktypes.html */

#define LINKTYPE_RAW        101     /* IPv4 or IPv6 */
#define LINKTYPE_IPV4       228     /* IPv4 */
#define LINKTYPE_IPV6       229     /* IPv6 */

/* Refer http://wiki.wireshark.org/Development/LibpcapFileFormat */

/* Global Header */
typedef struct pcap_hdr_s {
    unsigned int    magic_number;   /* magic number: 0xa1b2c3d4 */
    unsigned short  version_major;  /* major version number: 2 */
    unsigned short  version_minor;  /* minor version number: 4 */
    int             thiszone;       /* GMT to local correction, in seconds */
    unsigned int    sigfigs;        /* accuracy of timestamps: 0 */
    unsigned int    snaplen;        /* max length of captured packets, in octets */
    unsigned int    network;        /* data link type */
} pcap_hdr_t;

/* Record (Packet) Header */
typedef struct pcaprec_hdr_s {
    unsigned int    ts_sec;         /* timestamp seconds, since January 1, 1970 */
    unsigned int    ts_usec;        /* timestamp microseconds */
    unsigned int    incl_len;       /* number of octets of packet saved in file */
    unsigned int    orig_len;       /* actual length of packet */
} pcaprec_hdr_t;

/* MAC PDU Information */
typedef struct macpdu_info_s {
    unsigned char   radio_type;
    unsigned char   direction;
    unsigned char   rnti_type;
    unsigned char   _pad;
    unsigned short  rnti;
    unsigned char   crc_status;
    unsigned char   lte_nb;
    unsigned int    timestamp;
    unsigned short  sfn;
    unsigned char   subframe;
} macpdu_info_t;

/* IPv4 Header */
typedef struct ipv4_hdr_s {
    unsigned char   ver_n_ihl;      /* version and header length: 0x45 */
    unsigned char   dscp_n_ecn;     /* DSCP and ECN: 0 */
    unsigned short  total_len;      /* total length */
    unsigned short  id;             /* identification */
    unsigned short  flags_n_fo;     /* flags and fragment offset: 0 */
    unsigned char   ttl;            /* time to live */
    unsigned char   protocol;       /* protocol: 17 (UDP) */
    unsigned short  checksum;       /* header checksum */
    unsigned int    src_addr;       /* source IP address */
    unsigned int    dest_addr;      /* destination IP address */
} ipv4_hdr_t;

/* UDP Header */
typedef struct udp_hdr_s {
    unsigned short  src_port;       /* source port */
    unsigned short  dest_port;      /* destination port */
    unsigned short  length;         /* length */
    unsigned short  checksum;       /* checksum */
} udp_hdr_t;

/**************************************************************************/

const pcap_hdr_t mac_lte_pcap_header = {
    0xa1b2c3d4,     // magic number
    2, 4,           // version: 2.4
    0, 0,           // timezone, sigfigs
    65535,          // maximum length
    LINKTYPE_IPV4   // data link type
};

unsigned short mac_lte_pcap_index = 0;

const pcap_hdr_t ip_raw_pcap_header = {
    0xa1b2c3d4,     // magic number
    2, 4,           // version: 2.4
    0, 0,           // timezone, sigfigs
    65535,          // maximum length
    LINKTYPE_RAW    // data link type
};

unsigned short ip_raw_pcap_index = 0;

/**************************************************************************/

FILE *mac_lte_pcap_open(const char *filename)
{
    FILE *fd;

    if (NULL == filename)
        return NULL;

    fd = fopen(filename, "wb");
    if (NULL == fd)
        return NULL;

    mac_lte_pcap_index = 0;
    fwrite(&mac_lte_pcap_header, sizeof(mac_lte_pcap_header), 1, fd);

    return fd;
}

int mac_lte_pcap_write(FILE *fd, macpdu_info_t *info, unsigned char *pdu, unsigned int length)
{
    int offset = 0;
    unsigned char maclte_header[64];
    udp_hdr_t udp_header;
    ipv4_hdr_t ipv4_header;
    pcaprec_hdr_t record_header;

    if (NULL == fd || NULL == info || NULL == pdu || 0 == length)
        return -1;

    strncpy(maclte_header, MAC_LTE_START_STRING, sizeof(maclte_header));
    offset += strlen(MAC_LTE_START_STRING);

    maclte_header[offset++] = info->radio_type;
    maclte_header[offset++] = info->direction;
    maclte_header[offset++] = info->rnti_type;

    /* CRC status */
    maclte_header[offset++] = MAC_LTE_CRC_STATUS_TAG;
    maclte_header[offset++] = info->crc_status;

    /* NB mode */
    maclte_header[offset++] = MAC_LTE_NB_MODE_TAG;
    maclte_header[offset++] = info->lte_nb;

    /* Payload start */
    maclte_header[offset++] = MAC_LTE_PAYLOAD_TAG;

    udp_header.src_port = 0;
    udp_header.dest_port = 0;
    udp_header.length = htons(sizeof(udp_header) + offset + length);
    udp_header.checksum = 0;

    ipv4_header.ver_n_ihl = 0x45;
    ipv4_header.dscp_n_ecn = 0;
    ipv4_header.total_len = htons(sizeof(ipv4_header) + sizeof(udp_header) + offset + length);
    ipv4_header.id = htons(mac_lte_pcap_index++);
    ipv4_header.flags_n_fo = 0;
    ipv4_header.ttl = 0x80;
    ipv4_header.protocol = 0x11; // UDP
    ipv4_header.checksum = 0;

    if (DIRECTION_UPLINK == info->direction)
    {
        ipv4_header.src_addr = htonl(0xC0A80016); // 192.168.0.22
        ipv4_header.dest_addr = htonl(0xC0A80001); // 192.168.0.1
    }
    else
    {
        ipv4_header.src_addr = htonl(0xC0A80001); // 192.168.0.1
        ipv4_header.dest_addr = htonl(0xC0A80016); // 192.168.0.22
    }

    record_header.ts_sec = (info->timestamp / 1000);
    record_header.ts_usec = ((info->timestamp % 1000) * 1000);
    record_header.incl_len = (sizeof(ipv4_header) + sizeof(udp_header) + offset + length);
    record_header.orig_len = record_header.incl_len;

    fwrite(&record_header, sizeof(record_header), 1, fd);
    fwrite(&ipv4_header, sizeof(ipv4_header), 1, fd);
    fwrite(&udp_header, sizeof(udp_header), 1, fd);
    fwrite(maclte_header, 1, offset, fd);
    fwrite(pdu, 1, length, fd);

    return 0;
}

int mac_lte_pcap_check_write(FILE *fd, unsigned char *data, unsigned int length)
{
    ULONG msgClass;
    ULONG msgName;
    USHORT tbSize;
    macpdu_info_t pduInfo;
    unsigned char *macPdu;

    if (NULL == fd || NULL == data || 0 == length)
        return -1;

    if (length < (MSG_HEADER_LEN + COM_HEADER_LEN + FRAME_HEADER_LEN))
        return -2;

    if (WUEPS_MSG_MESSAGE != data[2 + FRAME_HEADER_LEN])
        return -3;

    msgClass = dec_ulong_value(&data[MSG_CLASS_POS + COM_HEADER_LEN + FRAME_HEADER_LEN]);
    switch (msgClass)
    {
    case LPHY_DLMAC_AP_CLASS:
        msgName = dec_ulong_value(&data[MSG_NAME_POS + COM_HEADER_LEN + FRAME_HEADER_LEN]);
        switch (msgName)
        {
        case LNB_PHY_DL_SCH_DATA_IND:
            memset(&pduInfo, 0, sizeof(pduInfo));
            pduInfo.radio_type = FDD_RADIO;
            pduInfo.direction = DIRECTION_DOWNLINK;
            switch (data[DL_SCH_RNTI_TYPE_POS + MSG_HEADER_LEN + COM_HEADER_LEN + FRAME_HEADER_LEN])
            {
            case DL_SCH_C_RNTI:
            case DL_SCH_TEMP_C_RNTI:
                pduInfo.rnti_type = MAC_LTE_C_RNTI;
                break;
            case DL_SCH_P_RNTI:
            case DL_SCH_P_RNTI_DIRECT:
                pduInfo.rnti_type = MAC_LTE_P_RNTI;
                break;
            default:
                return -21;
            }
            pduInfo.crc_status = crc_success;
            pduInfo.lte_nb = nb_mode;
            pduInfo.timestamp = (unsigned int)dec_ulong_value(&data[COM_TIME_POS + FRAME_HEADER_LEN]);
            tbSize = dec_ushort_value(&data[DL_SCH_TB_SIZE_POS + MSG_HEADER_LEN + COM_HEADER_LEN + FRAME_HEADER_LEN]);
            macPdu = &data[DL_SCH_MAC_PDU_POS + MSG_HEADER_LEN + COM_HEADER_LEN + FRAME_HEADER_LEN];
            break;
        case LNB_PHY_BCH_DATA_IND:
            memset(&pduInfo, 0, sizeof(pduInfo));
            pduInfo.radio_type = FDD_RADIO;
            pduInfo.direction = DIRECTION_DOWNLINK;
            switch (data[BCH_TYPE_POS + MSG_HEADER_LEN + COM_HEADER_LEN + FRAME_HEADER_LEN])
            {
            case BCCH_ON_BCH:
                pduInfo.rnti_type = MAC_LTE_NO_RNTI;
                break;
            case BCCH_ON_DLSCH:
                pduInfo.rnti_type = MAC_LTE_SI_RNTI;
                break;
            default:
                return -22;
            }
            if (data[BCH_CRC_PASS_POS + MSG_HEADER_LEN + COM_HEADER_LEN + FRAME_HEADER_LEN])
            {
                pduInfo.crc_status = crc_success;
            }
            else
            {
                pduInfo.crc_status = crc_fail;
            }
            pduInfo.lte_nb = nb_mode;
            pduInfo.timestamp = (unsigned int)dec_ulong_value(&data[COM_TIME_POS + FRAME_HEADER_LEN]);
            tbSize = dec_ushort_value(&data[BCH_TB_SIZE_POS + MSG_HEADER_LEN + COM_HEADER_LEN + FRAME_HEADER_LEN]);
            macPdu = &data[BCH_MAC_PDU_POS + MSG_HEADER_LEN + COM_HEADER_LEN + FRAME_HEADER_LEN];
            break;
        default:
            return -11;
        }
        break;
    case LPHY_ULMAC_AP_CLASS:
        msgName = dec_ulong_value(&data[MSG_NAME_POS + COM_HEADER_LEN + FRAME_HEADER_LEN]);
        switch (msgName)
        {
        case LNB_PHY_GET_UL_DATA_CNF:
            memset(&pduInfo, 0, sizeof(pduInfo));
            pduInfo.radio_type = FDD_RADIO;
            pduInfo.direction = DIRECTION_UPLINK;
            pduInfo.rnti_type = MAC_LTE_C_RNTI;
            if (data[UL_DATA_RESULT_POS + MSG_HEADER_LEN + COM_HEADER_LEN + FRAME_HEADER_LEN])
            {
                pduInfo.crc_status = crc_success;
            }
            else
            {
                pduInfo.crc_status = crc_fail;
            }
            pduInfo.lte_nb = nb_mode;
            pduInfo.timestamp = (unsigned int)dec_ulong_value(&data[COM_TIME_POS + FRAME_HEADER_LEN]);
            tbSize = dec_ushort_value(&data[UL_DATA_LENGTH_POS + MSG_HEADER_LEN + COM_HEADER_LEN + FRAME_HEADER_LEN]);
            macPdu = &data[UL_DATA_MAC_PDU_POS + MSG_HEADER_LEN + COM_HEADER_LEN + FRAME_HEADER_LEN];
            break;
        default:
            return -12;
        }
        break;
    default:
        return -4;
    }

    return mac_lte_pcap_write(fd, &pduInfo, macPdu, tbSize);
}

void mac_lte_pcap_close(FILE *fd)
{
    fclose(fd);
}

FILE *ip_raw_pcap_open(const char *filename)
{
    FILE *fd;

    if (NULL == filename)
        return NULL;

    fd = fopen(filename, "wb");
    if (NULL == fd)
        return NULL;

    ip_raw_pcap_index = 0;
    fwrite(&ip_raw_pcap_header, sizeof(ip_raw_pcap_header), 1, fd);

    return fd;
}

int ip_raw_pcap_check_write(FILE *fd, unsigned char *data, unsigned int length)
{
    ULONG msgClass;
    ULONG pktPos;
    ULONG pktSize;
    ULONG timestamp;
    pcaprec_hdr_t record_header;

    if (NULL == fd || NULL == data || 0 == length)
        return -1;

    if (length < (MSG_HEADER_LEN + COM_HEADER_LEN + FRAME_HEADER_LEN))
        return -2;

    if (WUEPS_MSG_MONITOR != data[2 + FRAME_HEADER_LEN])
        return -3;

    msgClass = dec_ulong_value(&data[MSG_CLASS_POS + COM_HEADER_LEN + FRAME_HEADER_LEN]);
    switch (msgClass)
    {
    case PS_IP_CLASS:
        pktPos = (1 + MSG_HEADER_LEN + COM_HEADER_LEN + FRAME_HEADER_LEN);
        if (length <= pktPos)
            return -11;
        pktSize = (length - pktPos);
        timestamp = dec_ulong_value(&data[COM_TIME_POS + FRAME_HEADER_LEN]);
        break;
    default:
        return -4;
    }

    record_header.ts_sec = (timestamp / 1000);
    record_header.ts_usec = ((timestamp % 1000) * 1000);
    record_header.incl_len = pktSize;
    record_header.orig_len = record_header.incl_len;

    fwrite(&record_header, sizeof(record_header), 1, fd);
    fwrite(&data[pktPos], 1, pktSize, fd);

    return 0;
}

void ip_raw_pcap_close(FILE *fd)
{
    fclose(fd);
}

#endif // defined(PSASN1)
