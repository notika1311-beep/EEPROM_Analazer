#ifndef MAC_LTE_PCAP_H__INCLUDED
#define MAC_LTE_PCAP_H__INCLUDED

#include <stdio.h>

#ifdef __cplusplus
extern "C" {
#endif

extern FILE *mac_lte_pcap_open(const char *filename);

extern int mac_lte_pcap_check_write(FILE *fd, unsigned char *data, unsigned int length);

extern void mac_lte_pcap_close(FILE *fd);

extern FILE *ip_raw_pcap_open(const char *filename);

extern int ip_raw_pcap_check_write(FILE *fd, unsigned char *data, unsigned int length);

extern void ip_raw_pcap_close(FILE *fd);

#ifdef __cplusplus
}
#endif

#endif // MAC_LTE_PCAP_H__INCLUDED