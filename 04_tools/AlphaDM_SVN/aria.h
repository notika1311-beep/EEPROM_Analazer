#ifndef _ARIA_HEADER_
#define _ARIA_HEADER_

#define INC_NULL	NULL

//#define ARIA_MASTER_KEY_VALUE		"jjh11220817!@#0"
#define ARIA_MAX_BIT             (128)
#define ARIA_MAX_BYTE            (16)

void aria_descrypt(UINT8* pInValue, UINT8* pMasterKey, UINT8* pOutValue);
void aria_encrypt(UINT8* pInValue, UINT8* pMasterKey, UINT8* pOutValue);

#endif
